//
// inputtask.cpp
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
#include "inputtask.h"

#include <circle/sched/scheduler.h>

// Period of the input task in milliseconds. It is the time resolution of the
// button debouncing and of the gesture detection. The loop itself only reads
// the pins and the queue, so a short period costs almost no CPU time.
static const unsigned InputTaskPeriodMS = 2;

CInputTask::CInputTask (CKY040Input *pInput, CInputEventHandler *pHandler)
:	CTask (TASK_STACK_SIZE),
	m_pInput (pInput),
	m_pHandler (pHandler)
{
}

void CInputTask::Run (void)
{
	if (m_pInput == 0)
	{
		return;
	}

	m_pInput->RegisterEventHandler (EventStub, this);

	for (;;)
	{
		// Process() only reads the sampled hardware state and the queued
		// rotation steps, it does not block and never touches audio or network.
		m_pInput->Process ();

		if (m_pHandler != 0)
		{
			m_pHandler->OnInputUpdate ();
		}

		// MsSleep() gives the CPU to the audio loop and to the other tasks
		CScheduler::Get ()->MsSleep (InputTaskPeriodMS);
	}
}

void CInputTask::EventStub (TInputEvent Event, void *pParam)
{
	CInputTask *pThis = static_cast<CInputTask *> (pParam);
	if (pThis != 0 && pThis->m_pHandler != 0)
	{
		pThis->m_pHandler->OnInputEvent (Event);
	}
}
