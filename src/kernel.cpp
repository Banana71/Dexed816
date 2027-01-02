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
#include <circle/interrupt.h>
#include <circle/timer.h>
#include <circle/util.h>
#include "net/netlog.h"
#include "version.h"

//
// Default hardware configuration of the diagnostic display, used if
// SD:/hardware.ini is missing or contains invalid values:
// SSD1306, 128x32 pixels, I2C address 0x3C, SDA = GPIO2 (pin 3),
// SCL = GPIO3 (pin 5), rotation 0.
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
#define ERROR_I2C_PROBE		2	// no acknowledge from the display
#define ERROR_DISPLAY_INIT	3	// CSSD1306Display::Initialize() failed
#define ERROR_TERMINAL_INIT	4	// CTerminalDevice::Initialize() failed
#define ERROR_SOUND_ALLOC	5	// I2S sound device or queue allocation failed
#define ERROR_SOUND_START	6	// CI2SSoundBaseDevice::Start() failed
#define ERROR_SOUND_STOPPED	7	// I2S/DMA stopped unexpectedly
#define ERROR_GPIO_INIT		8	// CGPIOManager::Initialize() failed
#define ERROR_ENCODER_INIT	9	// rotary encoder could not be initialised
#define ERROR_LCD_INIT		10	// CHD44780Device::Initialize() failed

CKernel::CKernel (void)
:	m_Logger (LogWarning),
	m_Timer (CInterruptSystem::Get ()),
	m_I2CMaster (I2C_MASTER_DEVICE, FALSE, I2C_MASTER_CONFIG),
	m_GPIOManager (CInterruptSystem::Get ()),
	m_pDisplay (0),
	m_pTerminal (0),
	m_pLCD (0),
	m_pStatus (0),
	m_pSound (0),
	m_nToneFrame (0),
	m_nDisplayClock (0),
	m_EMMC (CInterruptSystem::Get (), &m_Timer, &m_ActLED),
	m_pHardwareConfig (0),
	m_pFTPConfig (0),
	m_pNetTask (0),
	m_pEncoder (0),
	m_pInputTest (0),
	m_pInputMonitor (0),
	m_pInputTask (0)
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
	//
	// The timer must exist before the I2S sound device is created:
	// CI2SSoundBaseDevice calls CTimer::Get()->usDelay() in its constructor
	// and CTimer::Get() asserts, if no CTimer object has been created.
	return m_Timer.Initialize ();
}

TShutdownMode CKernel::Run (void)
{
	// Step 1: I2C master (SDA GPIO2, SCL GPIO3, 100 kHz, polling driver)
	if (!m_I2CMaster.Initialize ())
	{
		ErrorBlink (ERROR_I2C_INIT);
	}

	// Step 2: SD card, hardware.ini and ftp.ini. The configuration is read
	// before the display is created, because the display geometry, the I2C
	// address and the rotation come from hardware.ini.
	// If the SD card or the files are missing, the defaults are used.
	LoadConfiguration ();

	// Step 3: display (SSD1306) and text terminal
	InitDisplay ();

	// All steps above have succeeded - only now their results are shown.
	// Note: "Circle init..." cannot be displayed, because there is no output
	// device before I2C and the display are working (the UART is reserved for
	// MIDI and HDMI is not used).
	WriteStatus ("DEXED816 BOOT", "Circle OK");
	CTimer::SimpleMsDelay (700);

	WriteStatus ("DEXED816 BOOT", "I2C OK");
	CTimer::SimpleMsDelay (700);

	WriteStatus (DEXED816_FULL_NAME, "SSD1306 READY");
	CTimer::SimpleMsDelay (700);

	// --- Step 4: I2S sound device (PCM5102, master, output only) ---
	WriteStatus (DEXED816_FULL_NAME, "I2S START...");

	// Circle's sysinit() has already created and initialised the interrupt
	// system, which is required for the DMA operation of the sound device.
	// No I2C master is passed here (pI2CMaster = 0): a PCM5102 needs no
	// configuration and the I2C bus stays reserved for the SSD1306.
	m_pSound = new CI2SSoundBaseDevice (CInterruptSystem::Get (),
					    SAMPLE_RATE, CHUNK_SIZE,
					    FALSE,		// I2S master mode
					    0, 0,		// no I2C DAC controller
					    CI2SSoundBaseDevice::DeviceModeTXOnly);
	if (m_pSound == 0)
	{
		FatalError ("I2S ALLOC FAIL", ERROR_SOUND_ALLOC);
	}

	if (!m_pSound->AllocateQueue (QUEUE_SIZE_MSECS))
	{
		FatalError ("I2S QUEUE FAIL", ERROR_SOUND_ALLOC);
	}

	m_pSound->SetWriteFormat (SoundFormatSigned16, WRITE_CHANNELS);

	// 440 Hz sine (no modulation), 1 s tone / 1 s pause
	m_Tone.SetWaveform (WaveformSine);
	m_Tone.SetFrequency (TONE_FREQUENCY);
	m_nToneFrame = 0;

	// initially fill the whole queue with data
	unsigned nQueueSizeFrames = m_pSound->GetQueueSizeFrames ();
	WriteSoundData (nQueueSizeFrames);

	if (!m_pSound->Start ())
	{
		FatalError ("I2S START FAIL", ERROR_SOUND_START);
	}

	WriteStatus (DEXED816_FULL_NAME, "I2S ACTIVE");
	CTimer::SimpleMsDelay (500);
	WriteStatus (DEXED816_FULL_NAME, "440Hz TEST");

	CNetLog::Write ("BOOT: I2S started (%u Hz, queue %u ms, chunk %u)",
			SAMPLE_RATE, QUEUE_SIZE_MSECS, CHUNK_SIZE);

	// --- Step 5: rotary encoder and generic input layer (if configured) ---
	// The audio is running already. The input task only samples the GPIO
	// pins and never blocks the audio path.
	boolean bInputTest = FALSE;
	if (   m_pHardwareConfig != 0
	    && m_pHardwareConfig->IsEncoderEnabled ())
	{
		StartInput ();

		bInputTest = TRUE;
	}

	// --- Step 6: network (WLAN, DHCP, FTP server) in a separate task ---
	// The audio is running now. The network task loads the WLAN firmware (which
	// blocks for a while), therefore the sound queue has been sized generously
	// (see QUEUE_SIZE_MSECS in config.h).
	// If the input test screen uses the display, the network state is only
	// written to SD:/system.log (see CNetworkTask).
	if (   m_pHardwareConfig != 0
	    && m_pHardwareConfig->IsNetworkEnabled ())
	{
		CStatusDisplay *pStatusDisplay = m_pStatus;
		if (bInputTest)
		{
			pStatusDisplay = 0;	// the input test screen uses the display
		}

		m_pNetTask = new CNetworkTask (m_pHardwareConfig, m_pFTPConfig,
					       pStatusDisplay);

		CNetLog::Write ("BOOT: network task started (%s)",
				m_pHardwareConfig->GetNetworkType ());
	}

	CNetLog::Write ("BOOT: ready, audio running");

	// --- main loop: keep the sound queue filled, blink the Act LED ---
	unsigned nTick = 0;
	for (;;)
	{
		// MsSleep() gives the CPU to the network, FTP and input tasks, while
		// CTimer::SimpleMsDelay() would busy-wait and starve them.
		CScheduler::Get ()->MsSleep (REFILL_MSECS);

		if (!m_pSound->IsActive ())
		{
			FatalError ("I2S STOPPED", ERROR_SOUND_STOPPED);
		}

		// Diagnostic: the queue is refilled every REFILL_MSECS. If it ever ran
		// low (less than 75 %), something has blocked this loop for a long time
		// (audio underrun -> audible click).
		unsigned nFramesAvail = m_pSound->GetQueueFramesAvail ();
		if (nFramesAvail < (nQueueSizeFrames * 3) / 4)
		{
			static unsigned nLastStallLog = 0;

			if (CTimer::GetClockTicks () - nLastStallLog >= 1000000)
			{
				nLastStallLog = CTimer::GetClockTicks ();

				CNetLog::Write ("AUDIO STALL: %u of %u frames in queue",
						nFramesAvail, nQueueSizeFrames);
			}
		}

		// fill the whole free space of the queue with new data
		// (nFramesAvail is from just before, so the queue is full afterwards)
		WriteSoundData (nQueueSizeFrames - nFramesAvail);

		// heartbeat: 100 ms on, 900 ms off (5 of 50 ticks of 20 ms)
		if (nTick % 50 == 0)
		{
			m_ActLED.On ();
		}
		else if (nTick % 50 == 5)
		{
			m_ActLED.Off ();
		}

		nTick++;
	}

	return ShutdownNone;
}

void CKernel::LoadConfiguration (void)
{
	// --- SD card (SDHOST on Raspberry Pi 3) ---
	if (!m_EMMC.Initialize ())
	{
		return;			// no SD card: the defaults are used
	}

	if (f_mount (&m_FileSystem, "SD:", 1) != FR_OK)
	{
		return;
	}

	// --- SD:/hardware.ini (display, encoder, buttons, network basics) ---
	m_pHardwareConfig = new CHardwareConfig (&m_FileSystem);
	boolean bHardwareINI = FALSE;
	if (m_pHardwareConfig != 0)
	{
		bHardwareINI = m_pHardwareConfig->Load ();
	}

	// --- SD:/ftp.ini (FTP server, credentials) ---
	m_pFTPConfig = new CFtpConfig (&m_FileSystem);
	boolean bFTPINI = FALSE;
	if (m_pFTPConfig != 0)
	{
		bFTPINI = m_pFTPConfig->Load ();
	}

	// --- diagnostic log (SD:/system.log) ---
	CNetLog::Initialize (&m_FileSystem,
			     m_pHardwareConfig != 0
			     && m_pHardwareConfig->IsDebugEnabled ());

	// the boot process is documented in the log file
	// (the log of the previous session is deleted at a cold start)
	CNetLog::Reset ();
	CNetLog::Write ("BOOT: Dexed816 %s", DEXED816_VERSION);
	CNetLog::Write ("BOOT: I2C master and SD card mounted (SD:/)");

	if (bHardwareINI)
	{
		CNetLog::Write ("CFG: hardware.ini loaded");
	}
	else
	{
		CNetLog::Write ("CFG: hardware.ini missing, using the defaults");
	}

	if (bFTPINI)
	{
		CNetLog::Write ("CFG: ftp.ini loaded");
	}
	else
	{
		CNetLog::Write ("CFG: ftp.ini missing, FTP disabled");
	}

	if (m_pHardwareConfig != 0)
	{
		const char *pAdjustments = m_pHardwareConfig->GetAdjustments ();
		if (pAdjustments != 0 && pAdjustments[0] != '\0')
		{
			CNetLog::Write ("CFG: corrected values: %s", pAdjustments);
		}
	}

	// The on-board WLAN of the Raspberry Pi 3 uses SDIO on GPIO 22 ... 27.
	// The HD44780 default pinout (and the DT-DX wiring) uses the same pins,
	// so both can not be used at the same time.
	if (   m_pHardwareConfig != 0
	    && m_pHardwareConfig->IsLCDEnabled ()
	    && m_pHardwareConfig->GetLCDI2CAddress () == 0
	    && m_pHardwareConfig->IsNetworkEnabled ())
	{
		const unsigned Pins[] =
		{
			m_pHardwareConfig->GetLCDPinEnable (),
			m_pHardwareConfig->GetLCDPinRegisterSelect (),
			m_pHardwareConfig->GetLCDPinReadWrite (),
			m_pHardwareConfig->GetLCDPinData4 (),
			m_pHardwareConfig->GetLCDPinData5 (),
			m_pHardwareConfig->GetLCDPinData6 (),
			m_pHardwareConfig->GetLCDPinData7 ()
		};

		for (unsigned i = 0; i < sizeof Pins / sizeof Pins[0]; i++)
		{
			if (Pins[i] >= 22 && Pins[i] <= 27)
			{
				CNetLog::Write ("CFG: WARNING LCD pin GPIO%u collides with the"
						" WLAN SDIO pins (GPIO22-27) - WLAN will not work",
						Pins[i]);

				break;
			}
		}
	}
}

void CKernel::InitDisplay (void)
{
	// LCDEnabled=1 selects an HD44780 character LCD (parallel or I2C backpack),
	// otherwise the SSD1306 is used (as in DreamDexed).
	if (m_pHardwareConfig != 0 && m_pHardwareConfig->IsLCDEnabled ())
	{
		InitCharacterDisplay ();

		return;
	}

	InitSSD1306Display ();
}

void CKernel::InitCharacterDisplay (void)
{
	unsigned nColumns = m_pHardwareConfig->GetLCDColumns ();
	unsigned nRows = m_pHardwareConfig->GetLCDRows ();
	u8 uchAddress = m_pHardwareConfig->GetLCDI2CAddress ();

	if (uchAddress == 0)
	{
		// parallel connection (4 data pins, Enable, RegisterSelect, optional R/W)
		m_pLCD = new CHD44780Device (nColumns, nRows,
					     m_pHardwareConfig->GetLCDPinData4 (),
					     m_pHardwareConfig->GetLCDPinData5 (),
					     m_pHardwareConfig->GetLCDPinData6 (),
					     m_pHardwareConfig->GetLCDPinData7 (),
					     m_pHardwareConfig->GetLCDPinEnable (),
					     m_pHardwareConfig->GetLCDPinRegisterSelect (),
					     m_pHardwareConfig->GetLCDPinReadWrite ());
	}
	else
	{
		// I2C backpack (e.g. PCF8574), 100 kHz is safe for these modules
		m_I2CMaster.SetClock (100000);

		m_pLCD = new CHD44780Device (&m_I2CMaster, uchAddress, nColumns, nRows);
	}

	if (m_pLCD == 0 || !m_pLCD->Initialize ())
	{
		ErrorBlink (ERROR_LCD_INIT);
	}

	m_pLCD->Write ("\x1B[?25l", 6);			// cursor off
	m_pLCD->Write ("\x1B" "d+", 3);			// auto page mode (see below)

	// Make Circle panic/error messages visible on the display
	m_Logger.SetNewTarget (m_pLCD);

	m_pStatus = new CStatusDisplay (m_pLCD, nColumns, nRows);
	if (m_pStatus == 0)
	{
		ErrorBlink (ERROR_TERMINAL_INIT);
	}

	if (uchAddress == 0)
	{
		CNetLog::Write ("BOOT: HD44780 %ux%u parallel (EN=%u RS=%u RW=%u D4..D7=%u,%u,%u,%u)",
				nColumns, nRows,
				m_pHardwareConfig->GetLCDPinEnable (),
				m_pHardwareConfig->GetLCDPinRegisterSelect (),
				m_pHardwareConfig->GetLCDPinReadWrite (),
				m_pHardwareConfig->GetLCDPinData4 (),
				m_pHardwareConfig->GetLCDPinData5 (),
				m_pHardwareConfig->GetLCDPinData6 (),
				m_pHardwareConfig->GetLCDPinData7 ());
	}
	else
	{
		CNetLog::Write ("BOOT: HD44780 %ux%u I2C address 0x%x, 100000 Hz",
				nColumns, nRows, (unsigned) uchAddress);
	}
}

void CKernel::InitSSD1306Display (void)
{
	u8 uchAddress = SSD1306_I2C_ADDRESS;
	unsigned nWidth = SSD1306_WIDTH;
	unsigned nHeight = SSD1306_HEIGHT;
	unsigned nRotation = 0;

	if (m_pHardwareConfig != 0)
	{
		uchAddress = m_pHardwareConfig->GetDisplayI2CAddress ();
		nWidth = m_pHardwareConfig->GetDisplayWidth ();
		nHeight = m_pHardwareConfig->GetDisplayHeight ();
		nRotation = m_pHardwareConfig->GetDisplayRotation ();
	}

	// An I2C address of 0 disables the SSD1306 (no display at all, if
	// LCDEnabled is not set either).
	if (uchAddress == 0)
	{
		CNetLog::Write ("CFG: no display configured (SSD1306 address 0)");

		return;
	}

	// I2C clock for the display: 400 kHz (fast mode) makes a screen update
	// about 4 times faster than 100 kHz. If the display does not answer at
	// 400 kHz, the safe 100 kHz clock is used.
	unsigned nClock = m_pHardwareConfig != 0
			? m_pHardwareConfig->GetDisplayClock () : 400000;

	boolean bDisplayFound = FALSE;
	for (unsigned nAttempt = 0; nAttempt < 2 && !bDisplayFound; nAttempt++)
	{
		m_I2CMaster.SetClock (nClock);

		// is the display really answering on the bus?
		u8 uchProbe;
		bDisplayFound = m_I2CMaster.Read (uchAddress, &uchProbe, 1) == 1;

		if (!bDisplayFound && nClock > 100000)
		{
			CNetLog::Write ("CFG: display does not answer at %u Hz, using 100000 Hz",
					nClock);

			nClock = 100000;
		}
	}

	if (!bDisplayFound)
	{
		ErrorBlink (ERROR_I2C_PROBE);
	}

	m_nDisplayClock = nClock;

	m_pDisplay = new CSSD1306Display (&m_I2CMaster, nWidth, nHeight, uchAddress);
	if (m_pDisplay == 0)
	{
		ErrorBlink (ERROR_DISPLAY_INIT);
	}

	// the rotation has to be set before Initialize()
	m_pDisplay->SetRotation (nRotation);

	if (!m_pDisplay->Initialize ())
	{
		ErrorBlink (ERROR_DISPLAY_INIT);
	}

	// Font8x12 has a character cell of 8x15 pixels (height 12 + extra_height 3),
	// so two text rows (30 of 32 pixels) and 16 columns fit on a 128x32 display.
	// The default Font8x16 would be 19 pixels high -> only ONE text row, and
	// every "\n" would scroll the first line away.
	m_pTerminal = new CTerminalDevice (m_pDisplay, 0, Font8x12);
	if (m_pTerminal == 0 || !m_pTerminal->Initialize ())
	{
		ErrorBlink (ERROR_TERMINAL_INIT);
	}

	m_pTerminal->Write ("\x1B[?25l", 6);		// cursor off

	// Auto page mode: when the cursor leaves the screen at the bottom, it
	// jumps to the top instead of scrolling. So the last column of every line
	// can be written (the terminal wraps there), without scrolling the screen
	// and moving the first line away.
	//
	// Note: the escape sequence must be written as "\x1B" "d+", because a hex
	// escape consumes all following hex digits - "\x1Bd+" would become 0x1BD
	// (truncated to 0xBD) followed by '+', and the terminal would never switch
	// to auto page mode.
	m_pTerminal->Write ("\x1B" "d+", 3);

	// Make Circle panic/error messages (e.g. failed assertions) visible on the
	// display instead of hanging silently. SetNewTarget() does not print the
	// logger banner; the log level is LogWarning (see constructor).
	m_Logger.SetNewTarget (m_pTerminal);

	// status display: the logical geometry comes from hardware.ini and is
	// clamped to the size of the real display terminal
	unsigned nColumns = m_pTerminal->GetColumns ();
	unsigned nRows = m_pTerminal->GetRows ();

	if (m_pHardwareConfig != 0)
	{
		if (m_pHardwareConfig->GetLCDColumns () < nColumns)
		{
			nColumns = m_pHardwareConfig->GetLCDColumns ();
		}

		if (m_pHardwareConfig->GetLCDRows () < nRows)
		{
			nRows = m_pHardwareConfig->GetLCDRows ();
		}
	}

	m_pStatus = new CStatusDisplay (m_pTerminal, nColumns, nRows);
	if (m_pStatus == 0)
	{
		ErrorBlink (ERROR_TERMINAL_INIT);
	}

	CNetLog::Write ("BOOT: display %ux%u @ 0x%x rot %u, %u Hz, terminal %ux%u, text %ux%u",
			nWidth, nHeight, (unsigned) uchAddress, nRotation, m_nDisplayClock,
			m_pTerminal->GetColumns (), m_pTerminal->GetRows (),
			m_pStatus->GetColumns (), m_pStatus->GetRows ());
}

void CKernel::StartInput (void)
{
	if (!m_GPIOManager.Initialize ())
	{
		FatalError ("GPIO INIT FAIL", ERROR_GPIO_INIT);
	}

	m_pEncoder = new CKY040Input (m_pHardwareConfig->GetEncoderPinClock (),
				      m_pHardwareConfig->GetEncoderPinData (),
				      m_pHardwareConfig->GetButtonPinShortcut (),
				      &m_GPIOManager,
				      m_pHardwareConfig->GetEncoderDetents (),
				      m_pHardwareConfig->GetDoubleClickTimeout (),
				      m_pHardwareConfig->GetLongPressTimeout ());
	if (m_pEncoder == 0 || !m_pEncoder->Initialize ())
	{
		FatalError ("ENCODER FAIL", ERROR_ENCODER_INIT);
	}

	CNetLog::Write ("INPUT: encoder CLK=%u DT=%u SW=%u detents=%u dbl=%u ms long=%u ms",
			m_pHardwareConfig->GetEncoderPinClock (),
			m_pHardwareConfig->GetEncoderPinData (),
			m_pHardwareConfig->GetButtonPinShortcut (),
			m_pHardwareConfig->GetEncoderDetents (),
			m_pHardwareConfig->GetDoubleClickTimeout (),
			m_pHardwareConfig->GetLongPressTimeout ());

	// The input test screen takes over the display in this phase. It is only
	// one receiver of the generic input events. With the fast I2C clock
	// (400 kHz) a screen update takes about 12 ms, so the screen is refreshed
	// much more often than with 100 kHz (~46 ms).
	unsigned nRefreshMS = m_nDisplayClock >= 400000 ? 50 : 200;

	m_pInputTest = new CInputTestDisplay (m_pStatus, nRefreshMS);
	if (m_pInputTest == 0)
	{
		FatalError ("INPUT TEST FAIL", ERROR_ENCODER_INIT);
	}

	// the monitor logs the input events to SD:/system.log and forwards them
	m_pInputMonitor = new CInputMonitor (m_pInputTest, m_pEncoder);
	if (m_pInputMonitor == 0)
	{
		FatalError ("INPUT MONITOR FAIL", ERROR_ENCODER_INIT);
	}

	m_pInputTask = new CInputTask (m_pEncoder, m_pInputMonitor);

	CNetLog::Write ("BOOT: input task started (2 ms), input test screen active");
}

void CKernel::WriteStatus (const char *pLine1, const char *pLine2)
{
	// the status display is protected by a mutex, because it is also used by
	// the network task
	if (m_pStatus != 0)
	{
		m_pStatus->Show (pLine1, pLine2);
	}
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

void CKernel::FatalError (const char *pLine, unsigned nCode)
{
	// The display is available at this point: show the failed step there too.
	WriteStatus (DEXED816_FULL_NAME, pLine);

	ErrorBlink (nCode);
}

void CKernel::WriteSoundData (unsigned nFrames)
{
	const unsigned nFramesPerWrite = 1000;
	s16 Buffer[nFramesPerWrite * WRITE_CHANNELS];

	while (nFrames > 0)
	{
		unsigned nWriteFrames = nFrames < nFramesPerWrite ? nFrames : nFramesPerWrite;

		GetSoundData (Buffer, nWriteFrames);

		unsigned nWriteBytes = nWriteFrames * WRITE_CHANNELS * sizeof (s16);

		// Note: if the queue is (almost) full, Write() accepts fewer bytes and
		// the remaining frames of this block are dropped (same as in the
		// Circle sample 34-sounddevices).
		m_pSound->Write (Buffer, nWriteBytes);

		nFrames -= nWriteFrames;
	}
}

void CKernel::GetSoundData (void *pBuffer, unsigned nFrames)
{
	s16 *pBuffer16 = (s16 *) pBuffer;

	const unsigned nCycleFrames = TONE_FRAMES + TONE_PAUSE_FRAMES;

	for (unsigned i = 0; i < nFrames; i++)
	{
		// the oscillator keeps its phase over the block boundaries
		m_Tone.NextSample ();
		float fLevel = m_Tone.GetOutputLevel ();

		// envelope: 1 s tone with 10 ms fade in/out, then 1 s pause
		float fGain = 0.0f;

		if (m_nToneFrame < TONE_FRAMES)
		{
			fGain = 1.0f;

			if (m_nToneFrame < FADE_FRAMES)
			{
				fGain = (float) m_nToneFrame / FADE_FRAMES;
			}
			else if (m_nToneFrame >= TONE_FRAMES - FADE_FRAMES)
			{
				fGain = (float) (TONE_FRAMES - 1 - m_nToneFrame) / FADE_FRAMES;
			}
		}

		if (++m_nToneFrame >= nCycleFrames)
		{
			m_nToneFrame = 0;
		}

		s16 nLevel = (s16) (fLevel * fGain * VOLUME * 32767.0f);

		for (unsigned nChannel = 0; nChannel < WRITE_CHANNELS; nChannel++)
		{
			pBuffer16[i * WRITE_CHANNELS + nChannel] = nLevel;
		}
	}
}
