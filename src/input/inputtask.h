//
// inputtask.h
//
// Dexed816 - task, which samples the hardware input and distributes the
//	      generic input events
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
#ifndef _input_inputtask_h
#define _input_inputtask_h

#include <circle/sched/task.h>
#include <circle/types.h>

#include "ky040input.h"

/// \class CInputEventHandler
/// \brief Receiver of the generic input events (implemented by the application)
class CInputEventHandler
{
public:
	virtual ~CInputEventHandler (void) {}

	/// \brief Called for every input event (task context)
	virtual void OnInputEvent (TInputEvent Event) = 0;

	/// \brief Called periodically by the input task (task context)
	virtual void OnInputUpdate (void) {}
};

/// \class CInputTask
/// \brief Samples and processes the input every 5 ms, never blocks the audio
class CInputTask : public CTask
{
public:
	CInputTask (CKY040Input *pInput, CInputEventHandler *pHandler);

	void Run (void) override;

private:
	static void EventStub (TInputEvent Event, void *pParam);

private:
	CKY040Input	 *m_pInput;
	CInputEventHandler *m_pHandler;
};

#endif
