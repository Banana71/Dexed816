//
// hardwareconfig.h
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
#ifndef _config_hardwareconfig_h
#define _config_hardwareconfig_h

#include <circle/string.h>
#include <circle/types.h>
#include <fatfs/ff.h>
#include <Properties/propertiesfatfsfile.h>

/// \class CHardwareConfig
/// \brief Hardware configuration of the device, read from SD:/hardware.ini
///
/// The file describes the physical device (display, rotary encoder, buttons)
/// and the basic network settings. It is application independent and it is
/// only read, never written back or created by the application.
/// Invalid values are replaced by the documented default value and reported
/// by GetAdjustments().
class CHardwareConfig
{
public:
	static const char *const ConfigFile;	///< "SD:/hardware.ini"

public:
	/// \param pFileSystem Mounted FatFs file system (volume "SD")
	explicit CHardwareConfig (FATFS *pFileSystem);

	/// \brief Read the configuration file
	/// \return Configuration file was found and loaded?
	/// \note If the file is missing, all settings keep their defaults.
	boolean Load (void);

	/// \return Short text, which values had to be corrected ("" if none)
	const char *GetAdjustments (void) const	{ return (const char *) m_Adjustments; }

	// --- HD44780 character LCD (parallel or I2C backpack) ---
	/// \return 1 = the HD44780 is used instead of the SSD1306
	boolean IsLCDEnabled (void) const	 { return m_bLCDEnabled; }
	/// \return 0 = parallel connection (GPIO pins), else I2C address
	u8 GetLCDI2CAddress (void) const	 { return m_uchLCDI2CAddress; }
	unsigned GetLCDPinEnable (void) const	 { return m_nLCDPinEnable; }
	unsigned GetLCDPinRegisterSelect (void) const { return m_nLCDPinRegisterSelect; }
	/// \return 0, if the Read/Write pin is not connected (tied to GND)
	unsigned GetLCDPinReadWrite (void) const { return m_nLCDPinReadWrite; }
	unsigned GetLCDPinData4 (void) const	 { return m_nLCDPinData4; }
	unsigned GetLCDPinData5 (void) const	 { return m_nLCDPinData5; }
	unsigned GetLCDPinData6 (void) const	 { return m_nLCDPinData6; }
	unsigned GetLCDPinData7 (void) const	 { return m_nLCDPinData7; }

	// --- SSD1306 display ---
	u8 GetDisplayI2CAddress (void) const	 { return m_uchDisplayI2CAddress; }
	unsigned GetDisplayWidth (void) const	 { return m_nDisplayWidth; }
	unsigned GetDisplayHeight (void) const	 { return m_nDisplayHeight; }
	/// \return Rotation in degrees (0 or 180)
	unsigned GetDisplayRotation (void) const { return m_nDisplayRotation; }
	/// \return I2C clock for the display in Hz (100000 or 400000)
	unsigned GetDisplayClock (void) const	 { return m_nDisplayClock; }
	/// \return Mirroring was requested, but the display driver does not support it
	boolean IsDisplayMirrorRequested (void) const { return m_bDisplayMirror; }
	unsigned GetLCDColumns (void) const	 { return m_nLCDColumns; }
	unsigned GetLCDRows (void) const	 { return m_nLCDRows; }

	// --- rotary encoder and buttons ---
	boolean IsEncoderEnabled (void) const	 { return m_bEncoderEnabled; }
	unsigned GetEncoderPinClock (void) const { return m_nEncoderPinClock; }
	unsigned GetEncoderPinData (void) const	 { return m_nEncoderPinData; }
	/// \return Quadrature transitions per encoder event (4=full, 2=half, 1=quarter)
	unsigned GetEncoderDetents (void) const	 { return m_nEncoderDetents; }
	unsigned GetButtonPinPrev (void) const	 { return m_nButtonPinPrev; }
	unsigned GetButtonPinNext (void) const	 { return m_nButtonPinNext; }
	unsigned GetButtonPinBack (void) const	 { return m_nButtonPinBack; }
	unsigned GetButtonPinSelect (void) const { return m_nButtonPinSelect; }
	unsigned GetButtonPinHome (void) const	 { return m_nButtonPinHome; }
	/// \return GPIO of the button, which modifies a rotation into a shortcut
	unsigned GetButtonPinShortcut (void) const { return m_nButtonPinShortcut; }
	/// \return Action names for the application layer ("click", "longpress", ...)
	const char *GetButtonActionPrev (void) const	{ return (const char *) m_ButtonActionPrev; }
	const char *GetButtonActionNext (void) const	{ return (const char *) m_ButtonActionNext; }
	const char *GetButtonActionBack (void) const	{ return (const char *) m_ButtonActionBack; }
	const char *GetButtonActionSelect (void) const	{ return (const char *) m_ButtonActionSelect; }
	const char *GetButtonActionHome (void) const	{ return (const char *) m_ButtonActionHome; }
	/// \return Time in milliseconds
	unsigned GetDoubleClickTimeout (void) const { return m_nDoubleClickTimeout; }
	/// \return Time in milliseconds
	unsigned GetLongPressTimeout (void) const { return m_nLongPressTimeout; }

	// --- network basics ---
	boolean IsNetworkEnabled (void) const	{ return m_bNetworkEnabled; }
	const char *GetNetworkType (void) const	{ return (const char *) m_NetworkType; }
	boolean IsDHCP (void) const		{ return m_bDHCP; }
	const char *GetHostname (void) const	{ return (const char *) m_Hostname; }
	/// \return Pointer to 4 byte IPv4 address or 0, if not configured
	const u8 *GetIPAddress (void) const	{ return m_bHasIP ? m_IPAddress : 0; }
	const u8 *GetNetMask (void) const	{ return m_bHasNetMask ? m_NetMask : 0; }
	const u8 *GetDefaultGateway (void) const { return m_bHasGateway ? m_DefaultGateway : 0; }
	const u8 *GetDNSServer (void) const	{ return m_bHasDNS ? m_DNSServer : 0; }
	/// \return Verbose diagnostic log (SD:/system.log) is enabled?
	boolean IsDebugEnabled (void) const	{ return m_bDebugEnabled; }

private:
	boolean ReadIPAddress (const char *pName, u8 *pAddress);

	void NoteAdjustment (const char *pText);

private:
	CPropertiesFatFsFile m_Properties;

	CString m_Adjustments;

	boolean m_bLCDEnabled;
	u8 m_uchLCDI2CAddress;
	unsigned m_nLCDPinEnable;
	unsigned m_nLCDPinRegisterSelect;
	unsigned m_nLCDPinReadWrite;
	unsigned m_nLCDPinData4;
	unsigned m_nLCDPinData5;
	unsigned m_nLCDPinData6;
	unsigned m_nLCDPinData7;

	u8 m_uchDisplayI2CAddress;
	unsigned m_nDisplayWidth;
	unsigned m_nDisplayHeight;
	unsigned m_nDisplayRotation;
	unsigned m_nDisplayClock;
	boolean m_bDisplayMirror;
	unsigned m_nLCDColumns;
	unsigned m_nLCDRows;

	boolean m_bEncoderEnabled;
	unsigned m_nEncoderPinClock;
	unsigned m_nEncoderPinData;
	unsigned m_nEncoderDetents;
	unsigned m_nButtonPinPrev;
	unsigned m_nButtonPinNext;
	unsigned m_nButtonPinBack;
	unsigned m_nButtonPinSelect;
	unsigned m_nButtonPinHome;
	unsigned m_nButtonPinShortcut;
	CString m_ButtonActionPrev;
	CString m_ButtonActionNext;
	CString m_ButtonActionBack;
	CString m_ButtonActionSelect;
	CString m_ButtonActionHome;
	unsigned m_nDoubleClickTimeout;
	unsigned m_nLongPressTimeout;

	boolean m_bNetworkEnabled;
	boolean m_bDHCP;
	boolean m_bDebugEnabled;
	CString m_NetworkType;
	CString m_Hostname;

	u8 m_IPAddress[4];
	u8 m_NetMask[4];
	u8 m_DefaultGateway[4];
	u8 m_DNSServer[4];

	boolean m_bHasIP;
	boolean m_bHasNetMask;
	boolean m_bHasGateway;
	boolean m_bHasDNS;
};

#endif
