//
// netlog.cpp
//
// Dexed816 - tiny append-only log file on the SD card (diagnostics)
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
#include "netlog.h"

#include <circle/string.h>
#include <circle/timer.h>
#include <stdarg.h>

const char *const CNetLog::FileName = "SD:/system.log";

FATFS	*CNetLog::s_pFileSystem = 0;
boolean	 CNetLog::s_bVerbose = FALSE;

void CNetLog::Initialize (FATFS *pFileSystem, boolean bEnabled)
{
	s_pFileSystem = pFileSystem;
	s_bVerbose = bEnabled;
}

void CNetLog::Reset (void)
{
	if (s_pFileSystem == 0)
	{
		return;
	}

	f_unlink (FileName);
}

void CNetLog::Write (const char *pFormat, ...)
{
	if (s_pFileSystem == 0 || pFormat == 0)
	{
		return;
	}

	CString Line;

	va_list Args;
	va_start (Args, pFormat);
	Line.FormatV (pFormat, Args);
	va_end (Args);

	CString Output;
	Output.Format ("%10u %s\r\n", (unsigned) CTimer::GetClockTicks (), (const char *) Line);

	FIL File;
	if (f_open (&File, FileName, FA_OPEN_APPEND | FA_WRITE) != FR_OK)
	{
		return;
	}

	UINT nWritten = 0;
	f_write (&File, (const char *) Output, Output.GetLength (), &nWritten);
	f_close (&File);
}
