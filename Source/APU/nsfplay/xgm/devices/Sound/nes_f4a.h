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

// F4A (Famicom 4bit ADPCM) reference device for the nsfplay device framework
//. Behaviour = the YM2608 ADPCM-B playback path as ymfm
// models it (external-memory play only: no record, no CPU-fed data, no IRQ):
// registers 00H-0FH at $41E0-$41EF, 32-byte address unit, linear interpolation
// between samples, LIMIT wrap, REPEAT, EOS, level >> 8.
#ifndef _NES_F4A_H_
#define _NES_F4A_H_
#include <cmath>
#include "../device.h"

namespace xgm
{
  class NES_F4A : public ISoundChip
  {
  public:
    enum { OPT_END };
    static const UINT32 BASE = 0x41E0;      // CPU address of register 00H
    static constexpr double OPNA_RATE = 8000000.0 / 144.0;   // the ADPCM-B sample clock (55.5 kHz)

  protected:
    // registers 00H-0FH as written
    UINT8  reg[16];
    // channel state
    bool   playing, eos;
    UINT32 position;        // 16-bit fraction of the next sample
    UINT32 curaddr;         // byte address; LATCH = not latched yet
    UINT32 buffer;          // fetched nibbles, left-justified
    UINT32 nibbles;
    INT32  accum, step, out, prev_out;
    // the data window (byte 0 = F4A address 0)
    const UINT8 *mem;
    UINT32 mem_size;
    // M2 -> sample clock
    double clock, tick_acc;
    int    mask;
    INT32  master;          // output gain, 256 = 1.0 (provisional default 0.09)
    INT32  last_render;     // last mono output, for the track info
    TrackInfoBasic trkinfo;

    static const UINT32 LATCH = 0xFFFFFFFF;
    UINT32 start_u()  const { return reg[2] | (reg[3] << 8); }
    UINT32 end_u()    const { return reg[4] | (reg[5] << 8); }
    UINT32 delta_n()  const { return reg[9] | (reg[10] << 8); }
    UINT32 limit_u()  const { return reg[12] | (reg[13] << 8); }
    void   latch() { curaddr = start_u() << 5; }
    void   append(UINT8 d) { buffer |= (UINT32)d << (24 - 4 * nibbles); nibbles += 2; }
    UINT32 consume(int n) { UINT32 r = buffer >> (32 - 4 * n); buffer <<= 4 * n; nibbles = nibbles > (UINT32)n ? nibbles - n : 0; return r; }
    bool   advance();       // true when the end address is reached
    bool   request();       // fetch one byte; true when the end was reached

  public:
    NES_F4A();
    ~NES_F4A();
    void SetData(const UINT8 *p, UINT32 size) { mem = p; mem_size = size; }
    // one 55.5 kHz sample clock (what the RTL does every 1944 kclk)
    void Step();
    // for the Dn-FamiTracker wrapper: M2 clocks until the next 55.5 kHz sample clock (>= 1), and the pitch in Hz
    UINT32 ClocksUntilStep() const { double n = (clock - tick_acc) / OPNA_RATE; UINT32 c = (UINT32)ceil(n); return c < 1 ? 1 : c; }
    double FreqHz() const { return delta_n() * OPNA_RATE / 65536.0; }
    UINT8  Status() const { return (eos ? 0x01 : 0) | (playing ? 0x08 : 0); }
    INT32  RawOutput() const { return out; }       // the decoder output, not interpolated

    virtual void Reset();
    virtual void Tick(UINT32 clocks);
    virtual UINT32 Render(INT32 b[2]);
    virtual bool Read(UINT32 adr, UINT32 &val, UINT32 id = 0);
    virtual bool Write(UINT32 adr, UINT32 val, UINT32 id = 0);
    virtual void SetClock(double c) { clock = c; }
    virtual void SetRate(double r) { (void)r; }   // the sample clock is fixed (55.5 kHz); the output rate is the rate converter's job
    virtual void SetOption(int, int) {}
    virtual void SetMask(int m) { mask = m & 1; }
    void SetMaster(double g) { master = (INT32)(g * 256.0); }   // for level tuning
    virtual void SetStereoMix(int, xgm::INT16, xgm::INT16) {}   // mono chip: pan is ignored
    virtual ITrackInfo *GetTrackInfo(int trk);
  };
}
#endif
