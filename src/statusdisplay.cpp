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
}

void CStatusDisplay::Show (const char *pLine1, const char *pLine2)
{
	if (m_pTerminal == 0)
	{
		return;
	}

	m_Mutex.Acquire ();

	m_pTerminal->Write ("\x1B[H\x1B[J", 6);		// cursor home and clear screen

	WriteLine (pLine1);

	if (m_nRows >= 2)
	{
		m_pTerminal->Write ("\n", 1);
		WriteLine (pLine2);
	}

	m_Mutex.Release ();
}

void CStatusDisplay::WriteLine (const char *pText)
{
	if (pText == 0)
	{
		return;
	}

	size_t nLength = strlen (pText);
	if (nLength > m_nColumns)
	{
		nLength = m_nColumns;
	}

	if (nLength > 0)
	{
		m_pTerminal->Write (pText, nLength);
	}
}
