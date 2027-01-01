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
#include "net/ftppath.h"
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
#define ERROR_SOUND_ALLOC	5	// I2S sound device or queue allocation failed
#define ERROR_SOUND_START	6	// CI2SSoundBaseDevice::Start() failed
#define ERROR_SOUND_STOPPED	7	// I2S/DMA stopped unexpectedly

CKernel::CKernel (void)
:	m_Logger (LogWarning),
	m_Timer (CInterruptSystem::Get ()),
	m_I2CMaster (I2C_MASTER_DEVICE, FALSE, I2C_MASTER_CONFIG),
	m_Display (&m_I2CMaster, SSD1306_WIDTH, SSD1306_HEIGHT, SSD1306_I2C_ADDRESS),
	// Font8x12 has a character cell of 8x15 pixels (height 12 + extra_height 3),
	// so two text rows (30 of 32 pixels) and 16 columns fit on the display.
	// The default Font8x16 would be 19 pixels high -> only ONE text row, and
	// every "\n" would scroll the first line away.
	m_Terminal (&m_Display, 0, Font8x12),
	m_pSound (0),
	m_nToneFrame (0),
	m_EMMC (CInterruptSystem::Get (), &m_Timer, &m_ActLED),
	m_Status (&m_Terminal),
	m_pNetConfig (0),
	m_pNetTask (0)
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

	// Step 4: text terminal on the display (Font8x12 -> 16 columns, 2 rows)
	if (!m_Terminal.Initialize ())
	{
		ErrorBlink (ERROR_TERMINAL_INIT);
	}

	m_Terminal.Write ("\x1B[?25l", 6);		// cursor off

	// Make Circle panic/error messages (e.g. failed assertions) visible on the
	// display instead of hanging silently. SetNewTarget() does not print the
	// logger banner; the log level is LogWarning (see constructor).
	m_Logger.SetNewTarget (&m_Terminal);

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

	// --- Step 5: SD card (mounted before the audio starts, because the
	//     network settings are read from SD:/minidexed.ini) ---
	if (m_EMMC.Initialize ())
	{
		if (f_mount (&m_FileSystem, "SD:", 1) == FR_OK)
		{
			m_pNetConfig = new CDexNetConfig (&m_FileSystem);
			if (m_pNetConfig != 0)
			{
				if (!m_pNetConfig->Load ())
				{
					// no minidexed.ini: keep the defaults (network disabled)
				}

				CNetLog::Initialize (&m_FileSystem, m_pNetConfig->IsDebugEnabled ());

				// minidexed.ini only has to be protected, if it contains the
				// FTP credentials (no separate SD:/dexed816.ini)
				CFTPPath::SetMiniDexedProtected (!m_pNetConfig->IsFTPSecretExternal ());
			}
		}
	}

	// --- Step 6: I2S sound device (PCM5102, master, output only) ---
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

	// --- Step 7: network (WLAN, DHCP, FTP server) in a separate task ---
	// The audio is running now. The network task loads the WLAN firmware (which
	// blocks for a while), therefore the sound queue has been sized generously
	// (see QUEUE_SIZE_MSECS in config.h).
	if (   m_pNetConfig != 0
	    && m_pNetConfig->IsNetworkEnabled ())
	{
		m_pNetTask = new CNetworkTask (m_pNetConfig, &m_Status);
	}

	// --- main loop: keep the sound queue filled, blink the Act LED ---
	unsigned nTick = 0;
	for (;;)
	{
		// MsSleep() gives the CPU to the network and FTP tasks, while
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

void CKernel::WriteStatus (const char *pLine1, const char *pLine2)
{
	// the status display is protected by a mutex, because it is also used by
	// the network task
	m_Status.Show (pLine1, pLine2);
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
