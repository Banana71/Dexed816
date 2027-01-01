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
#include <circle/machineinfo.h>
#include <circle/string.h>
#include <circle/timer.h>
#include <circle/version.h>
#include "version.h"

static const char FromKernel[] = "dexed816";

CKernel::CKernel (void)
:	m_Logger (LogDebug)
{
	m_ActLED.Blink (5);		// show we are alive
}

CKernel::~CKernel (void)
{
}

boolean CKernel::Initialize (void)
{
	boolean bOK = m_Serial.Initialize (115200);

	if (bOK)
	{
		bOK = m_Logger.Initialize (&m_Serial);
	}

	return bOK;
}

TShutdownMode CKernel::Run (void)
{
	CString Message;

	Message.Format ("%s %s", DEXED816_NAME, DEXED816_VERSION);
	m_Logger.Write (FromKernel, LogNotice, "%s", (const char *) Message);

	Message.Format ("%s %s initialized", CIRCLE_NAME, CIRCLE_VERSION_STRING);
	m_Logger.Write (FromKernel, LogNotice, "%s", (const char *) Message);

	m_Logger.Write (FromKernel, LogNotice, "%s",
			CMachineInfo::Get ()->GetMachineName ());

	m_Logger.Write (FromKernel, LogNotice, "Boot test successful");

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
