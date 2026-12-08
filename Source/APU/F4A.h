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


#pragma once

#include "SoundChip.h"
#include "ChannelLevelState.h"

#include <vector>
#include "APU/nsfplay/xgm/devices/Sound/nes_f4a.h"

/// F4A (Famicom 4bit ADPCM), a fictional expansion chip (registers $41E0-$41EF).
/// The sample data (the data part of a PVI file) is given with SetSampleData().
class CF4A : public CSoundChip {
public:
	CF4A();

	void	Reset() override;
	void	UpdateFilter(blip_eq_t eq) override;
	void	SetClockRate(uint32_t Rate) override;
	void	Write(uint16_t Address, uint8_t Value) override;
	uint8_t Read(uint16_t Address, bool &Mapped) override;
	void	Process(uint32_t Time, Blip_Buffer& Output) override;
	void	EndFrame(Blip_Buffer& Output, gsl::span<int16_t> TempBuffer) override;
	double	GetFreq(int Channel) const override;
	int		GetChannelLevel(int Channel) override;
	int		GetChannelLevelRange(int Channel) const override;
	void	UpdateMixLevel(double v, bool UseSurveyMix);

	/// Sets the sample memory: byte 0 = F4A address 0 (the data part of a PVI file). The data is copied.
	void	SetSampleData(const uint8_t *pData, size_t Size);

	uint8_t GetChannelCount() const override { return 1; }
	chan_id_t GetFirstChannelID() const override { return CHANID_F4A; }

private:
	xgm::NES_F4A m_F4A;
	std::vector<uint8_t> m_SampleData;

	Blip_Synth<blip_good_quality> m_SynthF4A;

	ChannelLevelState<uint8_t> m_ChannelLevel;

	uint32_t m_iTime = 0;
};
