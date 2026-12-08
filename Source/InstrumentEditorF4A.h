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

#include <memory>

class CInstrumentF4A;

// Instrument editor of the F4A (Famicom 4bit ADPCM): PVI file, sample, Delta-N and pan.
class CInstrumentEditorF4A : public CInstrumentEditPanel
{
	DECLARE_DYNAMIC(CInstrumentEditorF4A)

public:
	CInstrumentEditorF4A(CWnd* pParent = NULL);
	virtual ~CInstrumentEditorF4A();
	virtual int GetIDD() const { return IDD; };
	virtual TCHAR *GetTitle() const { return _T("F4A"); };

	virtual void SelectInstrument(std::shared_ptr<CInstrument> pInst);

	enum { IDD = IDD_INSTRUMENT_F4A };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	void UpdateControls();
	void UpdateSampleList();

	std::shared_ptr<CInstrumentF4A> m_pInstrument;
	bool m_bUpdating;

	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedLoad();
	afx_msg void OnCbnSelchangeSample();
	afx_msg void OnCbnSelchangePan();
	afx_msg void OnEnChangeDeltaN();
};
