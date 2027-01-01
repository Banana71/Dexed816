//
// kernel.cpp
//
// Dexed816 - minimal Circle boot test (Raspberry Pi 3, AArch64)
// Copyright (C) 2027 Peter Berghoff
//
// Based on the Circle sample programs
// (Circle - A C++ bare metal environment for Raspberry Pi,
//  Copyright (C) 2014-2020  R. Stange <rsta2@o2online.de>).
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
#include "kernel.h"
#include <circle/timer.h>
#include <circle/util.h>
#include "version.h"

//
// Fixed hardware configuration of the Dexed816 diagnostic display:
// SSD1306, 128x32 pixels, I2C address 0x3C, SDA = GPIO2 (pin 3),
// SCL = GPIO3 (pin 5), rotation 0, not mirrored.
//
// Circle I2C device 1 with configuration 0 is SDA GPIO2 / SCL GPIO3
// on Raspberry Pi 2, 3 and 4 (see include/circle/i2cmaster.h).
//
#define I2C_MASTER_DEVICE	1
#define I2C_MASTER_CONFIG	0
#define SSD1306_I2C_ADDRESS	0x3C
#define SSD1306_WIDTH		128
#define SSD1306_HEIGHT		32

// Error codes, signalled by the number of Act LED blinks (see ErrorBlink())
#define ERROR_I2C_INIT		1	// CI2CMaster::Initialize() failed
#define ERROR_I2C_PROBE		2	// no acknowledge from the display at 0x3C
#define ERROR_DISPLAY_INIT	3	// CSSD1306Display::Initialize() failed
#define ERROR_TERMINAL_INIT	4	// CTerminalDevice::Initialize() failed

CKernel::CKernel (void)
:	m_Logger (LogDebug),
	m_I2CMaster (I2C_MASTER_DEVICE, FALSE, I2C_MASTER_CONFIG),
	m_Display (&m_I2CMaster, SSD1306_WIDTH, SSD1306_HEIGHT, SSD1306_I2C_ADDRESS),
	// Font8x12 has a character cell of 8x15 pixels (height 12 + extra_height 3),
	// so two text rows (30 of 32 pixels) and 16 columns fit on the display.
	// The default Font8x16 would be 19 pixels high -> only ONE text row, and
	// every "\n" would scroll the first line away.
	m_Terminal (&m_Display, 0, Font8x12)
{
	m_ActLED.Blink (5);		// show we are alive
}

CKernel::~CKernel (void)
{
}

boolean CKernel::Initialize (void)
{
	// Circle has already initialised the system (memory, machine information,
	// interrupt system) before main() is called. The remaining hardware
	// initialisation is done step by step in Run(), because the result of each
	// step has to be shown on the display, which requires I2C and the display
	// to be working.
	return TRUE;
}

TShutdownMode CKernel::Run (void)
{
	// Step 1: I2C master (SDA GPIO2, SCL GPIO3, 100 kHz, polling driver)
	if (!m_I2CMaster.Initialize ())
	{
		ErrorBlink (ERROR_I2C_INIT);
	}

	// Step 2: is the display really answering on the bus?
	u8 uchProbe;
	if (m_I2CMaster.Read (SSD1306_I2C_ADDRESS, &uchProbe, 1) != 1)
	{
		ErrorBlink (ERROR_I2C_PROBE);
	}

	// Step 3: initialise the SSD1306 controller
	if (!m_Display.Initialize ())
	{
		ErrorBlink (ERROR_DISPLAY_INIT);
	}

	// Step 4: text terminal on the display (font 8x16 -> 16 columns, 2 rows)
	if (!m_Terminal.Initialize ())
	{
		ErrorBlink (ERROR_TERMINAL_INIT);
	}

	m_Terminal.Write ("\x1B[?25l", 6);		// cursor off

	// All steps above have succeeded - only now their results are shown.
	// Note: "Circle init..." cannot be displayed, because there is no output
	// device before I2C and the display are working (the UART is reserved for
	// MIDI and HDMI is not used).
	WriteStatus ("DEXED816 BOOT", "Circle OK");
	CTimer::SimpleMsDelay (700);

	WriteStatus ("DEXED816 BOOT", "I2C OK");
	CTimer::SimpleMsDelay (700);

	WriteStatus (DEXED816_FULL_NAME, "SSD1306 READY");

	// nothing else to do yet: stay alive and blink the Act LED as heartbeat
	for (;;)
	{
		m_ActLED.On ();
		CTimer::SimpleMsDelay (100);

		m_ActLED.Off ();
		CTimer::SimpleMsDelay (900);
	}

	return ShutdownNone;
}

void CKernel::WriteStatus (const char *pLine1, const char *pLine2)
{
	m_Terminal.Write ("\x1B[H\x1B[J", 6);		// cursor home and clear screen

	m_Terminal.Write (pLine1, strlen (pLine1));
	m_Terminal.Write ("\n", 1);
	m_Terminal.Write (pLine2, strlen (pLine2));
}

void CKernel::ErrorBlink (unsigned nCode)
{
	// No output device is available at this point: signal the number of the
	// failed initialisation step with nCode Act LED blinks, followed by a
	// pause, forever.
	for (;;)
	{
		for (unsigned i = 0; i < nCode; i++)
		{
			m_ActLED.On ();
			CTimer::SimpleMsDelay (200);

			m_ActLED.Off ();
			CTimer::SimpleMsDelay (200);
		}

		CTimer::SimpleMsDelay (1500);
	}
}
