// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The badge below pb_platform.h, and the app's start and end. The other
// ports of this author have the same file.

#include "pb_tanmatsu.h"

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "badge_hid_host.h"
#include "bsp/device.h"
#include "bsp/orientation.h"
#include "bsp/power.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_pm.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "sdkconfig.h"
#include "tpk_audio.h"
#include "tpk_crashlog.h"
#include "tpk_display.h"
#include "tpk_heartbeat.h"
#include "tpk_profiler.h"
#include "tpk_sdlog.h"
#include "pb_app.h"
#include "pb_bump.h"
#include "pb_input.h"
#include "pb_platform.h"
#include "pb_script.h"
#include "usb_mouse.h"

_Static_assert(TPK_AUDIO_SAMPLE_RATE == PBP_AUDIO_RATE, "set CONFIG_TPK_AUDIO_SAMPLE_RATE");

static const char TAG[] = "pinball";

#define GAME_STACK       (16 * 1024)  // in internal RAM
#if PB_TEST
#define START_VOLUME     0     // a script may run at night
#else
#define START_VOLUME     100   // the scale is in decibels: 60 is hardly heard
#endif
#define LEAVE_TIMEOUT_MS 3000  // how long the game gets to stop after the power button

static pb_fatal_fn  show_error;
static TaskHandle_t game_handle, leave_handle;
static atomic_bool  quit_asked;
static bool         display_ready, scripted;
static uint16_t*    pictures[3];  // one on its way to the panel, one waiting, one to draw into
static int          picture_number, shots;
static int64_t      script_start_ms;  // when the menu first asked for a key

static void __attribute__((noreturn)) quit_to_launcher(void) {
    // The game that ends and the power button can both get here.
    static atomic_flag quitting = ATOMIC_FLAG_INIT;
    if (atomic_flag_test_and_set(&quitting)) {
        for (;;) {
            vTaskDelay(portMAX_DELAY);
        }
    }
    tpk_crashlog_pause(true);
    ESP_LOGI(TAG, "Quitting to the launcher");
    tpk_heartbeat_quit();
#ifndef PB_RELEASE
    tpk_profiler_stop(PB_GAME_DIR "/profile.bin");
#endif
    // Nothing may keep running that could hold the badge on a blank screen:
    // the sound, the last picture, USB.
    tpk_audio_stop();
    if (display_ready) {
        tpk_display_present_wait_ms(500);
    }
    pb_input_stop();
    if (badge_hid_deinit() == ESP_OK) {
        bsp_power_set_usb_host_boost_enabled(false);
    }
    tpk_sdlog_flush();
    tpk_sdlog_stop();
    bsp_device_restart_to_launcher();
    for (;;) {
        vTaskDelay(portMAX_DELAY);
    }
}

// The app's end. An error goes on the screen.
static void __attribute__((noreturn)) end_app(const char* why) {
    ESP_LOGI(TAG, "The app ended: %s", why != NULL ? why : "no error");
    if (why != NULL) {
        static char text[400];
        snprintf(text, sizeof(text), "The game stopped:\n%.200s", why);
        tpk_heartbeat_note("%s", text);
        tpk_crashlog_pause(true);
        tpk_audio_stop();
        if (display_ready) {
            tpk_display_present_wait_ms(500);
        }
        pb_input_stop();
        if (!scripted && show_error != NULL) {
            show_error(text);  // waits for a key and starts the launcher
        }
    }
    quit_to_launcher();
}

// A failed allocation is logged at once, at most 5 lines a second.
static void alloc_failed(size_t size, uint32_t caps, const char* function) {
    static int64_t window_us;
    static int     lines;
    const int64_t  now = esp_timer_get_time();
    if (now - window_us > 1000000) {
        window_us = now;
        lines     = 0;
    }
    if (++lines <= 5) {
        ESP_LOGW(TAG, "Allocation of %u bytes (caps 0x%x) failed in %s; internal %u free, PSRAM %u free", (unsigned)size,
                 (unsigned)caps, function ? function : "?", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    }
}

static SemaphoreHandle_t wake;
static esp_timer_handle_t wake_timer;

static void on_wake(void* arg) {
    (void)arg;
    xSemaphoreGive(wake);
}

static TaskHandle_t helper;
static atomic_bool  helping;
static void (*help_with)(void);

static void helper_task(void* arg) {
    (void)arg;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        help_with();
        atomic_store(&helping, false);
    }
}

void pbp_background(void (*work)(void)) {
    if (helper == NULL) {
        work();
        return;
    }
    help_with = work;
    atomic_store(&helping, true);
    xTaskNotifyGive(helper);
}

bool pbp_background_busy(void) {
    return atomic_load(&helping);
}

// The accelerometer, for pbp_bumped(). A task of its own: a read waits for the
// I2C bus and then 450 us in the sensor's driver.

static _Atomic float   bump_threshold;
static atomic_bool     bumped;
static _Atomic int64_t bump_asked_ms, key_ms;

static void bump_task(void* arg) {
    (void)arg;
    pb_bump_t state;
    int       fails = 0;
    bool      on = false, reading = false;
    float     by_key = 0, by_hand = 0;  // the largest since the last line of the log
    int64_t   said_ms = 0;
    TickType_t tick   = xTaskGetTickCount();
    for (;;) {
        const int64_t now = esp_timer_get_time() / 1000;
        if (atomic_load(&bump_asked_ms) == 0 || now - atomic_load(&bump_asked_ms) > 500) {
            reading = false;
            vTaskDelay(pdMS_TO_TICKS(100));
            tick = xTaskGetTickCount();
            continue;
        }
        if (!on) {
            const esp_err_t err = bsp_orientation_enable_accelerometer();
            ESP_LOGI(TAG, "Accelerometer: %s", esp_err_to_name(err));
            if (err != ESP_OK) {
                break;
            }
            on = true;
        }
        if (!reading) {
            reading = true;
            said_ms = now;
            by_key = by_hand = 0;
            pb_bump_reset(&state);
            atomic_store(&bumped, false);
        }
        bool  ready = false;
        float x = 0, y = 0, z = 0;
        if (bsp_orientation_get(NULL, &ready, NULL, NULL, NULL, &x, &y, &z) != ESP_OK) {
            if (++fails == 20) {
                ESP_LOGW(TAG, "The accelerometer does not answer: no bumps");
                break;
            }
        } else if (ready) {
            fails              = 0;
            const bool    hit  = pb_bump_sample(&state, x, y, atomic_load(&bump_threshold));
            const int64_t since = now - atomic_load(&key_ms);
            float* const  most  = since < 150 ? &by_key : &by_hand;
            *most               = state.size > *most ? state.size : *most;
            if (hit) {
                atomic_store(&bumped, true);
                ESP_LOGI(TAG, "A bump of %.1f m/s2, %d ms after a key", (double)state.size, (int)(since < 9999 ? since : 9999));
            }
        }
        if (now - said_ms >= 5000) {
            ESP_LOGI(TAG, "Shaken: %.1f m/s2 at most within 150 ms after a key, %.1f at other times", (double)by_key,
                     (double)by_hand);
            said_ms = now;
            by_key = by_hand = 0;
        }
        vTaskDelayUntil(&tick, pdMS_TO_TICKS(1000 / PB_BUMP_RATE));
    }
    vTaskDelete(NULL);
}

bool pbp_bumped(float threshold) {
    atomic_store(&bump_threshold, threshold);
    atomic_store(&bump_asked_ms, esp_timer_get_time() / 1000);
    return atomic_exchange(&bumped, false) || (scripted && pb_script_take_bump());
}

static void game_task(void* arg) {
    (void)arg;
    for (int i = 0; i < 3; i++) {
        pictures[i] = tpk_display_alloc_buffer(PBP_MAX_W, PBP_MAX_H);
    }
    const esp_timer_create_args_t timer = {.callback = on_wake, .name = "pb-frame"};
    wake                                = xSemaphoreCreateBinary();
    if (pictures[0] == NULL || pictures[1] == NULL || pictures[2] == NULL || wake == NULL ||
        esp_timer_create(&timer, &wake_timer) != ESP_OK || tpk_display_init(PBP_MAX_W, PBP_MAX_H) != ESP_OK) {
        end_app("Could not start the display.");
    }
    display_ready = true;
    end_app(pb_app_run());
}

// The port's part of the heartbeat line: where the time goes.
static void extra(char* text, size_t size) {
    static int64_t  last_us;
    static uint32_t last_idle[2], last_total;
    pbp_stats_t     s;
    pb_app_stats(&s);
    const int64_t  now    = esp_timer_get_time();
    const uint32_t ms     = (uint32_t)((now - last_us) / 1000);
    const uint32_t frames = s.frames > 0 ? s.frames : 1;
    last_us               = now;
    int idle[2]           = {-1, -1};
#if CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
    const uint32_t total = (uint32_t)portGET_RUN_TIME_COUNTER_VALUE();
    for (int c = 0; c < 2; c++) {
        const uint32_t v = (uint32_t)ulTaskGetIdleRunTimeCounterForCore(c);
        if (total != last_total) {
            idle[c] = (int)(100ull * (v - last_idle[c]) / (total - last_total));
        }
        last_idle[c] = v;
    }
    last_total = total;
#endif
    tpk_display_stats_t d;
    tpk_display_get_stats(&d);
    snprintf(text, size,
             "a frame: machine %u us (%u instructions), view %u us, present %u us, worst %u us; %u frames, %u late, "
             "%u not drawn; sound %u ms/s, worst block %u us; idle %d%% %d%%; shown %u, replaced %u",
             (unsigned)(s.machine_us / frames), (unsigned)(s.instructions / frames), (unsigned)(s.view_us / frames),
             (unsigned)(s.present_us / frames), (unsigned)s.worst_us, (unsigned)s.frames, (unsigned)s.late,
             (unsigned)s.skipped, (unsigned)(ms ? s.mix_us / ms : 0), (unsigned)s.mix_worst, idle[0], idle[1],
             (unsigned)d.presented, (unsigned)d.replaced);
}

// The power button. The game gets a quit request and ends. A game that loads
// or hangs does not: a second press, or some seconds, and this task ends it.
static void leave_task(void* arg) {
    (void)arg;
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(LEAVE_TIMEOUT_MS));
    ESP_LOGW(TAG, "The game did not stop by itself");
    quit_to_launcher();
}

void pb_tanmatsu_leave(void) {
    if (leave_handle != NULL) {
        xTaskNotifyGive(leave_handle);
        return;
    }
    ESP_LOGI(TAG, "Power button: leaving");
    atomic_store(&quit_asked, true);
    // 8 KB: the quit flushes files and stops USB on this stack.
    if (xTaskCreatePinnedToCore(leave_task, "pb-leave", 8192, NULL, 7, &leave_handle, 1) != pdPASS) {
        leave_handle = NULL;
    }
}

static SemaphoreHandle_t audio_mutex;

void pb_tanmatsu_start(pb_fatal_fn fatal) {
    show_error = fatal;
#if CONFIG_PM_ENABLE
    // The sdkconfig turns on frequency scaling. The game wants full speed.
    static esp_pm_lock_handle_t pm_lock;
    if (esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX, 0, "pinball", &pm_lock) == ESP_OK) {
        esp_pm_lock_acquire(pm_lock);
    }
#endif
    heap_caps_register_failed_alloc_callback(alloc_failed);
    audio_mutex = xSemaphoreCreateMutex();

    // script.txt is input for a run with nobody there. In every build, so
    // that the release build can be tested as it is. Such a run keeps a
    // record on the card: the release build has no log.
    scripted = pb_script_load(PB_GAME_DIR "/script.txt");
    tpk_heartbeat_set_extra(extra);
    if (scripted) {
        ESP_LOGW(TAG, "Input from " PB_GAME_DIR "/script.txt");
        tpk_heartbeat_record(PB_RECORD);
    }
    usb_mouse_start();
    pb_input_start();

    // Below the sound and the input, which share its core
    if (xTaskCreatePinnedToCore(helper_task, "pb-helper", 6144, NULL, 3, &helper, 1) != pdPASS) {
        helper = NULL;  // the game's task does its work then
    }
    if (xTaskCreatePinnedToCore(bump_task, "pb-bump", 4096, NULL, 4, NULL, 1) != pdPASS) {
        ESP_LOGW(TAG, "No memory for the bumps");
    }
    if (xTaskCreatePinnedToCore(game_task, "pb-game", GAME_STACK, NULL, 5, &game_handle, 0) != pdPASS) {
        end_app("Not enough memory to start the game.");
    }
    tpk_heartbeat_watch_stack(game_handle);
#ifndef PB_RELEASE
    tpk_heartbeat_start(5);
    // The last minute before the quit, for port-kit/tools/profile_report.py.
    tpk_profiler_start(game_handle, 0);
#endif
    tpk_crashlog_watch();
}

// pb_platform.h

uint16_t* pbp_picture(void) {
    // Of three pictures one is always free: a picture that still waits for
    // the panel is replaced by a newer one.
    for (;;) {
        for (int i = 1; i <= 3; i++) {
            const int next = (picture_number + i) % 3;
            if (!tpk_display_picture_busy(pictures[next])) {
                picture_number = next;
                return pictures[next];
            }
        }
        vTaskDelay(1);
    }
}

void pbp_present(const uint16_t* picture, int w, int h, float aspect) {
    tpk_display_set_pixel_aspect(aspect);
    tpk_display_present_async_sized(picture, (size_t)w, (size_t)h, (size_t)w);
    tpk_heartbeat_frame();
    tpk_crashlog_progress();
    if (scripted && pb_script_take_shot()) {
        char name[80];
        snprintf(name, sizeof(name), PB_GAME_DIR "/shot%03d.raw", shots++);
        // Not inside the log call: a release build compiles that out.
        const esp_err_t err = tpk_display_dump_picture(name, picture, (size_t)w, (size_t)h, (size_t)w, false);
        ESP_LOGI(TAG, "script: %s %s", name, esp_err_to_name(err));
        tpk_heartbeat_note("%s %s", name, err == ESP_OK ? "written" : "NOT written");
    }
}

void* pbp_alloc(size_t bytes) {
    return heap_caps_calloc(1, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
}

uint64_t pbp_micros(void) {
    return (uint64_t)esp_timer_get_time();
}

// A timer and not vTaskDelay(): a tick is too long beside a frame of 16.7 ms.
void pbp_wait_until(uint64_t micros) {
    const int64_t left = (int64_t)micros - esp_timer_get_time();
    if (left < 50) {
        return;
    }
    xSemaphoreTake(wake, 0);
    if (esp_timer_start_once(wake_timer, (uint64_t)left) == ESP_OK) {
        xSemaphoreTake(wake, pdMS_TO_TICKS(left / 1000 + 100));
    }
}

bool pbp_poll(pbp_event_t* ev) {
    tpk_crashlog_progress();
    if (atomic_exchange(&quit_asked, false)) {
        *ev = (pbp_event_t){PBP_QUIT, 0, true};
        return true;
    }
    if (scripted) {
        if (script_start_ms == 0) {
            script_start_ms = esp_timer_get_time() / 1000;
        }
        if (pb_script_poll((uint32_t)(esp_timer_get_time() / 1000 - script_start_ms), ev)) {
            return true;
        }
        if (pb_script_ended()) {
            tpk_heartbeat_note("the script's end");
            quit_to_launcher();
        }
    }
    if (!pb_input_poll(ev)) {
        return false;
    }
    atomic_store(&key_ms, esp_timer_get_time() / 1000);
    return true;
}

uint32_t pbp_pad(void) {
    return pb_input_pad() | (scripted ? pb_script_pad() : 0);
}

bool pbp_audio_start(pbp_audio_fill_t fill) {
    tpk_audio_set_volume(START_VOLUME);
    return tpk_audio_start(fill) == ESP_OK;
}

void pbp_audio_lock(void) {
    xSemaphoreTake(audio_mutex, portMAX_DELAY);
}

void pbp_audio_unlock(void) {
    xSemaphoreGive(audio_mutex);
}

void pbp_log(const char* line) {
    ESP_LOGI("game", "%s", line);
    if (scripted) {
        tpk_heartbeat_note("%s", line);
    }
}

const char* pbp_data_dir(void) {
    return PB_GAME_DIR;
}

const char* pbp_save_dir(void) {
    return PB_SAVE_DIR;
}
