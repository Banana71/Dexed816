//
// nettask.cpp
//
// Dexed816 - network bring-up task (WLAN, DHCP, FTP server)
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
#include "nettask.h"
#include "../config/hardwareconfig.h"
#include "../config/ftpconfig.h"
#include "netmanager.h"
#include "ftpserver.h"
#include "netlog.h"
#include "../statusdisplay.h"

#include <circle/net/mdnspublisher.h>
#include <circle/net/netsubsystem.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

// Time to wait for an IP address before the timeout is shown on the display
static const unsigned ConnectTimeoutSeconds = 60;

CNetworkTask::CNetworkTask (CHardwareConfig *pConfig, CFtpConfig *pFTPConfig,
			    CStatusDisplay *pStatus)
:	CTask (TASK_STACK_SIZE),
	m_pConfig (pConfig),
	m_pFTPConfig (pFTPConfig),
	m_pStatus (pStatus),
	m_pNet (0),
	m_pFTPServer (0),
	m_pMDNS (0),
	m_bUp (FALSE),
	m_bFTPStarted (FALSE)
{
	m_LastIP[0] = '\0';
}

CNetworkTask::~CNetworkTask (void)
{
	delete m_pMDNS;
	m_pMDNS = 0;

	delete m_pFTPServer;
	m_pFTPServer = 0;

	delete m_pNet;
	m_pNet = 0;
}

void CNetworkTask::ShowIP (const char *pIPAddress, const char *pLine2)
{
	CString Line;

	unsigned nColumns = m_pStatus != 0 ? m_pStatus->GetColumns () : 0;
	if (nColumns >= 3 && strlen (pIPAddress) <= nColumns - 3)
	{
		Line.Format ("IP %s", pIPAddress);
	}
	else
	{
		Line = pIPAddress;
	}

	ShowState ((const char *) Line, pLine2);
}

void CNetworkTask::ShowState (const char *pLine1, const char *pLine2)
{
	// the network state always goes to the system log, because the status
	// display may be in use by another component (e.g. the input test)
	CNetLog::Write ("NET: %s / %s",
			pLine1 != 0 ? pLine1 : "",
			pLine2 != 0 ? pLine2 : "");

	if (m_pStatus != 0)
	{
		m_pStatus->Show (pLine1, pLine2);
	}
}

boolean CNetworkTask::StartFTPServer (const char *pIPAddress)
{
	if (m_pFTPConfig == 0 || !m_pFTPConfig->IsFTPEnabled ())
	{
		ShowIP (pIPAddress, "FTP OFF");

		return FALSE;
	}

	// never start the server with an empty user name or password
	if (!m_pFTPConfig->HasCredentials ())
	{
		ShowIP (pIPAddress, "FTP NO CRED");

		return FALSE;
	}

	const char *pUsername = m_pFTPConfig->GetFTPUsername ();

	if (m_pFTPConfig->IsCredentialsFromHardware ())
	{
		// deprecated: the credentials should be stored in SD:/ftp.ini
		CNetLog::Write ("CFG: FTP credentials from hardware.ini (use ftp.ini)");
	}

	m_pFTPServer = new CFTPServer (pUsername, m_pFTPConfig->GetFTPPassword ());
	if (m_pFTPServer == 0 || !m_pFTPServer->Initialize ())
	{
		delete m_pFTPServer;
		m_pFTPServer = 0;

		ShowIP (pIPAddress, "FTP FAIL");

		return FALSE;
	}

	if (m_pFTPConfig->IsMDNSEnabled () && m_pMDNS == 0)
	{
		m_pMDNS = new CmDNSPublisher (CNetSubSystem::Get ());
		if (m_pMDNS != 0)
		{
			m_pMDNS->PublishService (m_pConfig->GetHostname (),
						 "_ftp._tcp",
						 CFTPServer::ListenPort);
		}
	}

	ShowIP (pIPAddress, "FTP READY");

	return TRUE;
}

void CNetworkTask::Run (void)
{
	ShowState ("DEXED816", "WLAN INIT");

	m_pNet = new CNetManager (m_pConfig);
	if (m_pNet == 0 || !m_pNet->Start ())
	{
		ShowState ("DEXED816", "WLAN FAIL");

		return;			// network failed, audio continues without it
	}

	ShowState ("DEXED816", "WLAN CONNECT");

	unsigned nStartTicks = CTimer::GetClockTicks ();
	boolean bTimeoutShown = FALSE;

	for (;;)
	{
		if (m_pNet->IsRunning ())
		{
			char IPAddress[16];
			m_pNet->GetIPAddressString (IPAddress, sizeof IPAddress);

			if (!m_bUp)
			{
				m_bUp = TRUE;
				bTimeoutShown = FALSE;

				strcpy (m_LastIP, IPAddress);

				if (!m_bFTPStarted)
				{
					m_bFTPStarted = StartFTPServer (IPAddress);
				}
				else
				{
					ShowIP (IPAddress, "FTP READY");
				}
			}
			else if (strcmp (IPAddress, m_LastIP) != 0)
			{
				strcpy (m_LastIP, IPAddress);

				ShowIP (IPAddress, m_bFTPStarted ? "FTP READY" : "FTP OFF");
			}
		}
		else if (m_bUp)
		{
			m_bUp = FALSE;
			nStartTicks = CTimer::GetClockTicks ();

			ShowState ("NO WLAN", "440Hz TEST");
		}
		else if (   !bTimeoutShown
			 && CTimer::GetClockTicks () - nStartTicks >= ConnectTimeoutSeconds * CLOCKHZ)
		{
			bTimeoutShown = TRUE;

			ShowState ("DEXED816", "WLAN NO IP");
		}

		CScheduler::Get ()->MsSleep (500);
	}
}
