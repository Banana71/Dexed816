//
// netlogdev.cpp
//
// Dexed816 - CDevice, which forwards the Circle logger output to SD:/system.log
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
#include "netlogdev.h"
#include "netlog.h"

CNetLogDevice::CNetLogDevice (void)
:	m_nLength (0)
{
	m_Line[0] = '\0';
}

CNetLogDevice::~CNetLogDevice (void)
{
}

int CNetLogDevice::Write (const void *pBuffer, size_t nCount)
{
	if (pBuffer == 0)
	{
		return 0;
	}

	const char *pChar = (const char *) pBuffer;

	for (size_t i = 0; i < nCount; i++)
	{
		char chChar = pChar[i];

		if (chChar == '\n')
		{
			FlushLine ();
		}
		else if ((u8) chChar >= 0x20 && (u8) chChar != 0x7F)
		{
			// control characters (and the escape sequences, which the logger
			// uses for bold/colors) are dropped
			if (m_nLength < MaxLineLength)
			{
				m_Line[m_nLength++] = chChar;
			}
		}
	}

	return (int) nCount;
}

void CNetLogDevice::FlushLine (void)
{
	if (m_nLength == 0)
	{
		return;
	}

	m_Line[m_nLength] = '\0';

	CNetLog::Write ("LOG: %s", m_Line);

	m_nLength = 0;
	m_Line[0] = '\0';
}
