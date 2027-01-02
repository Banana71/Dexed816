//
// inputtest.h
//
// Dexed816 - input test screen (last rotation, rotation counter, raw button
//	      event, gesture and shortcut) on the two line status display
// Copyright (C) 2027 Peter Berghoff
//
// The test screen is separated from the input layer: it is only one possible
// receiver of CInputEventHandler events and contains no hardware access.
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
//
#ifndef _inputtest_h
#define _inputtest_h

#include <circle/types.h>

#include "input/inputevent.h"
#include "input/inputtask.h"
#include "statusdisplay.h"

/// \class CInputTestDisplay
/// \brief Shows the events of the generic input layer on the status display
///
/// Line 1: last rotation direction and the rotation counter
/// Line 2 (alternating every 1.5 s): last raw button event (Press/Release) or
///         last gesture and last shortcut event
class CInputTestDisplay : public CInputEventHandler
{
public:
	/// \param pStatus Status display (must stay valid while the task runs)
	/// \param nRefreshMillis Minimum time between two screen updates
	CInputTestDisplay (CStatusDisplay *pStatus, unsigned nRefreshMillis = 200);

	void OnInputEvent (TInputEvent Event) override;
	void OnInputUpdate (void) override;

private:
	void Refresh (void);

private:
	CStatusDisplay *m_pStatus;

	s32 m_nCounter;
	TInputEvent m_LastRotation;
	TInputEvent m_LastRaw;
	TInputEvent m_LastGesture;
	TInputEvent m_LastShortcut;

	unsigned m_nStartTicks;
	unsigned m_nLastRefreshTicks;
	unsigned m_nRefreshMillis;

	char m_LastLine1[24];		///< last text written to the display
	char m_LastLine2[24];
};

#endif
