//
// ky040input.cpp
//
// Dexed816 - generic rotary encoder and push button input (KY-040)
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
#include "ky040input.h"

#include <circle/timer.h>

// Time, the button level has to be stable, before it is accepted (milliseconds)
static const unsigned DebounceMillis = 20;

// Quadrature direction lookup table
// Indexed by (oldCLK << 3) | (oldDT << 2) | (newCLK << 1) | newDT:
// -1 = counter-clockwise, 0 = no step, +1 = clockwise
// (same table as in Circle's KY-040 driver, addon/sensor/ky040.cpp)
static const s8 s_EncoderDirection[16] =
{
	 0,	// 0000: 00 -> 00 no change
	-1,	// 0001: 00 -> 01 counter-clockwise
	 1,	// 0010: 00 -> 10 clockwise
	 0,	// 0011: 00 -> 11 invalid (both pins changed)
	 1,	// 0100: 01 -> 00 clockwise
	 0,	// 0101: 01 -> 01 no change
	 0,	// 0110: 01 -> 10 invalid (both pins changed)
	-1,	// 0111: 01 -> 11 counter-clockwise
	-1,	// 1000: 10 -> 00 counter-clockwise
	 0,	// 1001: 10 -> 01 invalid (both pins changed)
	 0,	// 1010: 10 -> 10 no change
	 1,	// 1011: 10 -> 11 clockwise
	 0,	// 1100: 11 -> 00 invalid (both pins changed)
	 1,	// 1101: 11 -> 01 clockwise
	-1,	// 1110: 11 -> 10 counter-clockwise
	 0	// 1111: 11 -> 11 no change
};

static unsigned MillisToTicks (unsigned nMillis)
{
	return nMillis * (CLOCKHZ / 1000);
}

CKY040Input::CKY040Input (unsigned nCLKPin, unsigned nDTPin, unsigned nSWPin,
			  CGPIOManager *pGPIOManager,
			  unsigned nDetents,
			  unsigned nDoubleClickTimeoutMS,
			  unsigned nLongPressTimeoutMS)
:	m_CLKPin (nCLKPin, GPIOModeInputPullUp, pGPIOManager),
	m_DTPin (nDTPin, GPIOModeInputPullUp, pGPIOManager),
	m_SWPin (nSWPin, GPIOModeInputPullUp, pGPIOManager),
	m_pGPIOManager (pGPIOManager),
	m_bInitialized (FALSE),
	m_bInterruptConnected (FALSE),
	m_pEventHandler (0),
	m_pEventParam (0),
	m_nLastCLK (HIGH),
	m_nLastDT (HIGH),
	m_nLastDirection (0),
	m_nLostSteps (0),
	m_nDetents (nDetents > 0 ? nDetents : 4),
	m_nStepCounter (0),
	m_nLastSWLevel (HIGH),
	m_nSwitchLevel (HIGH),
	m_nSwitchTicks (0),
	m_bSwitchDown (FALSE),
	m_nPressTicks (0),
	m_nClicks (0),
	m_bPressConsumed (FALSE),
	m_bLongPressSent (FALSE),
	m_nDoubleClickTimeoutMS (nDoubleClickTimeoutMS),
	m_nLongPressTimeoutMS (nLongPressTimeoutMS)
{
}

CKY040Input::~CKY040Input (void)
{
	if (m_bInterruptConnected)
	{
		m_pEventHandler = 0;

		m_CLKPin.DisableInterrupt2 ();
		m_CLKPin.DisableInterrupt ();
		m_CLKPin.DisconnectInterrupt ();

		m_DTPin.DisableInterrupt2 ();
		m_DTPin.DisableInterrupt ();
		m_DTPin.DisconnectInterrupt ();

		m_bInterruptConnected = FALSE;
	}
}

boolean CKY040Input::Initialize (void)
{
	if (m_bInitialized)
	{
		return TRUE;
	}

	if (m_pGPIOManager == 0)
	{
		return FALSE;			// interrupts are required
	}

	// Remember the initial levels, so that the first interrupt does not
	// generate a spurious step.
	m_nLastCLK = (u8) m_CLKPin.Read ();
	m_nLastDT = (u8) m_DTPin.Read ();

	m_nLastSWLevel = m_SWPin.Read ();	// 0 = pressed (pull-up)
	m_nSwitchLevel = m_nLastSWLevel;
	m_nSwitchTicks = CTimer::GetClockTicks ();

	m_CLKPin.ConnectInterrupt (EncoderInterruptStub, this);
	m_DTPin.ConnectInterrupt (EncoderInterruptStub, this);

	m_CLKPin.EnableInterrupt (GPIOInterruptOnFallingEdge);
	m_CLKPin.EnableInterrupt2 (GPIOInterruptOnRisingEdge);
	m_DTPin.EnableInterrupt (GPIOInterruptOnFallingEdge);
	m_DTPin.EnableInterrupt2 (GPIOInterruptOnRisingEdge);

	m_bInterruptConnected = TRUE;
	m_bInitialized = TRUE;

	return TRUE;
}

void CKY040Input::RegisterEventHandler (TEventHandler *pHandler, void *pParam)
{
	m_pEventHandler = pHandler;
	m_pEventParam = pParam;
}

void CKY040Input::Emit (TInputEvent Event)
{
	if (Event != TInputEvent::None && m_pEventHandler != 0)
	{
		(*m_pEventHandler) (Event, m_pEventParam);
	}
}

void CKY040Input::ResetPress (void)
{
	m_nClicks = 0;
	m_bPressConsumed = FALSE;
	m_bLongPressSent = FALSE;
}

void CKY040Input::ProcessRotation (s32 nDirection)
{
	if (m_bSwitchDown)
	{
		// The button is held while rotating: this is a shortcut. The press
		// is consumed, so no click, double click or long press is generated
		// for it (same behaviour as DreamDexed).
		m_bPressConsumed = TRUE;
		m_nClicks = 0;

		Emit (nDirection > 0 ? TInputEvent::ShortcutRight
				     : TInputEvent::ShortcutLeft);
	}
	else
	{
		Emit (nDirection > 0 ? TInputEvent::RotateRight
				     : TInputEvent::RotateLeft);
	}
}

void CKY040Input::ProcessGesture (unsigned nTicks)
{
	if (m_nClicks == 0 || m_bPressConsumed)
	{
		return;
	}

	unsigned nElapsedMS = (nTicks - m_nPressTicks) / (CLOCKHZ / 1000);

	if (m_bSwitchDown)
	{
		// a single press, which is still held down, may become a long press
		if (   m_nClicks == 1
		    && !m_bLongPressSent
		    && nElapsedMS >= m_nLongPressTimeoutMS)
		{
			m_bLongPressSent = TRUE;

			Emit (TInputEvent::LongPress);
		}

		return;
	}

	if (m_nClicks == 1)
	{
		// The button was released: a click is only generated, if the double
		// click time window has expired without a second press.
		if (nElapsedMS >= m_nDoubleClickTimeoutMS)
		{
			ResetPress ();

			Emit (TInputEvent::Click);
		}

		return;
	}

	// two presses: either a double click (emitted on release) or the
	// interaction ran out of time
	if (nElapsedMS >= m_nLongPressTimeoutMS)
	{
		ResetPress ();
	}
}

void CKY040Input::Process (void)
{
	if (!m_bInitialized)
	{
		return;
	}

	unsigned nTicks = CTimer::GetClockTicks ();

	// --- rotation steps, collected by the interrupt handler ---
	s8 nStep;
	while (m_StepQueue.Pop (nStep))
	{
		// The signed steps are simply summed up: the contact bouncing of the
		// KY-040 produces short sequences of +/-1, which cancel out by
		// themselves. (Resetting the counter on a direction change would let
		// the bounce prevent nearly every step - the encoder would feel dead.)
		m_nStepCounter += nStep;

		if (m_nStepCounter >= (s32) m_nDetents)
		{
			m_nStepCounter -= (s32) m_nDetents;

			ProcessRotation (+1);
		}
		else if (m_nStepCounter <= -(s32) m_nDetents)
		{
			m_nStepCounter += (s32) m_nDetents;

			ProcessRotation (-1);
		}
	}

	// --- button: sampling and debouncing ---
	unsigned nLevel = m_SWPin.Read ();		// 0 = pressed (pull-up)

	if (nLevel != m_nLastSWLevel)
	{
		m_nLastSWLevel = nLevel;
		m_nSwitchTicks = nTicks;
	}
	else if (   nLevel != m_nSwitchLevel
		 && nTicks - m_nSwitchTicks >= MillisToTicks (DebounceMillis))
	{
		m_nSwitchLevel = nLevel;

		if (nLevel == LOW)
		{
			// press accepted
			m_bSwitchDown = TRUE;

			if (m_nClicks == 0)
			{
				m_nPressTicks = nTicks;
				m_bPressConsumed = FALSE;
				m_bLongPressSent = FALSE;
			}

			if (m_nClicks < 2)
			{
				m_nClicks++;
			}

			Emit (TInputEvent::Press);
		}
		else
		{
			// release accepted
			m_bSwitchDown = FALSE;

			Emit (TInputEvent::Release);

			if (m_bPressConsumed || m_bLongPressSent)
			{
				// no click after a shortcut rotation or a long press
				ResetPress ();
			}
			else if (m_nClicks >= 2)
			{
				ResetPress ();

				Emit (TInputEvent::DoubleClick);
			}
		}
	}

	// --- gesture timeouts ---
	ProcessGesture (nTicks);
}

void CKY040Input::EncoderInterruptStub (void *pParam)
{
	CKY040Input *pThis = static_cast<CKY040Input *> (pParam);
	if (pThis != 0)
	{
		pThis->EncoderInterrupt ();
	}
}

void CKY040Input::EncoderInterrupt (void)
{
	// Keep this handler short: only sample the pins and queue the step.
	unsigned nCLK = m_CLKPin.Read ();
	unsigned nDT = m_DTPin.Read ();

	unsigned nOldState = (unsigned) ((m_nLastCLK << 1) | m_nLastDT);
	unsigned nNewState = (nCLK << 1) | nDT;

	unsigned nIndex = (unsigned) ((m_nLastCLK << 3) | (m_nLastDT << 2)
				      | (nCLK << 1) | nDT);

	s8 nDirection = s_EncoderDirection[nIndex & 0x0F];

	m_nLastCLK = (u8) nCLK;
	m_nLastDT = (u8) nDT;

	if (nDirection != 0)
	{
		m_nLastDirection = nDirection;
	}
	else if (nNewState != nOldState)
	{
		// Both pins changed at once (two transitions within one interrupt
		// latency, e.g. while the CPU was busy or the contacts were bouncing).
		// The direction table cannot resolve this jump, so it is counted as
		// two steps in the direction of the last valid step. Otherwise fast
		// rotations would silently lose steps.
		if (m_nLastDirection == 0)
		{
			return;			// direction is still unknown
		}

		nDirection = m_nLastDirection > 0 ? 2 : -2;
	}
	else
	{
		return;				// no change (or a pending event of the other pin)
	}

	if (!m_StepQueue.PushIsr (nDirection))
	{
		m_nLostSteps++;
	}
}
