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

// F4A file

#include "stdafx.h"
#include "FamiTrackerTypes.h"
#include "APU/Types.h"
#include "APU/APU.h"
#include "Instrument.h"
#include "InstrumentF4A.h"
#include "ChannelHandler.h"
#include "ChannelsF4A.h"
#include "InstHandler.h"
#include "InstHandlerF4A.h"
#include <cmath>

// Registers: $41E0 control, $41E1 pan, $41E2/3 start, $41E4/5 end, $41E9/A Delta-N, $41EB level.
// Key on (same order as FMP v4 and the ppmck / NSD.Lib drivers):
//   RESET, pan, start, end, Delta-N, level, START (no REPEAT).
// Note end and rests write nothing; a note cut or a release writes RESET.
// Pitch is multiplicative: Delta-N = D * 2^((note - o5 C) / 12), o5 = the original speed.

static const uint16_t F4A_CTRL = 0x41E0;
static const int F4A_BASE_NOTE = 5 * NOTE_RANGE;		// o5 C (MIDI_NOTE(5, C))

CChannelHandlerF4A::CChannelHandlerF4A() :
	CChannelHandler(0xFFFF, 0x0F),
	m_bKeyOn(false),
	m_bPlaying(false)
{
}

void CChannelHandlerF4A::ResetChannel()
{
	CChannelHandler::ResetChannel();
	m_pF4AInst.reset();
	m_bKeyOn = false;
	m_bPlaying = false;
}

void CChannelHandlerF4A::SetF4AInstrument(std::shared_ptr<const CInstrumentF4A> pInst)
{
	m_pF4AInst = pInst;
}

void CChannelHandlerF4A::HandleNote(int Note, int Octave)
{
	CChannelHandler::HandleNote(Note, Octave);
	m_bKeyOn = true;
}

void CChannelHandlerF4A::HandleEmptyNote()
{
}

void CChannelHandlerF4A::HandleCut()
{
	CutNote();
}

void CChannelHandlerF4A::HandleRelease()
{
	if (!m_bRelease)
		ReleaseNote();
	Reset();
}

bool CChannelHandlerF4A::CreateInstHandler(inst_type_t Type)
{
	if (Type == INST_F4A && m_iInstTypeCurrent != INST_F4A) {
		m_pInstHandler.reset(new CInstHandlerF4A(this, 0x0F));
		return true;
	}
	return false;
}

void CChannelHandlerF4A::Reset()
{
	if (m_bPlaying) {
		WriteRegister(F4A_CTRL, 0x01);		// RESET
		m_bPlaying = false;
	}
}

void CChannelHandlerF4A::KeyOn()
{
	const CInstrumentF4A *pInst = m_pF4AInst.get();
	if (pInst == nullptr || !pInst->HasPvi())
		return;

	unsigned int Start, End;
	if (!pInst->GetEntry(pInst->GetSample(), Start, End))
		return;

	// the chip reads its samples from the PVI data window of the current instrument
	m_pAPU->SetF4ASampleData(pInst->GetSampleData(), pInst->GetSampleDataSize());

	unsigned int D = pInst->GetDeltaN() ? pInst->GetDeltaN() : pInst->GetDefaultDeltaN();
	double Delta = D * std::pow(2.0, (m_iNote - F4A_BASE_NOTE) / 12.0);
	unsigned int DeltaN = Delta >= 65535.0 ? 0xFFFF : static_cast<unsigned int>(Delta + 0.5);

	int Level = CalculateVolume() * 17;		// 0..15 -> 0..255

	WriteRegister(F4A_CTRL, 0x01);							// RESET
	WriteRegister(0x41E1, pInst->GetPanRegister());
	WriteRegister(0x41E2, Start & 0xFF);
	WriteRegister(0x41E3, Start >> 8);
	WriteRegister(0x41E4, End & 0xFF);
	WriteRegister(0x41E5, End >> 8);
	WriteRegister(0x41E9, DeltaN & 0xFF);
	WriteRegister(0x41EA, DeltaN >> 8);
	WriteRegister(0x41EB, Level & 0xFF);
	WriteRegister(F4A_CTRL, 0x80);							// START
	m_bPlaying = true;
}

void CChannelHandlerF4A::RefreshChannel()
{
	if (m_bKeyOn) {
		m_bKeyOn = false;
		if (m_bGate)
			KeyOn();
	}
	else if (!m_bGate)
		Reset();		// note cut
}

void CChannelHandlerF4A::ClearRegisters()
{
	WriteRegister(F4A_CTRL, 0x01);
	m_bPlaying = false;
}
