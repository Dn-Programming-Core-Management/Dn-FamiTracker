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
#include "../FamiTracker.h"
#include "../Settings.h"
#include "APU.h"
#include "VRC7.h"
#include "../RegisterState.h"		// // //

const uint32_t CVRC7::OPLL_CLOCK = CAPU::BASE_FREQ_VRC7;	// Clock frequency
const uint32_t CVRC7::OPLL_SAMPLERATE = uint32_t(OPLL_CLOCK / 72. + 0.5);

CVRC7::CVRC7()
{
	m_pRegisterLogger->AddRegisterRange(0x00, 0x07);		// // //
	m_pRegisterLogger->AddRegisterRange(0x10, 0x15);
	m_pRegisterLogger->AddRegisterRange(0x20, 0x25);
	m_pRegisterLogger->AddRegisterRange(0x30, 0x35);
	Reset();
}

CVRC7::~CVRC7()
{
	if (m_pOPLLInt != NULL) {
		OPLL_delete(m_pOPLLInt);
		m_pOPLLInt = NULL;
	}
}

void CVRC7::Reset()
{
	m_BlipVRC7.clear();
	m_SynthVRC7.clear();
	m_iBufferPtr = 0;
	m_iTime = 0;
	m_iOPLLTime = 0;
	if (m_pOPLLInt != NULL) {
		UpdatePatchSet();
		OPLL_reset(m_pOPLLInt);
	}
}

void CVRC7::UpdateFilter(blip_eq_t eq)
{
	m_SynthVRC7.treble_eq(eq);
	m_BlipVRC7.set_sample_rate(eq.sample_rate);
	m_BlipVRC7.bass_freq(0);
	// TODO: lowpass option for VRC7 when nuked-opll is integrated
}

void CVRC7::SetClockRate(uint32_t Rate)
{
	m_BlipVRC7.clock_rate(OPLL_SAMPLERATE);

	m_RateRatio = (double)OPLL_SAMPLERATE/ (double)Rate;

	m_AccError = 0.;

	if (m_pOPLLInt != NULL) {
		OPLL_delete(m_pOPLLInt);
	}

	// disable internal resampling
	m_pOPLLInt = OPLL_new(OPLL_CLOCK, OPLL_SAMPLERATE);

	OPLL_reset(m_pOPLLInt);
}

void CVRC7::Write(uint16_t Address, uint8_t Value)
{
	switch (Address) {
		case 0x9010:
			m_iSoundReg = Value;
			break;
		case 0x9030:
			OPLL_writeReg(m_pOPLLInt, m_iSoundReg, Value);
			break;
	}
}

void CVRC7::Log(uint16_t Address, uint8_t Value)		// // //
{
	switch (Address) {
	case 0x9010: m_pRegisterLogger->SetPort(Value); break;
	case 0x9030: m_pRegisterLogger->Write(Value); break;
	}
}

uint8_t CVRC7::Read(uint16_t Address, bool &Mapped)
{
	return 0;
}

void CVRC7::Process(uint32_t Time, Blip_Buffer& Output)
{
	m_iTime += Time;
}

void CVRC7::EndFrame(Blip_Buffer& Output, gsl::span<int16_t> TempBuffer)
{
	// this ensures that the buffer will generate sufficient samples for
	// reading later
	auto out_samp = Output.count_samples(m_iTime);
	m_iOPLLTime += m_BlipVRC7.count_clocks(out_samp);

	uint32_t now = 0;
	while (now < m_iOPLLTime) {
		m_SynthVRC7.update(now++, OPLL_calc(m_pOPLLInt), &m_BlipVRC7);
		// emu2413's per-channel output ranges -4095 to +4095 according to docs
		// but through code-stepping, it peaks at around 2042?
		for (int i = 0; i < 6; i++)
			m_ChannelLevels[i].update(
				(uint8_t)(255.0 * (OPLL_getchanvol(i) / 2042.0) + 0.5)
			);
	}

	m_BlipVRC7.end_frame(m_iOPLLTime);

	ASSERT(size_t(m_BlipVRC7.samples_avail()) <= TempBuffer.size());
	auto nsamp_read = m_BlipVRC7.read_samples(TempBuffer.data(), out_samp);

	auto output_data = TempBuffer.subspan(0, nsamp_read);

	Output.mix_samples(output_data.data(), (blip_nsamp_t)output_data.size());

	m_iOPLLTime = 0;
	m_iTime = 0;
}

double CVRC7::GetFreq(int Channel) const		// // //
{
	if (Channel < 0 || Channel >= 6) return 0.;
	int Lo = m_pRegisterLogger->GetRegister(Channel | 0x10)->GetValue();
	int Hi = m_pRegisterLogger->GetRegister(Channel | 0x20)->GetValue() & 0x0F;
	Lo |= (Hi << 8) & 0x100;
	Hi >>= 1;
	return (double)OPLL_SAMPLERATE * Lo / (1 << (19 - Hi));
}

int CVRC7::GetChannelLevel(int Channel)
{
	ASSERT(0 <= Channel && Channel < 9);
	if (0 <= Channel && Channel < 6) {
		return m_ChannelLevels[Channel].getLevel();
	}
	return 0;
}

int CVRC7::GetChannelLevelRange(int Channel) const
{
	return 255;
}

void CVRC7::UpdateMixLevel(double v, bool UseSurveyMix)
{
	// TODO: replace emu2413 with Nuked-OPLL for better multiplexing accuracy?
	
	// emu2413's maximum output ranges from -4095...4095
	// upon further testing, it's something like 2042 * 14
	m_SynthVRC7.volume(v, UseSurveyMix ? 8192 : 10000);
}

void CVRC7::SetPatchSet(int PatchSelection, bool UseExternalOPLLChip, uint8_t* PatchSet)
{
	m_PatchSelection = PatchSelection;
	m_UseExternalOPLLChip = UseExternalOPLLChip;
	m_PatchSet = PatchSet;
	UpdatePatchSet();
}

void CVRC7::UpdatePatchSet()
{
	if (m_pOPLLInt != NULL) {
		// update patchset and OPLL type
		OPLL_setChipType(m_pOPLLInt, ((m_UseExternalOPLLChip || m_PatchSelection > 6) ? 0 : 1));

		if (m_UseExternalOPLLChip && m_PatchSet != NULL)
			OPLL_setPatch(m_pOPLLInt, m_PatchSet);
		else
			OPLL_resetPatch(m_pOPLLInt, m_PatchSelection);
	}
}
