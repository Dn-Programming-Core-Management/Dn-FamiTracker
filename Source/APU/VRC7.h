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
#include "libsamplerate/include/samplerate.h"

#include "nukeykt/opll.h"
#include <queue>


const size_t VRC7_WRITEBUF_SIZE = 65535;

class CVRC7 : public CSoundChip {
public:
	CVRC7();
	virtual ~CVRC7();

	void Reset() override;
	void UpdateFilter(blip_eq_t eq) override;
	void SetClockRate(uint32_t Rate) override;
	void Process(uint32_t Time, Blip_Buffer& Output) override;
	void EndFrame(Blip_Buffer& Output, gsl::span<int16_t> TempBuffer) override;

	void Write(uint16_t Address, uint8_t Value) override;
	uint8_t Read(uint16_t Address, bool& Mapped) override;

	double GetFreq(int Channel) const override;		// // //
	int GetChannelLevel(int Channel) override;
	int GetChannelLevelRange(int Channel) const override;

	void Log(uint16_t Address, uint8_t Value) override;		// // //

	void UpdateMixLevel(double v, bool UseSurveyMix = false);

	void SetPatchSet(int PatchSelection, bool UseExternalOPLLChip, uint8_t *PatchSet);

	// Report some basic information about the chip
	uint8_t GetChannelCount() const override { return 6; };						// TODO: Dynamically calculate this?
	chan_id_t GetFirstChannelID() const override { return CHANID_VRC7_CH1; };	//

protected:
	static const uint32_t OPLL_CLOCK;
	static const double OPLL_SAMPLERATE;

private:
	// Queue any writes later to Process()
	// Nuked-OPLL requires that writes have to be processed as its clocked
	void QueueWrite(bool is_data, uint8_t data);
	// resets Nuked-OPLL, and modifies the patches
	void ResetPatches();

	opll_t		m_NukedOPLL;
	uint32_t	m_iTime;

	uint32_t	m_iOPLLTime;	// equivalent time in OPLL_SAMPLERATE

	// Nuked-OPLL processes writes at the same time as
	// it processes clocks. We have to queue them.
	struct opll_write {
		bool is_data = 0;
		uint8_t data = 0;
	};

	std::queue<opll_write> m_WriteQueue;
	opll_write m_LastWrite;

	uint32_t	m_iTimeToWrite;
	uint8_t		m_iSoundReg = 0;

	uint32_t m_OutputSamples;

	// Signifies that the patchset originates from the user
	// Must always be a YM2413 type.
	bool m_UseExternalOPLLChip = false;
	// default OPLL patchset. Doesn't do much since we always load from the module's patchset
	// but it declares the emulation type for Nuked-OPLL.
	int m_PatchSelection = 0;
	// pointer to document OPLL patchset
	uint8_t* m_PatchSet = NULL;

	std::array<opll_patch_t, opll_patch_max> m_NukedPatchData;

	// [0..10] corresponds to the 11 channels of the YM2413.
	// This accounts for a maximum of 6 melody channels and 5 rhythm channels in rhythm mode.
	// Apparently VRC7 is permanently on rhythm mode, but the rhythm DAC is disconnected.
	ChannelLevelState<int32_t> m_ChannelLevels[11];

	// let its own blip buffer resample the audio
	Blip_Buffer	m_BlipVRC7;
	Blip_Synth<blip_good_quality> m_SynthVRC7;
};
