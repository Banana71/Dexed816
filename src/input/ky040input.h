//
// ky040input.h
//
// Dexed816 - generic rotary encoder and push button input (KY-040)
// Copyright (C) 2027 Peter Berghoff
//
// The rotation is sampled by a short GPIO interrupt handler (quadrature
// table), the button is polled by Process(). All interpretation (resolution,
// debouncing, gestures, shortcuts) happens in Process(), which has to be
// called from the task context. No display, no file system and no application
// logic is used here.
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
#ifndef _input_ky040input_h
#define _input_ky040input_h

#include <circle/gpiomanager.h>
#include <circle/gpiopin.h>
#include <circle/types.h>

#include "eventqueue.h"
#include "inputevent.h"

/// \class CKY040Input
/// \brief Provides generic TInputEvent events from a KY-040 rotary encoder
class CKY040Input
{
public:
	typedef void TEventHandler (TInputEvent Event, void *pParam);

public:
	/// \param nCLKPin GPIO of the CLK pin (channel A)
	/// \param nDTPin GPIO of the DT pin (channel B)
	/// \param nSWPin GPIO of the push button (shortcut button)
	/// \param pGPIOManager GPIO manager for the rotation interrupts
	/// \param nDetents Quadrature transitions per event (4=full, 2=half, 1=quarter)
	/// \param nDoubleClickTimeoutMS Time window for a double click in ms
	/// \param nLongPressTimeoutMS Time for a long press in ms
	CKY040Input (unsigned nCLKPin, unsigned nDTPin, unsigned nSWPin,
		     CGPIOManager *pGPIOManager,
		     unsigned nDetents,
		     unsigned nDoubleClickTimeoutMS,
		     unsigned nLongPressTimeoutMS);
	~CKY040Input (void);

	/// \brief Connect the rotation interrupts and read the initial pin levels
	/// \return Initialisation successful?
	boolean Initialize (void);

	/// \brief Register the handler, which receives the events (task context)
	void RegisterEventHandler (TEventHandler *pHandler, void *pParam = 0);

	/// \brief Process the sampled hardware state (task context only)
	/// \note Must be called at least every 2 ms. Never call from an interrupt.
	void Process (void);

	/// \return Number of encoder steps, which were lost, because the queue was full
	unsigned GetLostSteps (void) const	{ return m_nLostSteps; }

private:
	void Emit (TInputEvent Event);
	void ProcessRotation (s32 nDirection);
	void ProcessGesture (unsigned nTicks);
	void ResetPress (void);

	static void EncoderInterruptStub (void *pParam);
	void EncoderInterrupt (void);

private:
	CGPIOPin m_CLKPin;
	CGPIOPin m_DTPin;
	CGPIOPin m_SWPin;

	CGPIOManager *m_pGPIOManager;
	boolean m_bInitialized;
	boolean m_bInterruptConnected;

	TEventHandler *m_pEventHandler;
	void *m_pEventParam;

	// raw rotation steps, filled in the interrupt handler
	// (64 entries: the queue has to bridge a display update of ~50 ms)
	CInputEventQueue<64> m_StepQueue;
	u8 m_nLastCLK;
	u8 m_nLastDT;
	s8 m_nLastDirection;		///< direction of the last valid step
	unsigned m_nLostSteps;

	// resolution
	unsigned m_nDetents;
	s32 m_nStepCounter;

	// button (polled in Process())
	unsigned m_nLastSWLevel;	///< last sampled level (HIGH = not pressed)
	unsigned m_nSwitchLevel;	///< debounced level
	unsigned m_nSwitchTicks;	///< ticks of the last level change
	boolean m_bSwitchDown;		///< button is (debounced) pressed

	// gesture state machine
	unsigned m_nPressTicks;		///< ticks of the first press of a sequence
	unsigned m_nClicks;		///< accepted presses of the current sequence
	boolean m_bPressConsumed;	///< press was used for a shortcut rotation
	boolean m_bLongPressSent;	///< long press event was already emitted

	unsigned m_nDoubleClickTimeoutMS;
	unsigned m_nLongPressTimeoutMS;
};

#endif
