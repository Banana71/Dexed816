//
// ftpworker.cpp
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
#include "ftpworker.h"
#include "ftppath.h"
#include "netlog.h"

#include <circle/net/in.h>
#include <circle/net/netsubsystem.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>

static const u16 PassivePort = 9000;		// fixed passive data port
static const unsigned SocketTimeout = 60;	// seconds
static const unsigned MaxRetries = 3;

const CFTPWorker::TFTPCommand CFTPWorker::Commands[] =
{
	{ "SYST", &CFTPWorker::System },
	{ "USER", &CFTPWorker::Username },
	{ "PASS", &CFTPWorker::Password },
	{ "TYPE", &CFTPWorker::Type },
	{ "PASV", &CFTPWorker::Passive },
	{ "PORT", &CFTPWorker::Port },
	{ "RETR", &CFTPWorker::Retrieve },
	{ "STOR", &CFTPWorker::Store },
	{ "DELE", &CFTPWorker::Delete },
	{ "RMD",  &CFTPWorker::RemoveDirectory },
	{ "MKD",  &CFTPWorker::MakeDirectory },
	{ "CWD",  &CFTPWorker::ChangeWorkingDirectory },
	{ "CDUP", &CFTPWorker::ChangeToParentDirectory },
	{ "PWD",  &CFTPWorker::PrintWorkingDirectory },
	{ "LIST", &CFTPWorker::List },
	{ "NLST", &CFTPWorker::ListFileNames },
	{ "SIZE", &CFTPWorker::Size },
	{ "FEAT", &CFTPWorker::Features },
	{ "OPTS", &CFTPWorker::Options },
	{ "RNFR", &CFTPWorker::RenameFrom },
	{ "RNTO", &CFTPWorker::RenameTo },
	{ "NOOP", &CFTPWorker::NoOp },
	{ "BYE",  &CFTPWorker::Bye },
	{ "QUIT", &CFTPWorker::Bye },
};

unsigned CFTPWorker::s_nInstanceCount = 0;

CFTPWorker::CFTPWorker (CSocket *pControlSocket, const char *pUser, const char *pPassword)
:	CTask (TASK_STACK_SIZE),
	m_ExpectedUser (pUser != 0 ? pUser : ""),
	m_ExpectedPassword (pPassword != 0 ? pPassword : ""),
	m_User (""),
	m_Password (""),
	m_bLoggedIn (FALSE),
	m_pControlSocket (pControlSocket),
	m_pDataSocket (0),
	m_nDataSocketPort (0),
	m_bPassiveMode (TRUE),
	m_nCommandLength (0),
	m_CurrentPath ("/")
{
	m_CommandBuffer[0] = '\0';

	s_nInstanceCount++;
}

CFTPWorker::~CFTPWorker (void)
{
	CloseDataConnection ();

	if (m_pControlSocket != 0)
	{
		delete m_pControlSocket;
		m_pControlSocket = 0;
	}

	s_nInstanceCount--;
}

boolean CFTPWorker::SendStatus (unsigned nCode, const char *pMessage)
{
	if (m_pControlSocket == 0)
	{
		return FALSE;
	}

	CString String;
	String.Format ("%u %s\r\n", nCode, pMessage != 0 ? pMessage : "");

	if (CNetLog::IsVerboseEnabled ())
	{
		CNetLog::Write ("> %u %s", nCode, pMessage != 0 ? pMessage : "");
	}

	return m_pControlSocket->Send ((const char *) String, String.GetLength (), 0) >= 0;
}

boolean CFTPWorker::CheckLoggedIn (void)
{
	if (m_bLoggedIn)
	{
		return TRUE;
	}

	SendStatus (530, "Not logged in.");

	return FALSE;
}

boolean CFTPWorker::Resolve (const char *pArgument, CString *pFTPPath, CString *pFatFsPath)
{
	char FTPBuffer[CFTPPath::MaxPathLength + 1];
	if (!CFTPPath::Normalize (m_CurrentPath, pArgument, FTPBuffer, sizeof FTPBuffer))
	{
		return FALSE;
	}

	char FatFsBuffer[CFTPPath::MaxPathLength + 8];
	if (!CFTPPath::ToFatFs (FTPBuffer, FatFsBuffer, sizeof FatFsBuffer))
	{
		return FALSE;
	}

	*pFTPPath = FTPBuffer;
	*pFatFsPath = FatFsBuffer;

	return TRUE;
}

boolean CFTPWorker::IsControlConnectionClosed (void)
{
	if (m_pControlSocket == 0)
	{
		return TRUE;
	}

	char Buffer[2048];		// large enough for a full TCP segment
	int nReceived = m_pControlSocket->Receive (Buffer, sizeof Buffer, MSG_DONTWAIT);
	if (nReceived < 0)
	{
		return TRUE;
	}

	if (nReceived > 0)
	{
		// keep received bytes for the command loop
		if (m_nCommandLength + (unsigned) nReceived < sizeof m_CommandBuffer)
		{
			memcpy (m_CommandBuffer + m_nCommandLength, Buffer, nReceived);
			m_nCommandLength += nReceived;
			m_CommandBuffer[m_nCommandLength] = '\0';
		}
	}

	return FALSE;
}

CSocket *CFTPWorker::OpenDataConnection (void)
{
	CNetSubSystem *pNet = CNetSubSystem::Get ();
	if (pNet == 0)
	{
		return 0;
	}

	CSocket *pDataSocket = 0;

	if (m_bPassiveMode)
	{
		if (m_pDataSocket == 0)
		{
			SendStatus (425, "No passive data port open.");

			return 0;
		}

		for (unsigned i = 0; i < MaxRetries && pDataSocket == 0; i++)
		{
			CIPAddress ClientIPAddress;
			u16 nClientPort = 0;

			pDataSocket = m_pDataSocket->Accept (&ClientIPAddress, &nClientPort);
			if (pDataSocket == 0)
			{
				CScheduler::Get ()->Yield ();
			}
		}

		// the passive port is reopened by the next PASV command
		delete m_pDataSocket;
		m_pDataSocket = 0;
	}
	else
	{
		pDataSocket = new CSocket (pNet, IPPROTO_TCP);
		if (pDataSocket != 0)
		{
			if (pDataSocket->Connect (m_DataSocketIPAddress, m_nDataSocketPort) < 0)
			{
				delete pDataSocket;
				pDataSocket = 0;
			}
		}
	}

	if (pDataSocket == 0)
	{
		SendStatus (425, "Couldn't open data connection.");
	}

	return pDataSocket;
}

void CFTPWorker::CloseDataConnection (void)
{
	if (m_pDataSocket != 0)
	{
		delete m_pDataSocket;
		m_pDataSocket = 0;
	}
}

void CFTPWorker::ProcessCommand (char *pLine)
{
	size_t nLength = strlen (pLine);
	while (nLength > 0 && (pLine[nLength-1] == '\r' || pLine[nLength-1] == '\n'))
	{
		pLine[--nLength] = '\0';
	}

	if (nLength == 0)
	{
		return;
	}

	if (CNetLog::IsVerboseEnabled ())
	{
		// never log the password
		if (strncasecmp (pLine, "PASS ", 5) == 0)
		{
			CNetLog::Write ("< PASS ****");
		}
		else
		{
			CNetLog::Write ("< %s", pLine);
		}
	}

	char *pSavePtr = 0;
	char *pToken = strtok_r (pLine, " ", &pSavePtr);
	if (pToken == 0)
	{
		return;
	}

	const char *pArgs = pSavePtr != 0 ? pSavePtr : "";

	for (unsigned i = 0; i < sizeof Commands / sizeof Commands[0]; i++)
	{
		if (strcasecmp (pToken, Commands[i].pCmdString) == 0)
		{
			(this->*Commands[i].pHandler) (pArgs);

			return;
		}
	}

	SendStatus (502, "Command not implemented.");
}

void CFTPWorker::Run (void)
{
	if (m_pControlSocket == 0)
	{
		return;
	}

	SendStatus (220, "Dexed816 FTP server ready.");

	unsigned nStartTicks = CTimer::GetClockTicks ();

	while (m_pControlSocket != 0)
	{
		// read into a buffer, which is large enough for a full TCP segment
		char ReadBuffer[2048];

		int nReceived = m_pControlSocket->Receive (ReadBuffer, sizeof ReadBuffer, MSG_DONTWAIT);
		if (nReceived == 0)
		{
			if (CTimer::GetClockTicks () - nStartTicks >= SocketTimeout * CLOCKHZ)
			{
				SendStatus (421, "Idle timeout.");
				break;
			}

			// do not spin: the audio task and the network stack need the CPU
			CScheduler::Get ()->MsSleep (10);
			continue;
		}

		if (nReceived < 0)
		{
			break;			// control connection closed
		}

		if (m_nCommandLength + (unsigned) nReceived >= sizeof m_CommandBuffer)
		{
			m_nCommandLength = 0;
			m_CommandBuffer[0] = '\0';

			SendStatus (500, "Command line too long.");
		}
		else
		{
			memcpy (m_CommandBuffer + m_nCommandLength, ReadBuffer, nReceived);
			m_nCommandLength += nReceived;
			m_CommandBuffer[m_nCommandLength] = '\0';
		}

		// process all complete lines in the buffer
		for (;;)
		{
			char *pNewline = strchr (m_CommandBuffer, '\n');
			if (pNewline == 0)
			{
				break;
			}

			unsigned nConsumed = (unsigned) (pNewline + 1 - m_CommandBuffer);
			*pNewline = '\0';

			ProcessCommand (m_CommandBuffer);

			if (m_pControlSocket == 0)
			{
				return;		// QUIT was processed
			}

			unsigned nRest = m_nCommandLength - nConsumed;
			memmove (m_CommandBuffer, m_CommandBuffer + nConsumed, nRest);
			m_nCommandLength = nRest;
			m_CommandBuffer[m_nCommandLength] = '\0';
		}

		nStartTicks = CTimer::GetClockTicks ();
	}
}

// --- simple commands ---

boolean CFTPWorker::System (const char *pArgs)
{
	return SendStatus (215, "UNIX Type: L8");
}

boolean CFTPWorker::Username (const char *pArgs)
{
	m_User = pArgs;
	m_bLoggedIn = FALSE;

	return SendStatus (331, "Password required.");
}

boolean CFTPWorker::Password (const char *pArgs)
{
	m_Password = pArgs;

	if (   m_User.Compare ((const char *) m_ExpectedUser) == 0
	    && m_Password.Compare ((const char *) m_ExpectedPassword) == 0)
	{
		m_bLoggedIn = TRUE;

		return SendStatus (230, "User logged in.");
	}

	m_bLoggedIn = FALSE;

	return SendStatus (530, "Login incorrect.");
}

boolean CFTPWorker::Type (const char *pArgs)
{
	// all transfers are binary
	return SendStatus (200, "Type set to binary.");
}

boolean CFTPWorker::NoOp (const char *pArgs)
{
	return SendStatus (200, "OK.");
}

boolean CFTPWorker::Bye (const char *pArgs)
{
	SendStatus (221, "Goodbye.");

	if (m_pControlSocket != 0)
	{
		delete m_pControlSocket;
		m_pControlSocket = 0;
	}

	return TRUE;
}

boolean CFTPWorker::PrintWorkingDirectory (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	CString String;
	String.Format ("\"%s\" is the current directory.", (const char *) m_CurrentPath);

	return SendStatus (257, (const char *) String);
}

// --- data connection setup ---

boolean CFTPWorker::Passive (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	CloseDataConnection ();

	CNetSubSystem *pNet = CNetSubSystem::Get ();
	if (pNet == 0)
	{
		return FALSE;
	}

	m_pDataSocket = new CSocket (pNet, IPPROTO_TCP);
	if (m_pDataSocket == 0)
	{
		return SendStatus (425, "Could not open passive port.");
	}

	if (   m_pDataSocket->Bind (PassivePort) != 0
	    || m_pDataSocket->Listen () != 0)
	{
		CloseDataConnection ();

		return SendStatus (425, "Could not open passive port.");
	}

	m_bPassiveMode = TRUE;
	m_nDataSocketPort = PassivePort;

	u8 IPAddress[4];
	pNet->GetConfig ()->GetIPAddress ()->CopyTo (IPAddress);

	CString String;
	String.Format ("Entering passive mode (%u,%u,%u,%u,%u,%u).",
		       IPAddress[0], IPAddress[1], IPAddress[2], IPAddress[3],
		       PassivePort >> 8, PassivePort & 0xFF);

	return SendStatus (227, (const char *) String);
}

boolean CFTPWorker::Port (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	u8 IPAddress[4];
	u16 nPort = 0;

	const char *p = pArgs;
	for (unsigned i = 0; i < 6; i++)
	{
		char *pEnd = 0;
		unsigned long nValue = strtoul (p, &pEnd, 10);
		if (pEnd == p || nValue > 255)
		{
			return SendStatus (501, "Syntax error in PORT command.");
		}

		if (i < 4)
		{
			IPAddress[i] = (u8) nValue;
		}
		else if (i == 4)
		{
			nPort = (u16) (nValue << 8);
		}
		else
		{
			nPort |= (u16) nValue;
		}

		p = pEnd;
		if (i < 5)
		{
			if (*p != ',')
			{
				return SendStatus (501, "Syntax error in PORT command.");
			}
			++p;
		}
	}

	CloseDataConnection ();

	m_DataSocketIPAddress.Set (IPAddress);
	m_nDataSocketPort = nPort;
	m_bPassiveMode = FALSE;

	return SendStatus (200, "PORT command successful.");
}

// --- file transfer ---

boolean CFTPWorker::Retrieve (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	CString FTPPath, FatFsPath;
	if (!Resolve (pArgs, &FTPPath, &FatFsPath))
	{
		return SendStatus (550, "Invalid path.");
	}

	if (CFTPPath::IsProtected (FTPPath))
	{
		return SendStatus (550, "Access to this file is not allowed.");
	}

	FIL File;
	if (f_open (&File, FatFsPath, FA_READ) != FR_OK)
	{
		return SendStatus (550, "Could not open file for reading.");
	}

	if (!SendStatus (150, "Opening data connection."))
	{
		f_close (&File);

		return FALSE;
	}

	CSocket *pDataSocket = OpenDataConnection ();
	if (pDataSocket == 0)
	{
		f_close (&File);

		return FALSE;
	}

	boolean bOK = TRUE;
	const FSIZE_t FileSize = f_size (&File);
	FSIZE_t nSent = 0;

	while (nSent < FileSize)
	{
		UINT nRead = 0;
		if (   f_read (&File, m_DataBuffer, sizeof m_DataBuffer, &nRead) != FR_OK
		    || nRead == 0)
		{
			bOK = FALSE;
			break;
		}

		if (pDataSocket->Send (m_DataBuffer, nRead, 0) < 0)
		{
			bOK = FALSE;
			break;
		}

		nSent += nRead;

		CScheduler::Get ()->Yield ();		// keep the audio task alive
	}

	delete pDataSocket;
	f_close (&File);

	return SendStatus (bOK ? 226 : 426,
			   bOK ? "Transfer complete." : "Transfer aborted.");
}

boolean CFTPWorker::Store (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	CString FTPPath, FatFsPath;
	if (!Resolve (pArgs, &FTPPath, &FatFsPath))
	{
		return SendStatus (553, "Invalid file name.");
	}

	if (FTPPath.Compare ("/") == 0)
	{
		return SendStatus (553, "Invalid file name.");
	}

	// an existing directory cannot be replaced by a file
	FILINFO TargetInfo;
	if (   f_stat (FatFsPath, &TargetInfo) == FR_OK
	    && (TargetInfo.fattrib & AM_DIR) != 0)
	{
		return SendStatus (553, "Target is a directory.");
	}

	// Upload into a temporary file in the target directory. The existing
	// target file is only replaced, when the upload has been completed.
	CString TempFatFsPath;
	TempFatFsPath.Format ("%s.dxpart", (const char *) FatFsPath);

	FIL File;
	if (f_open (&File, TempFatFsPath, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK)
	{
		return SendStatus (450, "Could not create file for writing.");
	}

	if (!SendStatus (150, "Ok to send data."))
	{
		f_close (&File);
		f_unlink (TempFatFsPath);

		return FALSE;
	}

	CSocket *pDataSocket = OpenDataConnection ();
	if (pDataSocket == 0)
	{
		f_close (&File);
		f_unlink (TempFatFsPath);

		return FALSE;
	}

	boolean bOK = TRUE;
	unsigned nStartTicks = CTimer::GetClockTicks ();

	for (;;)
	{
		int nReceived = pDataSocket->Receive (m_DataBuffer, sizeof m_DataBuffer,
						      MSG_DONTWAIT);
		if (nReceived == 0)
		{
			if (CTimer::GetClockTicks () - nStartTicks >= SocketTimeout * CLOCKHZ)
			{
				bOK = FALSE;
				break;
			}

			CScheduler::Get ()->Yield ();
			continue;
		}

		if (nReceived < 0)
		{
			break;			// data connection closed -> upload finished
		}

		UINT nWritten = 0;
		if (   f_write (&File, m_DataBuffer, (UINT) nReceived, &nWritten) != FR_OK
		    || nWritten != (UINT) nReceived)
		{
			bOK = FALSE;
			break;
		}

		nStartTicks = CTimer::GetClockTicks ();

		CScheduler::Get ()->Yield ();		// keep the audio task alive
	}

	delete pDataSocket;

	// an interrupted upload (control connection gone) must not replace the target
	if (bOK && IsControlConnectionClosed ())
	{
		bOK = FALSE;
	}

	if (bOK && f_sync (&File) != FR_OK)
	{
		bOK = FALSE;
	}

	if (f_close (&File) != FR_OK)
	{
		bOK = FALSE;
	}

	if (bOK)
	{
		// replace the target file (if it exists)
		if (f_stat (FatFsPath, &TargetInfo) == FR_OK)
		{
			if (f_unlink (FatFsPath) != FR_OK)
			{
				bOK = FALSE;
			}
		}

		if (bOK && f_rename (TempFatFsPath, FatFsPath) != FR_OK)
		{
			bOK = FALSE;
		}
	}

	if (!bOK)
	{
		f_unlink (TempFatFsPath);	// keep the original file untouched
	}

	return SendStatus (bOK ? 226 : 426,
			   bOK ? "Transfer complete." : "Transfer aborted.");
}

// --- file and directory management ---

// Configuration files (credentials) and temporary upload files are not listed
static boolean IsHiddenName (const char *pName)
{
	return    CFTPPath::IsUploadTempName (pName)
	       || CFTPPath::IsProtected (pName);
}

// Date and time in the format, which "ls -l" (UNIX) uses (e.g. "Jan  1 12:34")
static const char *const MonthNames[12] =
{
	"Jan", "Feb", "Mar", "Apr", "May", "Jun",
	"Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

static void FormatUnixTimestamp (u16 nDate, u16 nTime, char *pBuffer, size_t nSize)
{
	unsigned nMonth  = (nDate >> 5) & 0x0F;
	unsigned nDay    = nDate & 0x1F;
	unsigned nHour   = (nTime >> 11) & 0x1F;
	unsigned nMinute = (nTime >> 5) & 0x3F;

	if (nMonth < 1 || nMonth > 12)
	{
		nMonth = 1;
	}

	if (nDay < 1)
	{
		nDay = 1;
	}

	CString String;
	String.Format ("%s %2u %02u:%02u", MonthNames[nMonth-1], nDay, nHour, nMinute);

	strncpy (pBuffer, (const char *) String, nSize - 1);
	pBuffer[nSize - 1] = '\0';
}

boolean CFTPWorker::Delete (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	CString FTPPath, FatFsPath;
	if (!Resolve (pArgs, &FTPPath, &FatFsPath))
	{
		return SendStatus (550, "Invalid path.");
	}

	if (CFTPPath::IsProtected (FTPPath))
	{
		return SendStatus (550, "This file cannot be deleted via FTP.");
	}

	if (f_unlink (FatFsPath) != FR_OK)
	{
		return SendStatus (550, "File was not deleted.");
	}

	return SendStatus (250, "File deleted.");
}

boolean CFTPWorker::RemoveDirectory (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	CString FTPPath, FatFsPath;
	if (!Resolve (pArgs, &FTPPath, &FatFsPath))
	{
		return SendStatus (550, "Invalid path.");
	}

	if (FTPPath.Compare ("/") == 0)
	{
		return SendStatus (550, "The root directory cannot be removed.");
	}

	// FatFs f_unlink() removes an empty directory only
	if (f_unlink (FatFsPath) != FR_OK)
	{
		return SendStatus (550, "Directory was not removed.");
	}

	return SendStatus (250, "Directory removed.");
}

boolean CFTPWorker::MakeDirectory (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	CString FTPPath, FatFsPath;
	if (!Resolve (pArgs, &FTPPath, &FatFsPath))
	{
		return SendStatus (550, "Invalid path.");
	}

	if (f_mkdir (FatFsPath) != FR_OK)
	{
		return SendStatus (550, "Directory creation failed.");
	}

	CString String;
	String.Format ("\"%s\" directory created.", (const char *) FTPPath);

	return SendStatus (257, (const char *) String);
}

boolean CFTPWorker::ChangeWorkingDirectory (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	CString FTPPath, FatFsPath;
	if (!Resolve (pArgs, &FTPPath, &FatFsPath))
	{
		return SendStatus (550, "Invalid path.");
	}

	DIR Dir;
	if (f_opendir (&Dir, FatFsPath) != FR_OK)
	{
		return SendStatus (550, "Directory unavailable.");
	}
	f_closedir (&Dir);

	m_CurrentPath = FTPPath;

	CString String;
	String.Format ("\"%s\" is the current directory.", (const char *) FTPPath);

	return SendStatus (250, (const char *) String);
}

boolean CFTPWorker::ChangeToParentDirectory (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	char Buffer[CFTPPath::MaxPathLength + 1];
	if (!CFTPPath::Normalize (m_CurrentPath, "..", Buffer, sizeof Buffer))
	{
		return SendStatus (550, "Invalid path.");
	}

	m_CurrentPath = Buffer;

	CString String;
	String.Format ("\"%s\" is the current directory.", (const char *) m_CurrentPath);

	return SendStatus (250, (const char *) String);
}

boolean CFTPWorker::RenameFrom (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	CString FTPPath, FatFsPath;
	if (!Resolve (pArgs, &FTPPath, &FatFsPath))
	{
		return SendStatus (550, "Invalid path.");
	}

	if (CFTPPath::IsProtected (FTPPath))
	{
		return SendStatus (550, "This file cannot be renamed via FTP.");
	}

	FILINFO Info;
	if (f_stat (FatFsPath, &Info) != FR_OK)
	{
		return SendStatus (550, "File not found.");
	}

	m_RenameFrom = FTPPath;

	return SendStatus (350, "Ready for RNTO.");
}

boolean CFTPWorker::RenameTo (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	if (m_RenameFrom.GetLength () == 0)
	{
		return SendStatus (503, "RNFR required first.");
	}

	CString FTPPath, FatFsPath;
	if (!Resolve (pArgs, &FTPPath, &FatFsPath))
	{
		return SendStatus (553, "Invalid file name.");
	}

	if (CFTPPath::IsProtected (FTPPath))
	{
		return SendStatus (553, "This file name is not allowed.");
	}

	char SourceBuffer[CFTPPath::MaxPathLength + 8];
	if (!CFTPPath::ToFatFs ((const char *) m_RenameFrom, SourceBuffer, sizeof SourceBuffer))
	{
		m_RenameFrom = "";

		return SendStatus (553, "Invalid file name.");
	}

	m_RenameFrom = "";

	if (f_rename (SourceBuffer, FatFsPath) != FR_OK)
	{
		return SendStatus (550, "Rename failed.");
	}

	return SendStatus (250, "Rename successful.");
}

boolean CFTPWorker::Size (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	CString FTPPath, FatFsPath;
	if (!Resolve (pArgs, &FTPPath, &FatFsPath))
	{
		return SendStatus (550, "Invalid path.");
	}

	if (CFTPPath::IsProtected (FTPPath))
	{
		return SendStatus (550, "Access to this file is not allowed.");
	}

	FILINFO Info;
	if (f_stat (FatFsPath, &Info) != FR_OK)
	{
		return SendStatus (550, "File not found.");
	}

	CString String;
	String.Format ("%u", (unsigned) Info.fsize);

	return SendStatus (213, (const char *) String);
}

boolean CFTPWorker::Features (const char *pArgs)
{
	if (m_pControlSocket == 0)
	{
		return FALSE;
	}

	static const char Features[] = "211-Features:\r\n SIZE\r\n PASV\r\n211 End\r\n";

	return m_pControlSocket->Send (Features, sizeof Features - 1, 0) >= 0;
}

boolean CFTPWorker::Options (const char *pArgs)
{
	// e.g. "OPTS UTF8 ON" -> accepted, the server always sends plain ASCII
	return SendStatus (200, "OK.");
}

// --- directory listings ---

boolean CFTPWorker::List (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	if (!SendStatus (150, "Opening data connection."))
	{
		return FALSE;
	}

	CSocket *pDataSocket = OpenDataConnection ();
	if (pDataSocket == 0)
	{
		return TRUE;
	}

	boolean bOK = TRUE;

	// FatFs path of the current FTP directory (e.g. "SD:/" or "SD:/dir")
	char FatFsPath[CFTPPath::MaxPathLength + 8];
	if (!CFTPPath::ToFatFs ((const char *) m_CurrentPath, FatFsPath, sizeof FatFsPath))
	{
		delete pDataSocket;

		return SendStatus (550, "Invalid path.");
	}

	DIR Dir;
	FILINFO FileInfo;
	FRESULT Result = f_findfirst (&Dir, &FileInfo, FatFsPath, "*");

	while (bOK && Result == FR_OK && FileInfo.fname[0] != '\0')
	{
		const char *pName = FileInfo.fname;

		if (!IsHiddenName (pName))
		{
			char Timestamp[24];
			FormatUnixTimestamp (FileInfo.fdate, FileInfo.ftime,
					     Timestamp, sizeof Timestamp);

			// UNIX "ls -l" format (matches "SYST: UNIX Type: L8")
			CString Line;
			Line.Format ("%s %3u %-4s %-4s %10u %s %s\r\n",
				     (FileInfo.fattrib & AM_DIR) != 0
					? "drwxr-xr-x" : "-rw-r--r--",
				     1, "ftp", "ftp",
				     (unsigned) FileInfo.fsize,
				     Timestamp, pName);

			if (pDataSocket->Send ((const char *) Line, Line.GetLength (), 0) < 0)
			{
				bOK = FALSE;
			}
		}

		Result = f_findnext (&Dir, &FileInfo);

		CScheduler::Get ()->Yield ();
	}

	f_closedir (&Dir);
	delete pDataSocket;

	return SendStatus (bOK ? 226 : 426,
			   bOK ? "Transfer complete." : "Transfer aborted.");
}

boolean CFTPWorker::ListFileNames (const char *pArgs)
{
	if (!CheckLoggedIn ())
	{
		return FALSE;
	}

	if (!SendStatus (150, "Opening data connection."))
	{
		return FALSE;
	}

	CSocket *pDataSocket = OpenDataConnection ();
	if (pDataSocket == 0)
	{
		return TRUE;
	}

	boolean bOK = TRUE;

	char FatFsPath[CFTPPath::MaxPathLength + 8];
	if (!CFTPPath::ToFatFs ((const char *) m_CurrentPath, FatFsPath, sizeof FatFsPath))
	{
		delete pDataSocket;

		return SendStatus (550, "Invalid path.");
	}

	DIR Dir;
	FILINFO FileInfo;
	FRESULT Result = f_findfirst (&Dir, &FileInfo, FatFsPath, "*");

	while (bOK && Result == FR_OK && FileInfo.fname[0] != '\0')
	{
		const char *pName = FileInfo.fname;

		if (!IsHiddenName (pName))
		{
			CString Line;
			Line.Format ("%s\r\n", pName);

			if (pDataSocket->Send ((const char *) Line, Line.GetLength (), 0) < 0)
			{
				bOK = FALSE;
			}
		}

		Result = f_findnext (&Dir, &FileInfo);

		CScheduler::Get ()->Yield ();
	}

	f_closedir (&Dir);
	delete pDataSocket;

	return SendStatus (bOK ? 226 : 426,
			   bOK ? "Transfer complete." : "Transfer aborted.");
}




