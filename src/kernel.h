//
// kernel.h
//
// Dexed816 - bare metal FM synthesizer for Raspberry Pi
// Copyright (C) 2027 Peter Berghoff
//
// Based on the Circle sample programs
// (Circle - A C++ bare metal environment for Raspberry Pi,
//  Copyright (C) 2014  R. Stange <rsta2@o2online.de>).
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
#ifndef _kernel_h
#define _kernel_h

#include <circle/actled.h>
#include <circle/devicenameservice.h>
#include <circle/font.h>
#include <circle/i2cmaster.h>
#include <circle/logger.h>
#include <circle/macros.h>
#include <circle/terminal.h>
#include <display/ssd1306display.h>
#include <circle/types.h>

enum TShutdownMode
{
	ShutdownNone,
	ShutdownHalt,
	ShutdownReboot
};

class CKernel
{
public:
	CKernel (void);
	~CKernel (void);

	boolean Initialize (void);

	TShutdownMode Run (void);

private:
	/// \brief Clear the display and write the two status lines
	void WriteStatus (const char *pLine1, const char *pLine2);

	/// \brief Signal a failed initialisation step on the Act LED and halt forever<br>
	/// \param nCode Number of the failed step (ERROR_* in kernel.cpp)
	void ErrorBlink (unsigned nCode) NORETURN;

private:
	// do not change this order
	CActLED			m_ActLED;
	CDeviceNameService	m_DeviceNameService;
	CLogger			m_Logger;		// deliberately without output target
	CI2CMaster		m_I2CMaster;
	CSSD1306Display		m_Display;
	CTerminalDevice		m_Terminal;
};

#endif
