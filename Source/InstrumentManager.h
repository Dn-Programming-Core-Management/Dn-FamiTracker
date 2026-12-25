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

#include "InstrumentManagerInterface.h"
#include <vector>
#include <memory>
#include <afxmt.h>

class CInstrument;
class CDSample;
class CSequenceManager;
class CDSampleManager;
class CFTMComponentInterface;

enum inst_type_t;

/*!
	\brief A container of FamiTracker instruments.
	\details This class implements common facilities for manipulating a fixed-length array of
	instrument objects. 
*/
class CInstrumentManager : public CInstrumentManagerInterface
{
public:
	CInstrumentManager(CFTMComponentInterface *pInterface = nullptr);
	~CInstrumentManager();

	void ClearAll();

	std::shared_ptr<CInstrument> GetInstrument(unsigned int Index) const;
	bool InsertInstrument(unsigned int Index, CInstrument *pInst);
	bool InsertInstrument(unsigned int Index, std::shared_ptr<CInstrument> pInst);
	bool RemoveInstrument(unsigned int Index);
	
	bool IsInstrumentUsed(unsigned int Index) const;
	unsigned int GetInstrumentCount() const;
	unsigned int GetFirstUnused() const;
	int GetFreeSequenceIndex(inst_type_t InstType, int Type, CSeqInstrument *pInst = nullptr) const;

	inst_type_t GetInstrumentType(unsigned int Index) const;
	
	void CloneInstrumentShallow(unsigned int Old, unsigned int New);
	void CloneInstrumentDeep(unsigned int Old, unsigned int New);

	CSequenceManager *const GetSequenceManager(int InstType) const;
	CDSampleManager *const GetDSampleManager() const;

	// from interface
	CSequence *GetSequence(int InstType, int SeqType, int Index) const override; // TODO: use SetSequence and provide const getter
	void SetSequence(int InstType, int SeqType, int Index, std::unique_ptr<CSequence> pSeq) override;
	int AddSequence(int InstType, int SeqType, std::unique_ptr<CSequence> pSeq, CSeqInstrument *pInst = nullptr) override;
	const CDSample *GetDSample(int Index) const override;
	void SetDSample(int Index, CDSample *pSamp) override;
	int AddDSample(CDSample *pSamp) override;
	void InstrumentChanged() const override;

public:
	static std::shared_ptr<CInstrument> CreateNew(inst_type_t InstType);
	static const int MAX_INSTRUMENTS;

private:
	std::vector<std::shared_ptr<CInstrument>> m_pInstruments;
	std::vector<std::unique_ptr<CSequenceManager>> m_pSequenceManager;
	std::unique_ptr<CDSampleManager> m_pDSampleManager;

	mutable CCriticalSection m_InstrumentLock;
	CFTMComponentInterface *m_pDocInterface;

private:
	static const int SEQ_MANAGER_COUNT;
};
