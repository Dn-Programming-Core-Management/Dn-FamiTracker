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

//
// Derived channel, F4A (Famicom 4bit ADPCM)
//

#include <memory>

class CInstrumentF4A;

class CChannelHandlerF4A : public CChannelHandler, public CChannelHandlerInterfaceF4A {
public:
	CChannelHandlerF4A();
	void	ResetChannel() override;
	void	RefreshChannel() override;

	void	SetF4AInstrument(std::shared_ptr<const CInstrumentF4A> pInst) override;
protected:
	void	HandleNote(int Note, int Octave) override;
	void	HandleEmptyNote() override;
	void	HandleCut() override;
	void	HandleRelease() override;
	bool	CreateInstHandler(inst_type_t Type) override;
	void	ClearRegisters() override;

private:
	void	KeyOn();
	void	Reset();

	std::shared_ptr<const CInstrumentF4A> m_pF4AInst;
	bool	m_bKeyOn;		// a new note must be started on the next refresh
	bool	m_bPlaying;		// a note was started and not reset yet
};
