//
// eventqueue.h
//
// Dexed816 - lock free single producer / single consumer queue for raw
//	      hardware events, which are collected in an interrupt handler
//	      and processed in the task context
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
#ifndef _input_eventqueue_h
#define _input_eventqueue_h

#include <circle/synchronize.h>
#include <circle/types.h>

/// \class CInputEventQueue
/// \brief Ring buffer for raw input events (ISR -> task)
///
/// PushIsr() may be called from the interrupt handler only, Pop() from the
/// task context only. The queue uses no locks and no dynamic memory. If the
/// queue is full, the new value is dropped (the caller can count that).
template <unsigned N>
class CInputEventQueue
{
public:
	CInputEventQueue (void)
	:	m_nRead (0),
		m_nWrite (0)
	{
	}

	/// \brief Append a value (interrupt context only)
	/// \return Queue had space for the value?
	boolean PushIsr (s8 nValue)
	{
		unsigned nWrite = m_nWrite;
		unsigned nNext = nWrite + 1;
		if (nNext >= N)
		{
			nNext = 0;
		}

		if (nNext == m_nRead)
		{
			return FALSE;			// queue is full
		}

		m_Buffer[nWrite] = nValue;

		// the buffer write must be visible before the index is updated
		DataMemBarrier ();

		m_nWrite = nNext;

		return TRUE;
	}

	/// \brief Remove the oldest value (task context only)
	/// \return A value was available?
	boolean Pop (s8 &rnValue)
	{
		unsigned nRead = m_nRead;
		if (nRead == m_nWrite)
		{
			return FALSE;			// queue is empty
		}

		rnValue = m_Buffer[nRead];

		unsigned nNext = nRead + 1;
		if (nNext >= N)
		{
			nNext = 0;
		}

		m_nRead = nNext;

		return TRUE;
	}

	/// \return Number of values in the queue (approximate, task context)
	unsigned GetCount (void) const
	{
		unsigned nWrite = m_nWrite;
		unsigned nRead = m_nRead;

		return nWrite >= nRead ? nWrite - nRead : N - nRead + nWrite;
	}

private:
	volatile s8	 m_Buffer[N];
	volatile unsigned m_nRead;
	volatile unsigned m_nWrite;
};

#endif
