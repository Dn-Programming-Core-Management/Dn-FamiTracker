/*
** Dn-FamiTracker - NES/Famicom sound tracker
** Copyright (C) 2020-2027 D.P.C.M.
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
#include "FamiTracker.h"
#include "ConfigVersion.h"
#include "FamiTrackerTypes.h"
#include "Settings.h"
#include <algorithm>  // std::clamp
#include <iterator>  // std::size

// parallel arrays are said to be evil. How can we exorcise this?
// TODO: convert CConfigVersion::VERSION_TEXT, CConfigVersion::MAX_EFFECT_INDEX into stVerInfo type

const CString CConfigVersion::VERSION_TEXT[] = {
	_T("FamiTracker 0.2.2"),
	_T("FamiTracker 0.2.4"),
	_T("FamiTracker 0.2.5"),
	_T("FamiTracker 0.2.6"),
	_T("FamiTracker 0.2.7"),
	_T("FamiTracker 0.2.9 - 0.3.0"),
	_T("FamiTracker 0.3.0 re-release"),
	_T("FamiTracker 0.3.5 beta 0"),
	_T("FamiTracker 0.3.5"),
	_T("FamiTracker 0.3.6 beta 1 - 0.3.6 beta 3"),
	_T("FamiTracker 0.3.6 beta 4 - 0.3.6"),
	_T("FamiTracker 0.3.7 beta 0"),
	_T("FamiTracker 0.3.7"),
	_T("FamiTracker 0.3.8 beta 0"),
	_T("FamiTracker 0.3.8 beta 1 - 0.3.8 beta 5"),
	_T("FamiTracker 0.4.0 - 0.4.1"),
	_T("FamiTracker 0.4.2 beta 1 - 0.4.6"),
	_T("0CC-FamiTracker 0.1.0 - 0.1.1"),
	_T("0CC-FamiTracker 0.2.0 - 0.3.1"),
	_T("0CC-FamiTracker 0.3.2 - 0.3.3"),		// DETUNETABLES
	_T("0CC-FamiTracker 0.3.4 - 0.3.7"),		// GROOVES
	_T("0CC-FamiTracker 0.3.8"),
	_T("0CC-FamiTracker 0.3.9"),
	_T("0CC-FamiTracker 0.3.10"),
	_T("0CC-FamiTracker 0.3.11"),				// BOOKMARKS
	_T("0CC-FamiTracker 0.3.12 - 0.3.14.1"),
	_T("0CC-FamiTracker 0.3.14.2"),						// PARAMS_EXTRA
	_T("0CC-FamiTracker 0.3.14.3 - Dn-FamiTracker j0.5.3"),	// Tuning in PARAMS_EXTRA
	_T("Dn-FamiTracker j0.6.0a"),	// EF_PHASE_RESET
	_T("Dn-FamiTracker Dn0.3.0.0 - Dn0.4.0.1"),	// EF_HARMONIC
	_T("Dn-FamiTracker Dn0.5.0.0"),	// EF_TARGET_VOLUME_SLIDE,  effect order borked
	_T("Current version"),		// TUNING, effect order fixed
};

const effect_t CConfigVersion::MAX_EFFECT_INDEX[] = {
	EF_SWEEPDOWN,			// 0.2.2
	EF_TREMOLO,				// 0.2.4
	EF_PITCH,				// 0.2.5
	EF_DAC,					// 0.2.6
	EF_SAMPLE_OFFSET,		// 0.2.7
	EF_VOLUME_SLIDE,		// 0.2.9
	EF_VOLUME_SLIDE,
	EF_RETRIGGER,			// 0.3.5b0
	EF_RETRIGGER,
	EF_RETRIGGER,
	EF_RETRIGGER,
	EF_FDS_MOD_SPEED_LO,	// 0.3.7b0
	EF_DPCM_PITCH,			// 0.3.7
	EF_DPCM_PITCH,
	EF_DPCM_PITCH,
	EF_DPCM_PITCH,
	EF_SUNSOFT_ENV_TYPE,	// 0.4.2 (actually 0.4.1 already had 5B effects)
	EF_SUNSOFT_ENV_TYPE,
	EF_NOTE_RELEASE,		// 0CC 0.2.0
	EF_NOTE_RELEASE,
	EF_GROOVE,				// 0CC 0.3.4
	EF_TRANSPOSE,			// 0CC 0.3.8
	EF_N163_WAVE_BUFFER,	// 0CC 0.3.9
	EF_FDS_VOLUME,			// 0CC 0.3.10
	EF_FDS_VOLUME,
	EF_FDS_MOD_BIAS,		// 0CC 0.3.12
	EF_FDS_MOD_BIAS,		// 0CC 0.3.14.2
	EF_FDS_MOD_BIAS,		// 0CC 0.3.14.3
	EF_PHASE_RESET,		// j0.6.0a
	EF_HARMONIC,		// Dn0.3.0.0
	EF_TARGET_VOLUME_SLIDE,		// Dn0.5.0.0
	EF_TARGET_VOLUME_SLIDE,		// Dn0.5.0.1+
};

const stVerInfo CConfigVersion::VERSION_INFO[] = {
	{
		_T("FamiTracker 0.2.2"),
		EF_SWEEPDOWN,
		0x0200,
		0,
		{1, 1, 0, 1, 1, 1, 1, 1}
	},
	{
		_T("FamiTracker 0.2.4"),
		EF_TREMOLO,
		0x0201,
		0,
		{1, 1, 1, 1, 1, 1, 1, 1}
	},
	{
		_T("FamiTracker 0.2.5"),
		EF_PITCH,
		0x0203,
		0,
		{1, 1, 1, 1, 2, 1, 1, 1}
	},
	{
		_T("FamiTracker 0.2.6"),
		EF_DAC,
		0x0203,
		0,
		{2, 1, 2, 2, 2, 2, 2, 1}
	},
	{
		_T("FamiTracker 0.2.7"),
		EF_SAMPLE_OFFSET,
		0x0300,
		0,
		{2, 1, 2, 2, 3, 3, 3, 1}
	},
	{
		_T("FamiTracker 0.2.9 - 0.3.0"),
		EF_VOLUME_SLIDE,
		0x0300,
		0,
		{2, 1, 2, 2, 3, 3, 3, 1, 1}
	},
	{
		_T("FamiTracker 0.3.0 re-release"),
		EF_VOLUME_SLIDE,
		0x0410,
		1,
		{2, 1, 2, 2, 4, 3, 3, 1, 1}
	},
	{
		_T("FamiTracker 0.3.5 beta 0"),
		EF_RETRIGGER,
		0x0420,
		0,
		{3, 1, 2, 2, 4, 3, 3, 1, 1}
	},
	{
		_T("FamiTracker 0.3.5"),
		EF_RETRIGGER,
		0x0420,
		0,
		{3, 1, 2, 2, 5, 3, 3, 1, 5}
	},
};

const CString MODULE_ERROR_DESC[] = {
	_T("None: Perform no validation at all while loading or saving modules. "
	   "The tracker might crash or enter an inconsistent state."),
	_T("Default: Perform the usual error checking."),
	_T("Strict: Validate all modules so that they do not contain any illegal data."),
};
static_assert(std::size(MODULE_ERROR_DESC) == MODULE_ERROR_MAX + 1);

// CConfigVersion dialog

IMPLEMENT_DYNAMIC(CConfigVersion, CPropertyPage)
CConfigVersion::CConfigVersion()
	: CPropertyPage(CConfigVersion::IDD), m_cComboVersion(nullptr), m_cSliderErrorLevel(nullptr)
{
}

CConfigVersion::~CConfigVersion()
{
	SAFE_RELEASE(m_cComboVersion);
	SAFE_RELEASE(m_cSliderErrorLevel);
}

void CConfigVersion::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
}

void CConfigVersion::UpdateInfo()
{
	GetDlgItem(IDC_STATIC_VERSION_ERROR)->SetWindowText(MODULE_ERROR_DESC[m_iModuleErrorLevel]);
}

BEGIN_MESSAGE_MAP(CConfigVersion, CPropertyPage)
	ON_WM_VSCROLL()
	ON_WM_HSCROLL()
	ON_NOTIFY(NM_CUSTOMDRAW, IDC_SLIDER_VERSION_ERRORLEVEL, OnNMCustomdrawSliderVersionErrorlevel)
END_MESSAGE_MAP()


// CConfigVersion message handlers

BOOL CConfigVersion::OnInitDialog()
{
	CPropertyPage::OnInitDialog();

#ifndef _DEBUG
	GetDlgItem(IDC_COMBO_VERSION_SELECT)->EnableWindow(FALSE);
	GetDlgItem(IDC_CHECK_VERSION_LOAD)->EnableWindow(FALSE);
	GetDlgItem(IDC_CHECK_VERSION_EDIT)->EnableWindow(FALSE);
	GetDlgItem(IDC_CHECK_VERSION_SAVE)->EnableWindow(FALSE);
#endif

	m_iModuleErrorLevel = std::clamp(
		theApp.GetSettings()->Version.iErrorLevel,
		0,
		(int) MODULE_ERROR_MAX);

	m_cComboVersion = new CComboBox();
	m_cComboVersion->SubclassDlgItem(IDC_COMBO_VERSION_SELECT, this);

	for (size_t i = 0; i < sizeof(VERSION_TEXT) / sizeof(CString); i++)
		m_cComboVersion->AddString(VERSION_TEXT[i]);
	m_cComboVersion->SetCurSel(m_cComboVersion->GetCount() - 1); // TODO: add to registry

	m_cSliderErrorLevel = new CSliderCtrl();
	m_cSliderErrorLevel->SubclassDlgItem(IDC_SLIDER_VERSION_ERRORLEVEL, this);
	m_cSliderErrorLevel->SetRange(MODULE_ERROR_NONE, MODULE_ERROR_MAX);
	m_cSliderErrorLevel->SetPos(MODULE_ERROR_MAX - m_iModuleErrorLevel);

	UpdateInfo();

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}

BOOL CConfigVersion::OnApply()
{
#ifndef _DEBUG
	if (m_iModuleErrorLevel == MODULE_ERROR_NONE) {
		AfxMessageBox(IDS_MODULE_ERROR_NONE, MB_ICONERROR);
		return false;
	}
#endif
	theApp.GetSettings()->Version.iErrorLevel = m_iModuleErrorLevel;

	return CPropertyPage::OnApply();
}

void CConfigVersion::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	UpdateInfo();
	CPropertyPage::OnVScroll(nSBCode, nPos, pScrollBar);
}

void CConfigVersion::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	UpdateInfo();
	CPropertyPage::OnHScroll(nSBCode, nPos, pScrollBar);
}

void CConfigVersion::OnNMCustomdrawSliderVersionErrorlevel(NMHDR *pNMHDR, LRESULT *pResult)
{
	int NewLevel = MODULE_ERROR_MAX - m_cSliderErrorLevel->GetPos();
	if (m_iModuleErrorLevel != NewLevel) {
		m_iModuleErrorLevel = NewLevel;
		SetModified();
	}

	*pResult = 0;
}
