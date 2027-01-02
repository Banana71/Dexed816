//
// inputmonitor.cpp
//
// Dexed816 - writes the input events to the diagnostic log (SD:/system.log)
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
#include "inputmonitor.h"

#include <circle/timer.h>

#include "ky040input.h"
#include "../net/netlog.h"

// Interval of the rotation summary line in milliseconds
static const unsigned SummaryMillis = 1000;

CInputMonitor::CInputMonitor (CInputEventHandler *pNext, CKY040Input *pInput)
:	m_pNext (pNext),
	m_pInput (pInput),
	m_nRotateLeft (0),
	m_nRotateRight (0),
	m_nLastLost (0),
	m_nLastLogTicks (0)
{
}

const char *CInputMonitor::EventName (TInputEvent Event)
{
	switch (Event)
	{
	case TInputEvent::RotateLeft:		return "ROT-L";
	case TInputEvent::RotateRight:		return "ROT-R";
	case TInputEvent::ShortcutLeft:		return "SHORT-L";
	case TInputEvent::ShortcutRight:	return "SHORT-R";
	case TInputEvent::Press:		return "PRESS";
	case TInputEvent::Release:		return "RELEASE";
	case TInputEvent::Click:		return "CLICK";
	case TInputEvent::LongPress:		return "LONG";
	case TInputEvent::DoubleClick:		return "DOUBLE";
	default:				return "NONE";
	}
}

void CInputMonitor::OnInputEvent (TInputEvent Event)
{
	if (m_pNext != 0)
	{
		m_pNext->OnInputEvent (Event);
	}

	switch (Event)
	{
	case TInputEvent::RotateLeft:
		m_nRotateLeft++;
		break;

	case TInputEvent::RotateRight:
		m_nRotateRight++;
		break;

	default:
		// button gestures and shortcuts are rare and are logged immediately
		CNetLog::Write ("INPUT: %s", EventName (Event));
		break;
	}
}

void CInputMonitor::OnInputUpdate (void)
{
	if (m_pNext != 0)
	{
		m_pNext->OnInputUpdate ();
	}

	unsigned nTicks = CTimer::GetClockTicks ();
	if (nTicks - m_nLastLogTicks < SummaryMillis * (CLOCKHZ / 1000))
	{
		return;
	}

	unsigned nLostTotal = m_pInput != 0 ? m_pInput->GetLostSteps () : 0;
	unsigned nLost = nLostTotal - m_nLastLost;

	if (   m_nRotateLeft == 0
	    && m_nRotateRight == 0
	    && nLost == 0)
	{
		return;
	}

	CNetLog::Write ("INPUT: rot L=%u R=%u lost=%u",
			m_nRotateLeft, m_nRotateRight, nLost);

	m_nRotateLeft = 0;
	m_nRotateRight = 0;
	m_nLastLost = nLostTotal;
	m_nLastLogTicks = nTicks;
}
