//
// ftpserver.cpp
//
// FTP server (listener task) for Dexed816
//
// Derived from mt32-pi (src/net/ftpdaemon.h / ftpdaemon.cpp):
//   mt32-pi - A baremetal MIDI synthesizer for Raspberry Pi
//   Copyright (C) 2020-2023 Dale Whinham <daleyo@gmail.com>
//   Licensed under the GNU General Public License v3 or later
// Adapted for Dexed816 (C) 2027 Peter Berghoff: credentials from the configuration
// file, no mDNS / reboot hooks, single simultaneous client.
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
#include "ftpserver.h"
#include "ftpworker.h"

#include <circle/net/in.h>
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/sched/scheduler.h>
#include <circle/util.h>

static const char RejectMessage[] = "421 Too many connections. Try again later.\r\n";

CFTPServer::CFTPServer (const char *pUser, const char *pPassword)
:	CTask (TASK_STACK_SIZE, TRUE),		// created suspended, Start() is called by Initialize()
	m_pListenSocket (0),
	m_User (pUser != 0 ? pUser : ""),
	m_Password (pPassword != 0 ? pPassword : "")
{
}

CFTPServer::~CFTPServer (void)
{
	if (m_pListenSocket != 0)
	{
		delete m_pListenSocket;
		m_pListenSocket = 0;
	}
}

boolean CFTPServer::Initialize (void)
{
	CNetSubSystem *pNet = CNetSubSystem::Get ();
	if (pNet == 0)
	{
		return FALSE;
	}

	m_pListenSocket = new CSocket (pNet, IPPROTO_TCP);
	if (m_pListenSocket == 0)
	{
		return FALSE;
	}

	if (m_pListenSocket->Bind (ListenPort) != 0)
	{
		delete m_pListenSocket;
		m_pListenSocket = 0;

		return FALSE;
	}

	if (m_pListenSocket->Listen () != 0)
	{
		delete m_pListenSocket;
		m_pListenSocket = 0;

		return FALSE;
	}

	Start ();

	return TRUE;
}

void CFTPServer::Run (void)
{
	while (m_pListenSocket != 0)
	{
		CIPAddress ClientIPAddress;
		u16 nClientPort = 0;

		CSocket *pConnection = m_pListenSocket->Accept (&ClientIPAddress, &nClientPort);
		if (pConnection == 0)
		{
			CScheduler::Get ()->Yield ();
			continue;
		}

		if (CFTPWorker::GetInstanceCount () >= MaxConnections)
		{
			pConnection->Send (RejectMessage, sizeof RejectMessage - 1, 0);
			delete pConnection;

			continue;
		}

		new CFTPWorker (pConnection, m_User, m_Password);
	}
}
