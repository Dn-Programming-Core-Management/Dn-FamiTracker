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
#include "ChannelHandlerInterface.h"
#include "InstHandlerF4A.h"

void CInstHandlerF4A::LoadInstrument(std::shared_ptr<CInstrument> pInst)
{
	m_pInstrument = pInst;
	Apply();
}

void CInstHandlerF4A::TriggerInstrument()
{
	Apply();
}

void CInstHandlerF4A::ReleaseInstrument()
{
}

void CInstHandlerF4A::UpdateInstrument()
{
}

// Passes the instrument to the channel; the channel reads the sample, Delta-N and pan at key on.
void CInstHandlerF4A::Apply()
{
	auto pInterface = dynamic_cast<CChannelHandlerInterfaceF4A*>(m_pInterface);
	if (pInterface == nullptr) return;
	pInterface->SetF4AInstrument(std::dynamic_pointer_cast<const CInstrumentF4A>(m_pInstrument));
	m_pInterface->SetVolume(15);		// the instrument itself has no volume envelope
}
