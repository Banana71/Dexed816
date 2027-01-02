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
#include <circle/gpiomanager.h>
#include <circle/i2cmaster.h>
#include <circle/logger.h>
#include <circle/macros.h>
#include <circle/sched/scheduler.h>
#include <circle/sound/i2ssoundbasedevice.h>
#include <circle/sound/soundbasedevice.h>
#include <circle/terminal.h>
#include <circle/timer.h>
#include <display/hd44780device.h>
#include <display/ssd1306display.h>
#include <SDCard/emmc.h>
#include <fatfs/ff.h>
#include <circle/types.h>
#include "config.h"
#include "oscillator.h"
#include "statusdisplay.h"
#include "config/hardwareconfig.h"
#include "config/ftpconfig.h"
#include "input/ky040input.h"
#include "input/inputtask.h"
#include "input/inputmonitor.h"
#include "inputtest.h"
#include "net/nettask.h"
#include "net/netlogdev.h"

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
	/// \brief Mount the SD card and read hardware.ini and ftp.ini
	/// \note If the SD card or the files are missing, the defaults are used.
	void LoadConfiguration (void);

	/// \brief Initialise the display (HD44780 or SSD1306) and the status display
	/// \note Geometry, I2C address, rotation and pins come from hardware.ini.
	void InitDisplay (void);

	/// \brief Initialise an HD44780 character LCD (parallel or I2C backpack)
	void InitCharacterDisplay (void);

	/// \brief Probe and initialise the SSD1306 display and the text terminal
	void InitSSD1306Display (void);

	/// \brief Create the rotary encoder input and the input task
	void StartInput (void);

	/// \brief Clear the display and write the two status lines
	void WriteStatus (const char *pLine1, const char *pLine2);

	/// \brief Signal a failed initialisation step on the Act LED and halt forever<br>
	/// \param nCode Number of the failed step (ERROR_* in kernel.cpp)
	void ErrorBlink (unsigned nCode) NORETURN;

	/// \brief Report a failed I2S step on the display (if available), then ErrorBlink()<br>
	/// \param pLine Second display line describing the failed step
	/// \param nCode Number of the failed step (ERROR_* in kernel.cpp)
	void FatalError (const char *pLine, unsigned nCode) NORETURN;

	/// \brief Write nFrames of audio data into the sound queue
	void WriteSoundData (unsigned nFrames);

	/// \brief Generate nFrames of the 440 Hz test tone (stereo, 16-bit signed)
	void GetSoundData (void *pBuffer, unsigned nFrames);

private:
	// do not change this order
	CActLED			m_ActLED;
	CDeviceNameService	m_DeviceNameService;
	CLogger			m_Logger;		// no target until the display is up
	CTimer			m_Timer;		// required by CI2SSoundBaseDevice (CTimer::Get())
	CI2CMaster		m_I2CMaster;
	CGPIOManager		m_GPIOManager;		// for the encoder interrupts
	CSSD1306Display	       *m_pDisplay;		// SSD1306 display (InitSSD1306Display())
	CTerminalDevice	       *m_pTerminal;		// terminal on the SSD1306
	CHD44780Device	       *m_pLCD;			// HD44780 character LCD
	CStatusDisplay	       *m_pStatus;		// status output on the display
	CSoundBaseDevice       *m_pSound;		// created with new in Run()
	COscillator		m_Tone;			// 440 Hz sine (from Circle sample 34-sounddevices)
	unsigned		m_nToneFrame;		// frame position in the tone/pause cycle
	unsigned		m_nDisplayClock;	// I2C clock of the display in Hz
	CEMMCDevice		m_EMMC;			// SD card (SDHOST on Raspberry Pi 3)
	FATFS			m_FileSystem;
	CScheduler		m_Scheduler;		// required for the network and input tasks
	CHardwareConfig	       *m_pHardwareConfig;	// hardware.ini (display, encoder, network basics)
	CFtpConfig	       *m_pFTPConfig;		// ftp.ini (FTP server and credentials)
	CNetLogDevice	       *m_pLogDevice;		// logger target (SD:/system.log)
	CNetworkTask	       *m_pNetTask;		// brings up WLAN/DHCP/FTP after the audio start		// brings up WLAN/DHCP/FTP after the audio start
	CKY040Input	       *m_pEncoder;		// generic rotary encoder input
	CInputTestDisplay      *m_pInputTest;		// input test screen (this phase)
	CInputMonitor	       *m_pInputMonitor;	// logs the events, forwards to the screen
	CInputTask	       *m_pInputTask;		// samples the input every 2 ms
};

#endif
