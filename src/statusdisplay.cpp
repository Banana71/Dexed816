//
// statusdisplay.cpp
//
// Dexed816 - two line status output on the SSD1306 terminal (128x32, Font8x12)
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
#include "statusdisplay.h"

#include <circle/util.h>

CStatusDisplay::CStatusDisplay (CTerminalDevice *pTerminal,
				unsigned nColumns, unsigned nRows)
:	m_pTerminal (pTerminal),
	m_nColumns (nColumns),
	m_nRows (nRows)
{
	if (m_nColumns > MaxColumns)
	{
		m_nColumns = MaxColumns;
	}

	if (m_nColumns < 4)
	{
		m_nColumns = 4;		// a minimum of 4 characters stays usable
	}

	if (m_nRows == 0)
	{
		m_nRows = 1;
	}
}

void CStatusDisplay::Show (const char *pLine1, const char *pLine2)
{
	if (m_pTerminal == 0)
	{
		return;
	}

	// cursor home, line 1, cursor to row 2, line 2 - all in ONE Write() call,
	// which results in one single I2C transfer (no cleared frame in between,
	// so the display does not flicker). The kernel switches the terminal into
	// auto page mode, so writing the last column of a line does not scroll
	// the screen - all columns of the display can be used.
	char Buffer[2 * MaxColumns + 16];
	size_t nLength = 0;

	Buffer[nLength++] = '\x1B';
	Buffer[nLength++] = '[';
	Buffer[nLength++] = 'H';

	nLength += AppendLine (Buffer + nLength, pLine1);

	if (m_nRows >= 2)
	{
		Buffer[nLength++] = '\x1B';
		Buffer[nLength++] = '[';
		Buffer[nLength++] = '2';
		Buffer[nLength++] = ';';
		Buffer[nLength++] = '1';
		Buffer[nLength++] = 'H';

		nLength += AppendLine (Buffer + nLength, pLine2);
	}

	m_Mutex.Acquire ();

	m_pTerminal->Write (Buffer, nLength);

	m_Mutex.Release ();
}

size_t CStatusDisplay::AppendLine (char *pBuffer, const char *pText)
{
	size_t nLength = 0;

	if (pText != 0)
	{
		while (nLength < m_nColumns && pText[nLength] != '\0')
		{
			pBuffer[nLength] = pText[nLength];

			nLength++;
		}
	}

	// pad with spaces, so that shorter text overwrites the previous content
	while (nLength < m_nColumns)
	{
		pBuffer[nLength++] = ' ';
	}

	return nLength;
}
