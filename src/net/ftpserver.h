//
// ftpserver.h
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
#ifndef _net_ftpserver_h
#define _net_ftpserver_h

#include <circle/net/socket.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include <circle/types.h>

/// \class CFTPServer
/// \brief Listens on the FTP control port and spawns one worker per client
/// \note Only one simultaneous client connection is supported.
class CFTPServer : protected CTask
{
public:
	static const u16 ListenPort = 21;
	static const unsigned MaxConnections = 1;

public:
	CFTPServer (const char *pUser, const char *pPassword);
	~CFTPServer (void);

	/// \brief Create the listen socket and start the listener task
	/// \return Listener is active? (The task is running afterwards.)
	boolean Initialize (void);

	void Run (void) override;

private:
	CSocket *m_pListenSocket;
	CString	 m_User;
	CString	 m_Password;
};

#endif
