// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
//go:build ignore

// Runs a table in the Go program and writes four numbers for each frame, as
// `illhost ... trace=<seed>` does. The two files must be the same.
//
//	compare <folder with ILLUSION.386> <output file> <table> <frames> <seed> <0, or 1 for 350 lines>
//
// Copy it to cmd/compare/main.go in the clone. Its sound must have our rate: set
// Rate to 44100 in internal/sound/driver.go, and fade to 220 in modplayer/smooth.go
// of pinball-fantasies-native/trilogy.
package main

import (
	"bufio"
	"encoding/binary"
	"fmt"
	"os"
	"strconv"

	"pinballillusions/internal/dos"
)

const prime = 1099511628211

func words(h uint64, b []byte) uint64 {
	for ; len(b) >= 8; b = b[8:] {
		h = (h ^ binary.LittleEndian.Uint64(b)) * prime
	}
	for _, x := range b {
		h = (h ^ uint64(x)) * prime
	}
	return h
}

func main() {
	table, _ := strconv.Atoi(os.Args[3])
	most, _ := strconv.Atoi(os.Args[4])
	seed, _ := strconv.Atoi(os.Args[5])
	high := os.Args[6] == "1"
	m, err := dos.Load(os.Args[1], dos.Program{}, table)
	if err != nil {
		panic(err)
	}
	a, err := m.NewAudio(false)
	if err != nil {
		panic(err)
	}
	m.Record = make([]byte, dos.RecordSize)
	m.Record[2] = 1
	m.Record[5] = 3
	if high {
		m.Record[5] = 0
	}
	f, _ := os.Create(os.Args[2])
	w := bufio.NewWriter(f)
	r := uint32(seed)
	count, ready := 0, false
	pixels := make([]byte, 0x40000)
	key := func(c uint8, down bool) { m.Key(c, down) }
	hook := m.C.Hook
	m.C.Hook = func(at uint32) bool {
		ready = ready || at == 0x298EE
		return hook(at)
	}
	keys := []uint8{0x2A, 0x36, 0x2A, 0x36, 0x1C, 0x39, 0x38, 0xB8}
	var held [8]bool
	m.OnDrawn = func(m *dos.Machine) bool { return true }
	m.OnFrame = func(m *dos.Machine) bool {
		s := a.Driver.Render(44100 / m.Refresh())
		if !ready {
			return true
		}
		for p := range m.VGA.Planes {
			for i, v := range m.VGA.Planes[p] {
				pixels[i*4+p] = v
			}
		}
		out := []uint64{words(1, pixels), words(1, m.VGA.DAC[:]), words(1, s), map[bool]uint64{true: 1}[m.State() == 1]}
		binary.Write(w, binary.LittleEndian, out)
		if count%1000 == 200 || count%1000 == 210 { // a new game, when none is on
			m.Key(0x3B, count%1000 == 200)
		}
		r = r*1664525 + 1013904223
		if k := r >> 16 & 7; count > 300 && r>>24 < 14 {
			held[k] = !held[k]
			key(keys[k], held[k])
		}
		count++
		return count < most
	}
	err = m.Run()
	w.Flush()
	f.Close()
	fmt.Println("go: table", table, count, "frames,", err)
}
