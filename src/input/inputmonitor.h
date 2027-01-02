//
// inputmonitor.h
//
// Dexed816 - writes the input events to the diagnostic log (SD:/system.log)
// Copyright (C) 2027 Peter Berghoff
//
// The monitor is a CInputEventHandler, which forwards all events to the next
// handler and logs them. Button gestures and shortcut events are rare and are
// logged immediately, the rotation events are counted and written as one
// summary line per second (a log line costs a FatFs write).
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
#ifndef _input_inputmonitor_h
#define _input_inputmonitor_h

#include <circle/types.h>

#include "inputevent.h"
#include "inputtask.h"

class CKY040Input;

/// \class CInputMonitor
/// \brief Logs the input events and forwards them to the next handler
class CInputMonitor : public CInputEventHandler
{
public:
	/// \param pNext Next handler in the chain (may be 0)
	/// \param pInput Encoder input (for the count of lost steps, may be 0)
	CInputMonitor (CInputEventHandler *pNext, CKY040Input *pInput = 0);

	void OnInputEvent (TInputEvent Event) override;
	void OnInputUpdate (void) override;

private:
	static const char *EventName (TInputEvent Event);

private:
	CInputEventHandler *m_pNext;
	CKY040Input	   *m_pInput;

	unsigned m_nRotateLeft;
	unsigned m_nRotateRight;
	unsigned m_nLastLost;
	unsigned m_nLastLogTicks;
};

#endif
