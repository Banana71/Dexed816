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

#include <circle/device.h>
#include <circle/sched/mutex.h>
#include <circle/types.h>

/// \class CStatusDisplay
/// \brief Screen-shaped two line status output, safe to be used from tasks
///
/// The geometry (columns and rows) comes from the hardware configuration
/// (hardware.ini) and is clamped to the size of the real display terminal.
/// The complete frame is written with ONE terminal Write(), which results in
/// one single I2C transfer. A screen clear would produce a second (black)
/// frame and visible flickering, so the previous content is overwritten.
class CStatusDisplay
{
public:
	/// \return Maximum number of usable columns
	static const unsigned MaxColumns = 40;

public:
	/// \param pDevice Character device of the display (terminal on the SSD1306
	///		   or HD44780), already initialised and in auto page mode
	/// \param nColumns Characters per line (LCDColumns, clamped to the display)
	/// \param nRows Text rows (LCDRows, clamped to the display)
	CStatusDisplay (CDevice *pDevice,
			unsigned nColumns = 16, unsigned nRows = 2);

	/// \return Usable characters per line
	/// \note The terminal runs in auto page mode (see kernel.cpp), so the last
	///	   column of a line can be used without scrolling the screen.
	unsigned GetColumns (void) const	{ return m_nColumns; }
	/// \return Usable text rows
	unsigned GetRows (void) const		{ return m_nRows; }

	/// \brief Overwrite the display with two lines of text
	/// \param pLine1 Text for line 1 (NULL for an empty line)
	/// \param pLine2 Text for line 2 (NULL for an empty line)
	/// \note Text longer than GetColumns() characters is truncated, shorter
	///	   text is padded with spaces. Line 2 is only shown, if the display
	///	   has at least two rows.
	void Show (const char *pLine1, const char *pLine2);

private:
	size_t AppendLine (char *pBuffer, const char *pText);

private:
	CDevice		*m_pDevice;
	unsigned	 m_nColumns;
	unsigned	 m_nRows;
	CMutex		 m_Mutex;
};

#endif
