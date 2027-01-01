//
// ftpworker.h
//
// FTP session (one client connection) for Dexed816
//
// Derived from mt32-pi (src/net/ftpworker.h / ftpworker.cpp):
//   mt32-pi - A baremetal MIDI synthesizer for Raspberry Pi
//   Copyright (C) 2020-2023 Dale Whinham <daleyo@gmail.com>
//   Licensed under the GNU General Public License v3 or later
// Adapted for Dexed816 (C) 2027 Peter Berghoff: FTP root is the SD card only,
// strict path validation, upload via temporary file, protected configuration
// files, yields during transfers (audio runs in the same core).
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
#ifndef _net_ftpworker_h
#define _net_ftpworker_h

#include <circle/net/ipaddress.h>
#include <circle/net/socket.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include <circle/types.h>

/// \class CFTPWorker
/// \brief Handles one FTP control connection and its data transfers
class CFTPWorker : protected CTask
{
public:
	CFTPWorker (CSocket *pControlSocket, const char *pUser, const char *pPassword);
	~CFTPWorker (void);

	void Run (void) override;

	static unsigned GetInstanceCount (void) { return s_nInstanceCount; }

private:
	// data connection
	CSocket *OpenDataConnection (void);
	void CloseDataConnection (void);

	// helpers
	boolean SendStatus (unsigned nCode, const char *pMessage);
	boolean CheckLoggedIn (void);
	boolean Resolve (const char *pArgument, CString *pFTPPath, CString *pFatFsPath);
	boolean IsControlConnectionClosed (void);
	void ProcessCommand (char *pLine);

	// FTP command handlers
	boolean System (const char *pArgs);
	boolean Username (const char *pArgs);
	boolean Password (const char *pArgs);
	boolean Type (const char *pArgs);
	boolean Passive (const char *pArgs);
	boolean Port (const char *pArgs);
	boolean Retrieve (const char *pArgs);
	boolean Store (const char *pArgs);
	boolean Delete (const char *pArgs);
	boolean RemoveDirectory (const char *pArgs);
	boolean MakeDirectory (const char *pArgs);
	boolean ChangeWorkingDirectory (const char *pArgs);
	boolean ChangeToParentDirectory (const char *pArgs);
	boolean PrintWorkingDirectory (const char *pArgs);
	boolean List (const char *pArgs);
	boolean ListFileNames (const char *pArgs);
	boolean RenameFrom (const char *pArgs);
	boolean RenameTo (const char *pArgs);
	boolean Size (const char *pArgs);
	boolean Features (const char *pArgs);
	boolean Options (const char *pArgs);
	boolean NoOp (const char *pArgs);
	boolean Bye (const char *pArgs);

private:
	struct TFTPCommand
	{
		const char *pCmdString;
		boolean (CFTPWorker::*pHandler) (const char *pArgs);
	};

	static const TFTPCommand Commands[];

	// authentication
	CString m_ExpectedUser;
	CString m_ExpectedPassword;
	CString m_User;
	CString m_Password;
	boolean m_bLoggedIn;

	// sockets
	CSocket	  *m_pControlSocket;
	CSocket	  *m_pDataSocket;
	u16	   m_nDataSocketPort;
	CIPAddress m_DataSocketIPAddress;
	boolean	   m_bPassiveMode;

	// buffers
	// NOTE: Circle's CSocket::Receive() throws away the remaining part of a
	// received TCP segment, if the given buffer is smaller than the segment.
	// Therefore the receive buffers must be at least as large as the maximum
	// TCP segment size (MSS = 1460 bytes on Ethernet/WLAN).
	char	 m_CommandBuffer[4096];
	unsigned m_nCommandLength;
	u8	 m_DataBuffer[2048];

	// session state
	CString m_CurrentPath;
	CString m_RenameFrom;

	static unsigned s_nInstanceCount;
};

#endif
