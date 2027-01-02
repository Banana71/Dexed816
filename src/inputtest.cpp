//
// inputtest.cpp
//
// Dexed816 - input test screen on the two line status display
// Copyright (C) 2027 Peter Berghoff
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
#include "inputtest.h"

#include <circle/string.h>
#include <circle/timer.h>
#include <circle/util.h>

// Default time between two screen updates in milliseconds. With the fast I2C
// clock (400 kHz, ~12 ms per screen) the caller uses a smaller value.
static const unsigned DefaultRefreshMillis = 200;

// Time, after which the second line changes to the other page
static const unsigned PageMillis = 1500;

static const char *RawName (TInputEvent Event)
{
	switch (Event)
	{
	case TInputEvent::Press:	return "PRESS";
	case TInputEvent::Release:	return "RELEASE";
	default:			return "----";
	}
}

static const char *GestureName (TInputEvent Event)
{
	switch (Event)
	{
	case TInputEvent::Click:	return "CLICK";
	case TInputEvent::LongPress:	return "LONG";
	case TInputEvent::DoubleClick:	return "DBL";
	default:			return "----";
	}
}

static const char *ShortcutName (TInputEvent Event)
{
	switch (Event)
	{
	case TInputEvent::ShortcutLeft:		return "LEFT";
	case TInputEvent::ShortcutRight:	return "RIGHT";
	default:				return "-";
	}
}

CInputTestDisplay::CInputTestDisplay (CStatusDisplay *pStatus, unsigned nRefreshMillis)
:	m_pStatus (pStatus),
	m_nCounter (0),
	m_LastRotation (TInputEvent::None),
	m_LastRaw (TInputEvent::None),
	m_LastGesture (TInputEvent::None),
	m_LastShortcut (TInputEvent::None),
	m_nStartTicks (CTimer::GetClockTicks ()),
	m_nLastRefreshTicks (0),
	m_nRefreshMillis (nRefreshMillis > 0 ? nRefreshMillis : DefaultRefreshMillis)
{
	m_LastLine1[0] = '\0';
	m_LastLine2[0] = '\0';
}

void CInputTestDisplay::OnInputEvent (TInputEvent Event)
{
	switch (Event)
	{
	case TInputEvent::RotateLeft:
		m_LastRotation = Event;
		m_nCounter--;
		break;

	case TInputEvent::RotateRight:
		m_LastRotation = Event;
		m_nCounter++;
		break;

	case TInputEvent::ShortcutLeft:
	case TInputEvent::ShortcutRight:
		m_LastShortcut = Event;
		break;

	case TInputEvent::Press:
	case TInputEvent::Release:
		m_LastRaw = Event;
		break;

	case TInputEvent::Click:
	case TInputEvent::LongPress:
	case TInputEvent::DoubleClick:
		m_LastGesture = Event;
		break;

	default:
		return;
	}

	Refresh ();
}

void CInputTestDisplay::OnInputUpdate (void)
{
	Refresh ();
}

void CInputTestDisplay::Refresh (void)
{
	if (m_pStatus == 0)
	{
		return;
	}

	unsigned nTicks = CTimer::GetClockTicks ();

	if (nTicks - m_nLastRefreshTicks < m_nRefreshMillis * (CLOCKHZ / 1000))
	{
		return;
	}

	const char *pDirection = "---";
	switch (m_LastRotation)
	{
	case TInputEvent::RotateLeft:	pDirection = "LEFT";	break;
	case TInputEvent::RotateRight:	pDirection = "RIGHT";	break;
	default:						break;
	}

	CString Line1;
	if (m_nCounter < 0)
	{
		Line1.Format ("ROT %s -%u", pDirection, (unsigned) -m_nCounter);
	}
	else
	{
		Line1.Format ("ROT %s %u", pDirection, (unsigned) m_nCounter);
	}

	CString Line2;
	if (((nTicks - m_nStartTicks) / (PageMillis * (CLOCKHZ / 1000))) & 1)
	{
		Line2.Format ("G:%s S:%s", GestureName (m_LastGesture),
			      ShortcutName (m_LastShortcut));
	}
	else
	{
		Line2.Format ("RAW %s", RawName (m_LastRaw));
	}

	// do not write to the display, if nothing has changed
	if (   strcmp ((const char *) Line1, m_LastLine1) == 0
	    && strcmp ((const char *) Line2, m_LastLine2) == 0)
	{
		return;
	}

	m_nLastRefreshTicks = nTicks;

	strncpy (m_LastLine1, (const char *) Line1, sizeof m_LastLine1 - 1);
	m_LastLine1[sizeof m_LastLine1 - 1] = '\0';

	strncpy (m_LastLine2, (const char *) Line2, sizeof m_LastLine2 - 1);
	m_LastLine2[sizeof m_LastLine2 - 1] = '\0';

	m_pStatus->Show ((const char *) Line1, (const char *) Line2);
}
