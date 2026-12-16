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


const uint32_t CVRC7::OPLL_CLOCK = CAPU::BASE_FREQ_VRC7;
const double CVRC7::OPLL_SAMPLERATE = OPLL_CLOCK / 4. / 18.;

static constexpr int PatchsetToNuked[CAPU::OPLL_TONE_NUM] = {
	opll_type_ds1001,
	opll_type_custom,
	opll_type_custom,
	opll_type_custom,
	opll_type_custom,
	opll_type_custom,
	opll_type_custom,
	opll_type_ym2413,
	opll_type_ymf281b,
};

// TODO: make a similar mapping for melody mode
static constexpr int CycleToChannel[18]{
	8, 7, 6, 7, 8, 7, 8, 6, 0, 1, 2, 7, 8, 9, 3, 4, 5, 9
};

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
}

void CVRC7::Reset()
{
	m_BlipVRC7.clear();
	m_SynthVRC7.clear();
	m_iTime = 0;
	m_iOPLLTime = 0;
	m_OutputSamples = 0;
	m_iTimeToWrite = 0;
	m_WriteQueue = {};
	m_LastWrite = {};
	OPLL_Reset(&m_NukedOPLL, m_PatchSelection);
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
	// Just for participation points, set the rate on our
	// chip-specific blip_buffer like any other emu core
	m_BlipVRC7.clock_rate((blip_ulong)(OPLL_SAMPLERATE+0.5));
}

void CVRC7::Write(uint16_t Address, uint8_t Value)
{
	switch (Address) {
		case 0x9010:
			QueueWrite(false, Value);
			break;
		case 0x9030:
			QueueWrite(true, Value);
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
	// We have to generate exactly the same amount of samples to ensure we
	// don't overfill or underfill the main Blip_Buffer's buffer and cause
	// crackling.
	auto out_samples = Output.count_samples(m_iTime);
	m_iOPLLTime += m_BlipVRC7.count_clocks(out_samples);


	uint32_t now = 0;
	while (now < m_iOPLLTime) {
		int32_t mix = 0;
		for (int i = 0; i < 18; i++) {
			// write queue index
			if (!m_WriteQueue.empty())
				m_LastWrite = m_WriteQueue.front();

			// melody and rhythm
			int32_t raw_sample[2];
			OPLL_Clock(&m_NukedOPLL, raw_sample);

			// As we clock the output, we must also process writes.
			// It's like this in hardware but that doesn't make it any better.
			if (!m_WriteQueue.empty() && m_iTimeToWrite == 0) {
				OPLL_Write(&m_NukedOPLL, m_LastWrite.is_data, m_LastWrite.data);
				// if written data, wait 84 XTAL cycles
				// otherwise, wait 12 XTAL cycles
				if (m_LastWrite.is_data)
					m_iTimeToWrite += 84 / 4;
				else
					m_iTimeToWrite += 12 / 4;
				m_WriteQueue.pop();
			}

			mix += raw_sample[0] + raw_sample[1];
			m_ChannelLevels[CycleToChannel[m_NukedOPLL.cycles]].update(
				raw_sample[0] + raw_sample[1]
			);
			if (m_iTimeToWrite > 0) m_iTimeToWrite--;
		}

		m_SynthVRC7.update(now, mix, &m_BlipVRC7);
		now++;
	}

	m_BlipVRC7.end_frame(m_iOPLLTime);

	ASSERT(size_t(m_BlipVRC7.samples_avail()) <= TempBuffer.size());
	auto nsamp_read = m_BlipVRC7.read_samples(TempBuffer.data(), out_samples);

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
	return OPLL_SAMPLERATE * Lo / (1 << (19 - Hi));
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
	return 512;
}

void CVRC7::UpdateMixLevel(double v, bool UseSurveyMix)
{
	// output range is -256 to 256
	m_SynthVRC7.volume(v, 512*18);
}

void CVRC7::SetPatchSet(int PatchSelection, bool UseExternalOPLLChip, uint8_t* PatchSet)
{
	m_PatchSelection = PatchsetToNuked[PatchSelection];
	m_UseExternalOPLLChip = UseExternalOPLLChip;
	m_PatchSet = PatchSet;
	UpdatePatchSet();
}

void CVRC7::UpdatePatchSet()
{
	ConvertPatchSet();
	//if (m_pOPLLInt != NULL) {
	//	// update patchset and OPLL type
	//	OPLL_setChipType(m_pOPLLInt, ((m_UseExternalOPLLChip || m_PatchSelection > 6) ? 0 : 1));

	//	if (m_UseExternalOPLLChip && m_PatchSet != NULL)
	//		OPLL_setPatch(m_pOPLLInt, m_PatchSet);
	//	else
	//		OPLL_resetPatch(m_pOPLLInt, m_PatchSelection);
	//}
}

void CVRC7::ConvertPatchSet()
{
	//TODO: port patches to nuked-opll format
	// look into opll_patch_t
	// m_NukedOPLL
}

// based on Perkka's implementation in Mesen-X
// but we instead write all data asap
void CVRC7::QueueWrite(bool is_data, uint8_t data)
{
	m_WriteQueue.push({
		is_data, data
	});
}
