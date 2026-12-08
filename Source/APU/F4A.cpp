/*
** Dn-FamiTracker - NES/Famicom sound tracker
** Copyright (C) 2020-2025 D.P.C.M.
** FamiTracker Copyright (C) 2005-2020 Jonathan Liss
** 0CC-FamiTracker Copyright (C) 2014-2018 HertzDevil
**
** This program is free software: you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation, either version 3 of the License, or
** (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program. If not, see https://www.gnu.org/licenses/.
*/


#include "../stdafx.h"
#include <algorithm>
#include <cstdlib>
#include "Types.h"
#include "F4A.h"
#include "../RegisterState.h"

// F4A external sound

CF4A::CF4A()
{
	// F4A registers 00H-0FH
	m_pRegisterLogger->AddRegisterRange(0x41E0, 0x41EF);
}

void CF4A::Reset()
{
	m_F4A.Reset();

	m_SynthF4A.clear();
	m_iTime = 0;
}

void CF4A::UpdateFilter(blip_eq_t eq)
{
	m_SynthF4A.treble_eq(eq);
}

void CF4A::SetClockRate(uint32_t Rate)
{
	m_F4A.SetClock(Rate);
}

void CF4A::SetSampleData(const uint8_t *pData, size_t Size)
{
	m_SampleData.assign(pData, pData + Size);
	m_F4A.SetData(m_SampleData.empty() ? nullptr : m_SampleData.data(), static_cast<xgm::UINT32>(m_SampleData.size()));
}

void CF4A::Write(uint16_t Address, uint8_t Value)
{
	m_F4A.Write(Address, Value);
}

uint8_t CF4A::Read(uint16_t Address, bool &Mapped)
{
	xgm::UINT32 value = 0;
	Mapped = m_F4A.Read(Address, value);
	return static_cast<uint8_t>(value);
}

void CF4A::EndFrame(Blip_Buffer& Output, gsl::span<int16_t> TempBuffer)
{
	m_iTime = 0;
}

// Clock the emulation core and output to the buffer.
// The output changes only at the 55.5 kHz sample clock of the chip.
void CF4A::Process(uint32_t Time, Blip_Buffer& Output)
{
	uint32_t now = 0;

	while (now < Time) {
		uint32_t dclocks = std::min(static_cast<uint32_t>(m_F4A.ClocksUntilStep()), Time - now);
		m_F4A.Tick(dclocks);

		int32_t out[2];
		m_F4A.Render(out);
		m_SynthF4A.update(m_iTime + now, out[0], &Output);

		// the decoder output before the master gain, +-32767 -> 0..15
		int level = std::abs(m_F4A.GetTrackInfo(0)->GetOutput()) >> 11;
		m_ChannelLevel.update(static_cast<uint8_t>(level > 15 ? 15 : level));

		now += dclocks;
	}

	m_iTime += Time;
}

double CF4A::GetFreq(int Channel) const
{
	return m_F4A.FreqHz();
}

int CF4A::GetChannelLevel(int Channel)
{
	return m_ChannelLevel.getLevel();
}

int CF4A::GetChannelLevelRange(int Channel) const
{
	return 15;
}

void CF4A::UpdateMixLevel(double v, bool UseSurveyMix)
{
	// The output peak is about +-2950 (master gain 0.09, which is about the FDS peak level; provisional,
	// adjusted by ear). The range is chosen so that the peak is about the FDS peak of each mixing mode.
	m_SynthF4A.volume(v, UseSurveyMix ? 3000 : 12000);
}
