//
// statusdisplay.h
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
#ifndef _statusdisplay_h
#define _statusdisplay_h

#include <circle/sched/mutex.h>
#include <circle/terminal.h>
#include <circle/types.h>

/// \class CStatusDisplay
/// \brief Screen-shaped two line status output, safe to be used from tasks
class CStatusDisplay
{
public:
	static const unsigned Columns = 16;	///< characters per line (128 px / 8 px)

public:
	/// \param pTerminal Terminal device on the SSD1306 (already initialised)
	CStatusDisplay (CTerminalDevice *pTerminal);

	/// \brief Clear the display and show two lines of text
	/// \param pLine1 Text for line 1 (NULL for an empty line)
	/// \param pLine2 Text for line 2 (NULL for an empty line)
	/// \note Text longer than Columns characters is truncated.
	void Show (const char *pLine1, const char *pLine2);

private:
	void WriteLine (const char *pText);

private:
	CTerminalDevice *m_pTerminal;
	CMutex		 m_Mutex;
};

#endif
