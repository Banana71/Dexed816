//
// hardwareconfig.cpp
//
// Dexed816 - hardware configuration from SD:/hardware.ini (read only)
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
#include "hardwareconfig.h"

#include <circle/util.h>

const char *const CHardwareConfig::ConfigFile = "SD:/hardware.ini";

// Default values and limits (documented in config/hardware.ini.sample)
static const u8		DefaultDisplayAddress	 = 0x3C;
static const unsigned	DisplayWidth		 = 128;	// CSSD1306Display supports 128 only
static const unsigned	DefaultDisplayHeight	 = 32;
static const unsigned	DisplayClockSlow	 = 100000;
static const unsigned	DisplayClockFast	 = 400000;
static const unsigned	DefaultEncoderPinClock	 = 10;
static const unsigned	DefaultEncoderPinData	 = 9;
static const unsigned	MaxGPIONumber		 = 27;	// BCM2837: GPIO0 ... GPIO27
static const unsigned	DefaultLCDColumns	 = 16;
static const unsigned	DefaultLCDRows		 = 2;
static const unsigned	MinTimeoutMillis	 = 20;

CHardwareConfig::CHardwareConfig (FATFS *pFileSystem)
:	m_Properties (ConfigFile, pFileSystem),
	m_bLCDEnabled (FALSE),
	m_uchLCDI2CAddress (0),
	m_nLCDPinEnable (4),
	m_nLCDPinRegisterSelect (27),
	m_nLCDPinReadWrite (0),
	m_nLCDPinData4 (22),
	m_nLCDPinData5 (23),
	m_nLCDPinData6 (24),
	m_nLCDPinData7 (25),
	m_uchDisplayI2CAddress (DefaultDisplayAddress),
	m_nDisplayWidth (DisplayWidth),
	m_nDisplayHeight (DefaultDisplayHeight),
	m_nDisplayRotation (0),
	m_nDisplayClock (DisplayClockFast),
	m_bDisplayMirror (FALSE),
	m_nLCDColumns (DefaultLCDColumns),
	m_nLCDRows (DefaultLCDRows),
	m_bEncoderEnabled (FALSE),
	m_nEncoderPinClock (DefaultEncoderPinClock),
	m_nEncoderPinData (DefaultEncoderPinData),
	m_nEncoderDetents (4),			// full resolution
	m_nButtonPinPrev (0),
	m_nButtonPinNext (0),
	m_nButtonPinBack (11),
	m_nButtonPinSelect (11),
	m_nButtonPinHome (11),
	m_nButtonPinShortcut (11),
	m_nDoubleClickTimeout (220),
	m_nLongPressTimeout (280),
	m_bNetworkEnabled (FALSE),
	m_bDHCP (TRUE),
	m_bDebugEnabled (FALSE),
	m_NetworkType ("wlan"),
	m_Hostname ("dexed816"),
	m_bHasIP (FALSE),
	m_bHasNetMask (FALSE),
	m_bHasGateway (FALSE),
	m_bHasDNS (FALSE)
{
	memset (m_IPAddress, 0, sizeof m_IPAddress);
	memset (m_NetMask, 0, sizeof m_NetMask);
	memset (m_DefaultGateway, 0, sizeof m_DefaultGateway);
	memset (m_DNSServer, 0, sizeof m_DNSServer);
}

void CHardwareConfig::NoteAdjustment (const char *pText)
{
	if (m_Adjustments.GetLength () > 0)
	{
		m_Adjustments.Append ("; ");
	}

	m_Adjustments.Append (pText);
}

boolean CHardwareConfig::Load (void)
{
	if (!m_Properties.Load ())
	{
		return FALSE;		// keep the defaults
	}

	// --- HD44780 character LCD (parallel or I2C backpack) ---
	// If LCDEnabled=1, the HD44780 is the display of the device and the
	// SSD1306 is not used (same behaviour as DreamDexed).
	m_bLCDEnabled = m_Properties.GetNumber ("LCDEnabled", 0) != 0;

	unsigned nLCDAddress = m_Properties.GetNumber ("LCDI2CAddress", 0);
	if (nLCDAddress > 0x7F)
	{
		NoteAdjustment ("LCDI2CAddress -> 0 (parallel)");

		nLCDAddress = 0;
	}
	m_uchLCDI2CAddress = (u8) nLCDAddress;	// 0 = parallel connection

	m_nLCDPinEnable = m_Properties.GetNumber ("LCDPinEnable", 4);
	m_nLCDPinRegisterSelect = m_Properties.GetNumber ("LCDPinRegisterSelect", 27);
	m_nLCDPinReadWrite = m_Properties.GetNumber ("LCDPinReadWrite", 0);
	m_nLCDPinData4 = m_Properties.GetNumber ("LCDPinData4", 22);
	m_nLCDPinData5 = m_Properties.GetNumber ("LCDPinData5", 23);
	m_nLCDPinData6 = m_Properties.GetNumber ("LCDPinData6", 24);
	m_nLCDPinData7 = m_Properties.GetNumber ("LCDPinData7", 25);

	if (m_bLCDEnabled && m_uchLCDI2CAddress == 0)
	{
		// the parallel connection needs six usable GPIO pins (ReadWrite is
		// optional: 0 = not connected)
		const unsigned Pins[] =
		{
			m_nLCDPinEnable, m_nLCDPinRegisterSelect,
			m_nLCDPinData4, m_nLCDPinData5, m_nLCDPinData6, m_nLCDPinData7
		};

		boolean bPinsOK = TRUE;

		for (unsigned i = 0; i < sizeof Pins / sizeof Pins[0]; i++)
		{
			if (Pins[i] == 0 || Pins[i] > MaxGPIONumber)
			{
				bPinsOK = FALSE;
			}

			for (unsigned j = i + 1; j < sizeof Pins / sizeof Pins[0]; j++)
			{
				if (Pins[i] == Pins[j])
				{
					bPinsOK = FALSE;
				}
			}

			if (m_nLCDPinReadWrite != 0 && Pins[i] == m_nLCDPinReadWrite)
			{
				bPinsOK = FALSE;
			}
		}

		if (m_nLCDPinReadWrite > MaxGPIONumber)
		{
			bPinsOK = FALSE;
		}

		if (!bPinsOK)
		{
			NoteAdjustment ("LCD pins invalid -> LCD disabled");

			m_bLCDEnabled = FALSE;
		}
	}

	// --- SSD1306 display ---
	// An I2C address of 0 disables the SSD1306 (e.g. if an HD44780 is used).
	unsigned nAddress = m_Properties.GetNumber ("SSD1306LCDI2CAddress",
						    DefaultDisplayAddress);
	if (nAddress != 0 && nAddress != 0x3C && nAddress != 0x3D)
	{
		NoteAdjustment ("SSD1306LCDI2CAddress -> 0x3c");

		nAddress = DefaultDisplayAddress;
	}
	m_uchDisplayI2CAddress = (u8) nAddress;

	// CSSD1306Display::Initialize() accepts 128x32 and 128x64 only
	unsigned nWidth = m_Properties.GetNumber ("SSD1306LCDWidth", DisplayWidth);
	if (nWidth != DisplayWidth)
	{
		NoteAdjustment ("SSD1306LCDWidth -> 128");

		nWidth = DisplayWidth;
	}
	m_nDisplayWidth = nWidth;

	unsigned nHeight = m_Properties.GetNumber ("SSD1306LCDHeight",
						   DefaultDisplayHeight);
	if (nHeight != 32 && nHeight != 64)
	{
		NoteAdjustment ("SSD1306LCDHeight -> 32");

		nHeight = DefaultDisplayHeight;
	}
	m_nDisplayHeight = nHeight;

	// CSSD1306Display::SetRotation() supports 0 and 180 degrees only
	unsigned nRotation = m_Properties.GetNumber ("SSD1306LCDRotate", 0);
	if (nRotation != 0 && nRotation != 180)
	{
		NoteAdjustment ("SSD1306LCDRotate -> 0");

		nRotation = 0;
	}
	m_nDisplayRotation = nRotation;

	// I2C clock: 400 kHz (fast mode) needs 4 times less time per screen update,
	// 100 kHz is the safe fallback. Any other value uses 100 kHz.
	unsigned nClock = m_Properties.GetNumber ("SSD1306LCDClock", DisplayClockFast);
	if (nClock != DisplayClockSlow && nClock != DisplayClockFast)
	{
		NoteAdjustment ("SSD1306LCDClock -> 100000");

		nClock = DisplayClockSlow;
	}
	m_nDisplayClock = nClock;

	// Mirroring is not implemented in the display driver. The value is read
	// to be able to report it, but it does not change the display behaviour.
	m_bDisplayMirror = m_Properties.GetNumber ("SSD1306LCDMirror", 0) != 0;
	if (m_bDisplayMirror)
	{
		NoteAdjustment ("SSD1306LCDMirror ignored (not supported by driver)");
	}

	// Logical display geometry (clamped to the real display in kernel.cpp)
	m_nLCDColumns = m_Properties.GetNumber ("LCDColumns", DefaultLCDColumns);
	if (m_nLCDColumns == 0)
	{
		NoteAdjustment ("LCDColumns -> 16");

		m_nLCDColumns = DefaultLCDColumns;
	}

	m_nLCDRows = m_Properties.GetNumber ("LCDRows", DefaultLCDRows);
	if (m_nLCDRows == 0)
	{
		NoteAdjustment ("LCDRows -> 2");

		m_nLCDRows = DefaultLCDRows;
	}

	// the HD44780 driver supports up to 40 columns and 4 rows
	if (m_bLCDEnabled)
	{
		if (m_nLCDColumns > 40)
		{
			NoteAdjustment ("LCDColumns -> 40");

			m_nLCDColumns = 40;
		}

		if (m_nLCDRows > 4)
		{
			NoteAdjustment ("LCDRows -> 4");

			m_nLCDRows = 4;
		}
	}

	// --- rotary encoder ---
	m_bEncoderEnabled = m_Properties.GetNumber ("EncoderEnabled", 0) != 0;

	m_nEncoderPinClock = m_Properties.GetNumber ("EncoderPinClock",
						     DefaultEncoderPinClock);
	if (m_nEncoderPinClock > MaxGPIONumber)
	{
		NoteAdjustment ("EncoderPinClock -> 10");

		m_nEncoderPinClock = DefaultEncoderPinClock;
	}

	m_nEncoderPinData = m_Properties.GetNumber ("EncoderPinData",
						    DefaultEncoderPinData);
	if (m_nEncoderPinData > MaxGPIONumber)
	{
		NoteAdjustment ("EncoderPinData -> 9");

		m_nEncoderPinData = DefaultEncoderPinData;
	}

	if (m_nEncoderPinClock == m_nEncoderPinData)
	{
		NoteAdjustment ("EncoderPinClock/EncoderPinData identical -> 10/9");

		m_nEncoderPinClock = DefaultEncoderPinClock;
		m_nEncoderPinData = DefaultEncoderPinData;
	}

	// Encoder resolution: full (4 transitions per event), half (2),
	// quarter (1). Any other value uses the default (full).
	CString Resolution (m_Properties.GetString ("EncoderResolution", "full"));
	if (Resolution.Compare ("full") == 0)
	{
		m_nEncoderDetents = 4;
	}
	else if (Resolution.Compare ("half") == 0)
	{
		m_nEncoderDetents = 2;
	}
	else if (Resolution.Compare ("quarter") == 0)
	{
		m_nEncoderDetents = 1;
	}
	else
	{
		NoteAdjustment ("EncoderResolution -> full");

		m_nEncoderDetents = 4;
	}

	// --- buttons ---
	// A pin of 0 means: this button is not used.
	m_nButtonPinPrev = m_Properties.GetNumber ("ButtonPinPrev", 0);
	m_nButtonPinNext = m_Properties.GetNumber ("ButtonPinNext", 0);
	m_nButtonPinBack = m_Properties.GetNumber ("ButtonPinBack", 11);
	m_nButtonPinSelect = m_Properties.GetNumber ("ButtonPinSelect", 11);
	m_nButtonPinHome = m_Properties.GetNumber ("ButtonPinHome", 11);
	m_nButtonPinShortcut = m_Properties.GetNumber ("ButtonPinShortcut", 11);

	// The action names describe the meaning of a gesture for the
	// application layer. The generic input layer emits all gestures anyway.
	m_ButtonActionPrev = m_Properties.GetString ("ButtonActionPrev", "");
	m_ButtonActionNext = m_Properties.GetString ("ButtonActionNext", "");
	m_ButtonActionBack = m_Properties.GetString ("ButtonActionBack", "longpress");
	m_ButtonActionSelect = m_Properties.GetString ("ButtonActionSelect", "click");
	m_ButtonActionHome = m_Properties.GetString ("ButtonActionHome", "doubleclick");

	// --- gesture timeouts ---
	unsigned nDoubleClick = m_Properties.GetNumber ("DoubleClickTimeout", 220);
	if (nDoubleClick < MinTimeoutMillis)
	{
		NoteAdjustment ("DoubleClickTimeout -> 20");

		nDoubleClick = MinTimeoutMillis;
	}
	m_nDoubleClickTimeout = nDoubleClick;

	unsigned nLongPress = m_Properties.GetNumber ("LongPressTimeout", 280);
	if (nLongPress < MinTimeoutMillis)
	{
		NoteAdjustment ("LongPressTimeout -> 20");

		nLongPress = MinTimeoutMillis;
	}
	if (nLongPress < m_nDoubleClickTimeout)
	{
		// a long press cannot be shorter than a double click
		NoteAdjustment ("LongPressTimeout < DoubleClickTimeout");

		nLongPress = m_nDoubleClickTimeout;
	}
	m_nLongPressTimeout = nLongPress;

	// --- network basics ---
	m_bNetworkEnabled = m_Properties.GetNumber ("NetworkEnabled", 0) != 0;
	m_bDHCP		  = m_Properties.GetNumber ("NetworkDHCP", 1) != 0;
	m_bDebugEnabled	  = m_Properties.GetNumber ("NetworkDebug", 0) != 0;

	m_NetworkType	  = m_Properties.GetString ("NetworkType", "wlan");
	m_Hostname	  = m_Properties.GetString ("NetworkHostname", "dexed816");

	m_bHasIP       = ReadIPAddress ("NetworkIPAddress", m_IPAddress);
	m_bHasNetMask  = ReadIPAddress ("NetworkSubnetMask", m_NetMask);
	m_bHasGateway  = ReadIPAddress ("NetworkDefaultGateway", m_DefaultGateway);
	m_bHasDNS      = ReadIPAddress ("NetworkDNSServer", m_DNSServer);

	return TRUE;
}

boolean CHardwareConfig::ReadIPAddress (const char *pName, u8 *pAddress)
{
	const u8 *pIP = m_Properties.GetIPAddress (pName);
	if (pIP == 0)
	{
		return FALSE;
	}

	memcpy (pAddress, pIP, 4);

	return TRUE;
}
