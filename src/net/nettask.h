//
// nettask.h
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
#ifndef _net_nettask_h
#define _net_nettask_h

#include <circle/sched/task.h>
#include <circle/types.h>

class CHardwareConfig;
class CFtpConfig;
class CNetManager;
class CFTPServer;
class CmDNSPublisher;
class CStatusDisplay;

/// \class CNetworkTask
/// \brief Brings up the network after the audio has been started and reports
///	   the network state on the status display and in the system log.
///	   Never blocks the audio path (yields).
class CNetworkTask : public CTask
{
public:
	/// \param pStatus Status display or 0, if the display is used by another
	///		  component (the network state is always written to the log)
	CNetworkTask (CHardwareConfig *pConfig, CFtpConfig *pFTPConfig,
		      CStatusDisplay *pStatus);
	~CNetworkTask (void);

	void Run (void) override;

	boolean IsNetworkUp (void) const	{ return m_bUp; }

private:
	void ShowIP (const char *pIPAddress, const char *pLine2);
	void ShowState (const char *pLine1, const char *pLine2);
	boolean StartFTPServer (const char *pIPAddress);

private:
	CHardwareConfig	 *m_pConfig;
	CFtpConfig	 *m_pFTPConfig;
	CStatusDisplay	 *m_pStatus;
	CNetManager	 *m_pNet;
	CFTPServer	 *m_pFTPServer;
	CmDNSPublisher	 *m_pMDNS;
	boolean		  m_bUp;
	boolean		  m_bFTPStarted;
	char		  m_LastIP[16];
};

#endif
