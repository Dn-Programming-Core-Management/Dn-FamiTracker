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

#include <vector>
#include "stdafx.h"
#include "../resource.h"
#include "Instrument.h"
#include "InstrumentF4A.h"
#include "InstrumentEditPanel.h"
#include "InstrumentEditorF4A.h"

IMPLEMENT_DYNAMIC(CInstrumentEditorF4A, CInstrumentEditPanel)

CInstrumentEditorF4A::CInstrumentEditorF4A(CWnd* pParent /*=NULL*/)
	: CInstrumentEditPanel(CInstrumentEditorF4A::IDD, pParent), m_bUpdating(false)
{
}

CInstrumentEditorF4A::~CInstrumentEditorF4A()
{
}

void CInstrumentEditorF4A::DoDataExchange(CDataExchange* pDX)
{
	CInstrumentEditPanel::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CInstrumentEditorF4A, CInstrumentEditPanel)
	ON_BN_CLICKED(IDC_F4A_LOAD, OnBnClickedLoad)
	ON_CBN_SELCHANGE(IDC_F4A_SAMPLE, OnCbnSelchangeSample)
	ON_CBN_SELCHANGE(IDC_F4A_PAN, OnCbnSelchangePan)
	ON_EN_CHANGE(IDC_F4A_DELTAN, OnEnChangeDeltaN)
END_MESSAGE_MAP()

BOOL CInstrumentEditorF4A::OnInitDialog()
{
	CDialog::OnInitDialog();

	CComboBox *pPan = static_cast<CComboBox*>(GetDlgItem(IDC_F4A_PAN));
	pPan->AddString(_T("P0 (none)"));
	pPan->AddString(_T("P1 (left)"));
	pPan->AddString(_T("P2 (right)"));
	pPan->AddString(_T("P3 (both)"));
	pPan->SetCurSel(3);

	return TRUE;
}

void CInstrumentEditorF4A::SelectInstrument(std::shared_ptr<CInstrument> pInst)
{
	m_pInstrument = std::dynamic_pointer_cast<CInstrumentF4A>(pInst);
	ASSERT(m_pInstrument);
	UpdateControls();
}

void CInstrumentEditorF4A::UpdateSampleList()
{
	CComboBox *pSample = static_cast<CComboBox*>(GetDlgItem(IDC_F4A_SAMPLE));
	pSample->ResetContent();

	int Count = m_pInstrument->GetEntryCount();
	for (int i = 0; i < Count; ++i) {
		unsigned int Start, End;
		m_pInstrument->GetEntry(i, Start, End);
		CString Text;
		Text.Format(_T("%02X: $%04X-$%04X (%u bytes)"), i, Start, End,
			End >= Start ? (End - Start + 1) * 32 : 0U);
		pSample->AddString(Text);
	}
	if (Count > 0) {
		int Sel = m_pInstrument->GetSample();
		pSample->SetCurSel(Sel < Count ? Sel : 0);
	}
	pSample->EnableWindow(Count > 0);
}

void CInstrumentEditorF4A::UpdateControls()
{
	if (!m_pInstrument) return;
	m_bUpdating = true;

	CString Info;
	if (m_pInstrument->HasPvi())
		Info.Format(_T("%d samples, default Delta-N %u, data %u bytes"),
			m_pInstrument->GetEntryCount(), m_pInstrument->GetDefaultDeltaN(),
			static_cast<unsigned int>(m_pInstrument->GetSampleDataSize()));
	else
		Info = _T("No PVI loaded");
	SetDlgItemText(IDC_F4A_FILE_INFO, Info);

	UpdateSampleList();

	SetDlgItemInt(IDC_F4A_DELTAN, m_pInstrument->GetDeltaN(), FALSE);
	static_cast<CComboBox*>(GetDlgItem(IDC_F4A_PAN))->SetCurSel(m_pInstrument->GetPan());

	m_bUpdating = false;
}

void CInstrumentEditorF4A::OnBnClickedLoad()
{
	if (!m_pInstrument) return;

	CFileDialog Dlg(TRUE, _T("pvi"), NULL, OFN_HIDEREADONLY | OFN_FILEMUSTEXIST,
		_T("PVI sample banks (*.pvi)|*.pvi|All files (*.*)|*.*||"), this);
	if (Dlg.DoModal() != IDOK)
		return;

	CFile File;
	if (!File.Open(Dlg.GetPathName(), CFile::modeRead | CFile::typeBinary | CFile::shareDenyWrite)) {
		AfxMessageBox(_T("Could not open the file."), MB_ICONERROR);
		return;
	}
	ULONGLONG Length = File.GetLength();
	if (Length > CInstrumentF4A::MAX_PVI_SIZE) {
		AfxMessageBox(_T("The file is too large for an F4A instrument (limit: 524,287 bytes, 512 KiB - 1)."), MB_ICONERROR);
		return;
	}
	std::vector<unsigned char> Buf(static_cast<size_t>(Length));
	if (Length > 0 && File.Read(&Buf[0], static_cast<UINT>(Length)) != Length) {
		AfxMessageBox(_T("Could not read the file."), MB_ICONERROR);
		return;
	}
	if (!m_pInstrument->SetPvi(Buf.empty() ? nullptr : &Buf[0], Buf.size())) {
		AfxMessageBox(_T("This is not a valid PVI2 file."), MB_ICONERROR);
		return;
	}
	UpdateControls();
}

void CInstrumentEditorF4A::OnCbnSelchangeSample()
{
	if (m_bUpdating || !m_pInstrument) return;
	int Sel = static_cast<CComboBox*>(GetDlgItem(IDC_F4A_SAMPLE))->GetCurSel();
	if (Sel >= 0)
		m_pInstrument->SetSample(Sel);
}

void CInstrumentEditorF4A::OnCbnSelchangePan()
{
	if (m_bUpdating || !m_pInstrument) return;
	int Sel = static_cast<CComboBox*>(GetDlgItem(IDC_F4A_PAN))->GetCurSel();
	if (Sel >= 0)
		m_pInstrument->SetPan(Sel);
}

void CInstrumentEditorF4A::OnEnChangeDeltaN()
{
	if (m_bUpdating || !m_pInstrument) return;
	BOOL Ok = FALSE;
	UINT Value = GetDlgItemInt(IDC_F4A_DELTAN, &Ok, FALSE);
	if (Ok && Value <= 0xFFFF)
		m_pInstrument->SetDeltaN(Value);
}
