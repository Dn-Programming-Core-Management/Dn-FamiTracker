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

#include "stdafx.h"
#include "Instrument.h"
#include "InstrumentF4A.h"
#include "ModuleException.h"
#include "Chunk.h"
#include "DocumentFile.h"

/*
 * class CInstrumentF4A
 *
 */

[[noreturn]] static void FailF4A(const char *pMessage)
{
	CModuleException *e = new CModuleException();
	e->AppendError(std::string(pMessage));
	e->Raise();
}

CInstrumentF4A::CInstrumentF4A() : CInstrument(INST_F4A), m_iSample(0), m_iDeltaN(0), m_iPan(3)
{
}

CInstrument *CInstrumentF4A::Clone() const
{
	CInstrumentF4A *inst = new CInstrumentF4A();
	inst->CloneFrom(this);
	return inst;
}

void CInstrumentF4A::CloneFrom(const CInstrument *pInst)
{
	CInstrument::CloneFrom(pInst);

	if (auto pNew = dynamic_cast<const CInstrumentF4A*>(pInst)) {
		m_Pvi = pNew->m_Pvi;
		m_iSample = pNew->m_iSample;
		m_iDeltaN = pNew->m_iDeltaN;
		m_iPan = pNew->m_iPan;
	}
}

void CInstrumentF4A::Setup()
{
}

// PVI2: "PVI2", u16 data offset at 6, u16 default Delta-N at 8, entry count at 11,
// entry table at 0x10 (start u16, end u16 per entry).
bool CInstrumentF4A::Validate(const unsigned char *pData, size_t Size)
{
	if (pData == nullptr || Size < 0x210 || Size > MAX_PVI_SIZE)
		return false;
	if (pData[0] != 'P' || pData[1] != 'V' || pData[2] != 'I' || pData[3] != '2')
		return false;
	unsigned int Offset = pData[6] | (pData[7] << 8);
	if (Offset < 0x10 || Offset > Size)
		return false;
	unsigned int Count = pData[11];
	if (Count > static_cast<unsigned int>(MAX_SAMPLES))		// sample numbers are stored as 0..MAX_SAMPLES-1
		return false;
	if (0x10 + Count * 4 > Offset)
		return false;
	return true;
}

unsigned int CInstrumentF4A::DataOffset() const
{
	return m_Pvi.size() >= 8 ? (m_Pvi[6] | (m_Pvi[7] << 8)) : 0;
}

bool CInstrumentF4A::SetPvi(const unsigned char *pData, size_t Size)
{
	if (!Validate(pData, Size))
		return false;
	m_Pvi.assign(pData, pData + Size);
	if (m_iSample >= GetEntryCount())
		m_iSample = 0;
	InstrumentChanged();
	return true;
}

bool CInstrumentF4A::HasPvi() const
{
	return !m_Pvi.empty();
}

int CInstrumentF4A::GetEntryCount() const
{
	return m_Pvi.empty() ? 0 : m_Pvi[11];
}

bool CInstrumentF4A::GetEntry(int Index, unsigned int &Start, unsigned int &End) const
{
	if (Index < 0 || Index >= GetEntryCount())
		return false;
	const unsigned char *p = &m_Pvi[0x10 + Index * 4];
	Start = p[0] | (p[1] << 8);
	End = p[2] | (p[3] << 8);
	return true;
}

unsigned int CInstrumentF4A::GetDefaultDeltaN() const
{
	return m_Pvi.empty() ? 0 : (m_Pvi[8] | (m_Pvi[9] << 8));
}

const unsigned char *CInstrumentF4A::GetPviData() const
{
	return m_Pvi.empty() ? nullptr : &m_Pvi[0];
}

size_t CInstrumentF4A::GetPviSize() const
{
	return m_Pvi.size();
}

const unsigned char *CInstrumentF4A::GetSampleData() const
{
	return m_Pvi.empty() ? nullptr : &m_Pvi[0] + DataOffset();
}

size_t CInstrumentF4A::GetSampleDataSize() const
{
	return m_Pvi.empty() ? 0 : m_Pvi.size() - DataOffset();
}

int CInstrumentF4A::GetSample() const { return m_iSample; }

void CInstrumentF4A::SetSample(int Sample)
{
	m_iSample = Sample;
	InstrumentChanged();
}

unsigned int CInstrumentF4A::GetDeltaN() const { return m_iDeltaN; }

void CInstrumentF4A::SetDeltaN(unsigned int DeltaN)
{
	m_iDeltaN = DeltaN & 0xFFFF;
	InstrumentChanged();
}

int CInstrumentF4A::GetPan() const { return m_iPan; }

void CInstrumentF4A::SetPan(int Pan)
{
	m_iPan = Pan & 3;
	InstrumentChanged();
}

// P1 = left (bit 7), P2 = right (bit 6), P3 = both, P0 = none (same as ppmck)
unsigned char CInstrumentF4A::GetPanRegister() const
{
	static const unsigned char PAN[4] = {0x00, 0x80, 0x40, 0xC0};
	return PAN[m_iPan & 3];
}

// Module format of the instrument: sample (int), Delta-N (int), pan (int), PVI size (int), PVI bytes
void CInstrumentF4A::Store(CDocumentFile *pDocFile)
{
	pDocFile->WriteBlockInt(m_iSample);
	pDocFile->WriteBlockInt(static_cast<int>(m_iDeltaN));
	pDocFile->WriteBlockInt(m_iPan);
	pDocFile->WriteBlockInt(static_cast<int>(m_Pvi.size()));
	if (!m_Pvi.empty())
		pDocFile->WriteBlock(reinterpret_cast<const char*>(&m_Pvi[0]), static_cast<unsigned int>(m_Pvi.size()));
}

bool CInstrumentF4A::Load(CDocumentFile *pDocFile)
{
	if (pDocFile->GetBlockSize() - pDocFile->GetBlockPos() < static_cast<int>(4 * sizeof(int)))
		FailF4A("F4A instrument block is truncated");

	m_iSample = CModuleException::AssertRangeFmt(pDocFile->GetBlockInt(), 0, MAX_SAMPLES - 1, "F4A sample number", "%i");
	m_iDeltaN = CModuleException::AssertRangeFmt(pDocFile->GetBlockInt(), 0, 0xFFFF, "F4A Delta-N", "%i");
	m_iPan = CModuleException::AssertRangeFmt(pDocFile->GetBlockInt(), 0, 3, "F4A pan", "%i");
	int Size = CModuleException::AssertRangeFmt(pDocFile->GetBlockInt(), 0, static_cast<int>(MAX_PVI_SIZE), "F4A PVI size", "%i");

	m_Pvi.clear();
	if (Size > 0) {
		if (Size > pDocFile->GetBlockSize() - pDocFile->GetBlockPos())
			FailF4A("F4A instrument block is truncated");
		std::vector<unsigned char> Buf(Size);
		pDocFile->GetBlock(&Buf[0], Size);
		if (!Validate(&Buf[0], Buf.size()))
			FailF4A("F4A instrument contains an invalid PVI2 file");
		m_Pvi.swap(Buf);
	}
	return true;
}

void CInstrumentF4A::SaveFile(CInstrumentFile *pFile)
{
	pFile->WriteInt(m_iSample);
	pFile->WriteInt(m_iDeltaN);
	pFile->WriteInt(m_iPan);
	pFile->WriteInt(static_cast<unsigned int>(m_Pvi.size()));
	if (!m_Pvi.empty())
		pFile->Write(&m_Pvi[0], static_cast<UINT>(m_Pvi.size()));
}

bool CInstrumentF4A::LoadFile(CInstrumentFile *pFile, int iVersion)
{
	m_iSample = CModuleException::AssertRangeFmt(static_cast<int>(pFile->ReadInt()), 0, MAX_SAMPLES - 1, "F4A sample number", "%i");
	m_iDeltaN = CModuleException::AssertRangeFmt(static_cast<int>(pFile->ReadInt()), 0, 0xFFFF, "F4A Delta-N", "%i");
	m_iPan = CModuleException::AssertRangeFmt(static_cast<int>(pFile->ReadInt()), 0, 3, "F4A pan", "%i");
	unsigned int Size = CModuleException::AssertRangeFmt(pFile->ReadInt(), 0U, MAX_PVI_SIZE, "F4A PVI size", "%u");

	m_Pvi.clear();
	if (Size > 0) {
		std::vector<unsigned char> Buf(Size);
		if (pFile->Read(&Buf[0], Size) != Size || !Validate(&Buf[0], Buf.size()))
			FailF4A("F4A instrument file contains an invalid PVI2 file");
		m_Pvi.swap(Buf);
	}
	return true;
}

int CInstrumentF4A::Compile(CChunk *pChunk, int Index)
{
	// NSF export is not supported yet (stage 2): nothing is stored.
	return 0;
}

bool CInstrumentF4A::CanRelease() const
{
	return false;
}
