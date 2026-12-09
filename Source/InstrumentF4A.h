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

#include <vector>
#include <cstdint>

// F4A (Famicom 4bit ADPCM) instrument.
// Holds a whole PVI2 file (the sample bank) plus the sample number, Delta-N and pan to play.

class CInstrumentF4A : public CInstrument {
public:
	CInstrumentF4A();
	CInstrument* Clone() const override;
	void	Setup() override;
	void	Store(CDocumentFile *pDocFile) override;
	bool	Load(CDocumentFile *pDocFile) override;
	void	SaveFile(CInstrumentFile *pFile) override;
	bool	LoadFile(CInstrumentFile *pFile, int iVersion) override;
	int		Compile(CChunk *pChunk, int Index) override;
	bool	CanRelease() const override;

	static const int MAX_SAMPLES = 128;
	static const unsigned int MAX_PVI_SIZE = 0x7FFFF;		// 512 KiB - 1: fits one module block read and 64 instruments fit the 50 MB block limit

	// Replaces the PVI file; returns false (and keeps the old one) if it is not a valid PVI2.
	bool	SetPvi(const unsigned char *pData, size_t Size);
	bool	HasPvi() const;
	int		GetEntryCount() const;
	bool	GetEntry(int Index, unsigned int &Start, unsigned int &End) const;		// 32-byte units, End inclusive
	unsigned int GetDefaultDeltaN() const;		// from the PVI header
	const unsigned char *GetPviData() const;		// the whole PVI file
	size_t	GetPviSize() const;
	const unsigned char *GetSampleData() const;		// the window that starts at the data offset
	size_t	GetSampleDataSize() const;

	int		GetSample() const;
	void	SetSample(int Sample);
	unsigned int GetDeltaN() const;		// 0 = use the PVI default
	void	SetDeltaN(unsigned int DeltaN);
	int		GetPan() const;		// 0..3
	void	SetPan(int Pan);
	unsigned char GetPanRegister() const;		// value for $41E1

protected:
	void	CloneFrom(const CInstrument *pInst) override;

private:
	static bool Validate(const unsigned char *pData, size_t Size);
	unsigned int DataOffset() const;

	std::vector<unsigned char> m_Pvi;
	int m_iSample;
	unsigned int m_iDeltaN;
	int m_iPan;
};
