// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Input on the badge: its keyboard, a USB keyboard and a USB gamepad. The BSP
// gives the scancodes of a PC (set 1), which is what the game reads, so a key
// goes through as it is. The volume keys change the speaker's volume; the
// power button leaves.

#include "pb_input.h"

#include <stdatomic.h>

#include "badge_hid_host.h"
#include "bsp/input.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "pb_tanmatsu.h"
#include "tpk_audio.h"

// The gamepad. A task samples it every 5 ms: the game looks once in a frame
// (17 ms), and a quick tap must not be lost.

// A trigger counts as pulled past 100 of 255.
#define TRIGGER 100

static atomic_uint pad_now;   // the buttons down at the last sample
static atomic_uint pad_seen;  // and every button down since the game looked

static void sample_pad(void) {
    badge_hid_state_t st;
    badge_hid_get_state(&st);
    // Not device_connected: the kit clears that when any device goes, also a
    // mouse beside a pad that stays. gamepad_seen is cleared when the pad goes.
    if (!st.gamepad_seen) {
        atomic_store(&pad_now, 0);
        return;
    }
    const gamepad_report_t* g = &st.gamepad;
    if (!g->valid) {
        return;
    }
    uint32_t b = 0;
    b |= g->buttons.a ? PBP_PAD_A : 0;
    b |= g->buttons.b ? PBP_PAD_B : 0;
    b |= g->buttons.x ? PBP_PAD_X : 0;
    b |= g->buttons.y ? PBP_PAD_Y : 0;
    b |= g->buttons.start ? PBP_PAD_START : 0;
    b |= g->buttons.select ? PBP_PAD_BACK : 0;
    b |= g->buttons.l1 ? PBP_PAD_LB : 0;
    b |= g->buttons.r1 ? PBP_PAD_RB : 0;
    b |= (g->buttons.l2 || g->lt > TRIGGER) ? PBP_PAD_LT : 0;
    b |= (g->buttons.r2 || g->rt > TRIGGER) ? PBP_PAD_RT : 0;
    b |= g->dpad_up ? PBP_PAD_UP : 0;
    b |= g->dpad_down ? PBP_PAD_DOWN : 0;
    b |= g->dpad_left ? PBP_PAD_LEFT : 0;
    b |= g->dpad_right ? PBP_PAD_RIGHT : 0;
    atomic_store(&pad_now, b);
    atomic_fetch_or(&pad_seen, b);
}

uint32_t pb_input_pad(void) {
    return atomic_exchange(&pad_seen, 0) | atomic_load(&pad_now);
}

// The BSP's input queue has 32 places, and what does not fit is lost. A
// task takes the events from it at once into a queue with more room.
static QueueHandle_t bsp_queue, game_queue;
static TaskHandle_t  drain_handle;

static void drain_task(void* arg) {
    (void)arg;
    bsp_input_event_t event;
    for (;;) {
        if (xQueueReceive(bsp_queue, &event, pdMS_TO_TICKS(5)) == pdTRUE) {
            // The power button here and not in pb_input_poll(): a game that
            // loads or hangs does not get there.
            if (event.type == INPUT_EVENT_TYPE_ACTION) {
                if (event.args_action.type == BSP_INPUT_ACTION_TYPE_POWER_BUTTON && event.args_action.state) {
                    pb_tanmatsu_leave();
                }
            } else if (event.type == INPUT_EVENT_TYPE_SCANCODE) {
                xQueueSend(game_queue, &event, 0);
            } else if (event.type == INPUT_EVENT_TYPE_NAVIGATION && event.args_navigation.state) {
                const int step = event.args_navigation.key == BSP_INPUT_NAVIGATION_KEY_VOLUME_UP     ? 5
                                 : event.args_navigation.key == BSP_INPUT_NAVIGATION_KEY_VOLUME_DOWN ? -5
                                                                                                     : 0;
                if (step != 0) {
                    tpk_audio_set_volume(tpk_audio_get_volume() + step);
                }
            }
        }
        sample_pad();
    }
}

void pb_input_start(void) {
    if (bsp_input_get_queue(&bsp_queue) != ESP_OK || bsp_queue == NULL) {
        return;
    }
    game_queue = xQueueCreate(128, sizeof(bsp_input_event_t));
    if (game_queue == NULL ||
        xTaskCreatePinnedToCore(drain_task, "pb-input", 4096, NULL, 6, &drain_handle, 1) != pdPASS) {
        ESP_LOGE("pb-input", "Could not start the input task");
    }
}

void pb_input_stop(void) {
    if (drain_handle != NULL && drain_handle != xTaskGetCurrentTaskHandle()) {
        vTaskDelete(drain_handle);
        drain_handle = NULL;
    }
}

bool pb_input_poll(pbp_event_t* ev) {
    bsp_input_event_t event;
    while (game_queue != NULL && xQueueReceive(game_queue, &event, 0) == pdTRUE) {
        const uint32_t code = event.args_scancode.scancode;
        const uint32_t key  = code & ~(uint32_t)BSP_INPUT_SCANCODE_RELEASE_MODIFIER;
        if (key != 0 && (key < 0x80 || (key & 0xFF80) == 0xE000)) {
            *ev = (pbp_event_t){PBP_KEY, (uint16_t)key, (code & BSP_INPUT_SCANCODE_RELEASE_MODIFIER) == 0};
            return true;
        }
    }
    return false;
}
