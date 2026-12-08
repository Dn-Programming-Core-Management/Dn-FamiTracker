// Parts of this file (the ADPCM-B playback logic: buffer handling, address advance,
// step scaling, interpolation) are derived from ymfm's adpcm_b_channel
// (https://github.com/aaronsgiles/ymfm), which is distributed under the following license:
//
// BSD 3-Clause License
//
// Copyright (c) 2021, Aaron Giles
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this
//    list of conditions and the following disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice,
//    this list of conditions and the following disclaimer in the documentation
//    and/or other materials provided with the distribution.
//
// 3. Neither the name of the copyright holder nor the names of its
//    contributors may be used to endorse or promote products derived from
//    this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
// FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
// DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
// CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
// OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#include "nes_f4a.h"

namespace xgm
{
  NES_F4A::NES_F4A() : mem(0), mem_size(0), mask(0), master(INT32(0.09 * 256.0)), last_render(0)
  {
    SetClock(DEFAULT_CLOCK);
    Reset();
  }
  NES_F4A::~NES_F4A() {}

  void NES_F4A::Reset()
  {
    for (int i = 0; i < 16; i++) reg[i] = 0;
    reg[12] = reg[13] = 0xFF;           // limit wide open
    playing = false; eos = false;
    position = 0; curaddr = LATCH; buffer = 0; nibbles = 0;
    accum = 0; step = 127; out = 0; prev_out = 0;
    tick_acc = 0;
    last_render = 0;
  }

  ITrackInfo *NES_F4A::GetTrackInfo(int)
  {
    trkinfo.max_volume = 255;
    trkinfo.volume = reg[11];
    trkinfo._freq = delta_n();
    trkinfo.freq = delta_n() * OPNA_RATE / 65536.0;
    trkinfo.tone = -1;
    trkinfo.key = playing;
    trkinfo.output = last_render;
    return &trkinfo;
  }

  bool NES_F4A::Write(UINT32 adr, UINT32 val, UINT32)
  {
    if (adr < BASE || adr >= BASE + 16) return false;
    unsigned r = adr - BASE;
    // registers 06H-08H (record / CPU data) and 0EH-0FH (DAC) are not used
    if ((r >= 6 && r <= 8) || r >= 14) return true;
    reg[r] = val;
    if (r == 0)
    {
      if (val & 0x01)                   // RESET: stop, keep the output; EOS if it was playing
      {
        if (playing) eos = true;
        playing = false;
      }
      else
      {
        curaddr = LATCH;                // the addresses are taken at the first fetch
        if (val & 0x80)                 // START
        {
          buffer = 0; nibbles = 0; position = 0; accum = 0; step = 127; out = 0;
          playing = true; eos = false;
        }
      }
    }
    return true;
  }

  bool NES_F4A::Read(UINT32 adr, UINT32 &val, UINT32)
  {
    if (adr < BASE || adr >= BASE + 16) return false;
    unsigned r = adr - BASE;
    if (r == 14) val = Status();
    else if ((r >= 6 && r <= 8) || r == 15) val = 0;
    else val = reg[r];
    return true;
  }

  bool NES_F4A::advance()
  {
    if ((curaddr & 31) == 31)
    {
      UINT32 u = curaddr >> 5;
      if (u == end_u()) return true;
      if (u == limit_u()) { curaddr = 0; return false; }
    }
    curaddr = (curaddr + 1) & 0xFFFFFF;
    return false;
  }

  bool NES_F4A::request()
  {
    if (curaddr == LATCH) latch();
    UINT8 d = (mem && curaddr < mem_size) ? mem[curaddr] : 0;
    append(d);
    return advance();
  }

  void NES_F4A::Step()
  {
    static const int scale[8] = { 57, 57, 57, 57, 77, 102, 128, 153 };
    if (!(reg[0] & 0x80) || !playing)
    {
      prev_out = out; position = 0; playing = false;
      return;
    }
    UINT32 p = position + delta_n();
    position = p & 0xFFFF;
    if (p < 0x10000) return;

    if (nibbles != 0)
    {
      UINT32 d = consume(1);
      INT32 delta = (2 * (d & 7) + 1) * step / 8;
      if (d & 8) delta = -delta;
      accum += delta;
      if (accum > 32767) accum = 32767;
      if (accum < -32768) accum = -32768;
      step = step * scale[d & 7] / 64;
      if (step < 127) step = 127;
      if (step > 24576) step = 24576;
      prev_out = out;
      out = accum;
      if (nibbles == 0)                 // end of the data or a repeat point
      {
        accum = 0; step = 127;
        eos = true;
        if (!(reg[0] & 0x10)) playing = false;
      }
    }
    if (playing && nibbles < 3)
    {
      if (request())
      {
        consume(3);                     // the last 3 samples are not played
        if (reg[0] & 0x10) latch();
      }
    }
  }

  void NES_F4A::Tick(UINT32 clocks)
  {
    tick_acc += clocks * OPNA_RATE;
    while (tick_acc >= clock) { tick_acc -= clock; Step(); }
  }

  UINT32 NES_F4A::Render(INT32 b[2])
  {
    INT64 w = (INT64)(prev_out) * (INT64)(((position ^ 0xFFFF) + 1)) + (INT64)out * (INT64)position;
    INT32 r = (INT32)(w >> 16);
    r = (INT32)(((INT64)r * reg[11]) >> 8);
    if (mask) r = 0;                    // Famicom is mono: pan bits (reg 01H L/R) are ignored
    last_render = r;

    // master volume adjustment: 0.09 = roughly the FDS peak level. Adopted for now (2026-12-08, by ear
    // against an APU arpeggio); revisit on real hardware / with real music.
    r = (r * master) >> 8;

    b[0] = b[1] = r;
    return 2;
  }
}
