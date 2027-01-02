//
// netmanager.cpp
//
// Dexed816 - WLAN / network bring-up on top of Circle's network subsystem
// Copyright (C) 2027 Peter Berghoff
//
// The initialisation order follows the Circle sample addon/wlan/sample/hello_wlan
// (Circle - A C++ bare metal environment for Raspberry Pi, R. Stange).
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
#include "netmanager.h"
#include "../config/hardwareconfig.h"

#include <circle/util.h>

const char *const CNetManager::FirmwarePath   = "SD:/firmware/";
const char *const CNetManager::SupplicantFile = "SD:/wpa_supplicant.conf";

CNetManager::CNetManager (CHardwareConfig *pConfig)
:	m_pConfig (pConfig),
	m_pWLAN (0),
	m_pNet (0),
	m_pSupplicant (0)
{
}

CNetManager::~CNetManager (void)
{
	delete m_pSupplicant;
	m_pSupplicant = 0;

	delete m_pNet;
	m_pNet = 0;

	delete m_pWLAN;
	m_pWLAN = 0;
}

boolean CNetManager::Start (void)
{
	if (m_pConfig == 0 || !m_pConfig->IsNetworkEnabled ())
	{
		return FALSE;
	}

	// Ethernet is prepared in the configuration, but only the on-board WLAN
	// of the Raspberry Pi 3 is implemented and tested in this phase.
	if (strcmp (m_pConfig->GetNetworkType (), "wlan") != 0)
	{
		return FALSE;
	}

	// WLAN device (loads the firmware from SD:/firmware/ into the chip)
	m_pWLAN = new CBcm4343Device (FirmwarePath);
	if (m_pWLAN == 0)
	{
		return FALSE;
	}

	if (!m_pWLAN->Initialize ())
	{
		delete m_pWLAN;
		m_pWLAN = 0;

		return FALSE;
	}

	// Network subsystem (DHCP, if no static address is given)
	if (m_pConfig->IsDHCP () || m_pConfig->GetIPAddress () == 0)
	{
		m_pNet = new CNetSubSystem (0, 0, 0, 0,
					    m_pConfig->GetHostname (),
					    NetDeviceTypeWLAN);
	}
	else
	{
		m_pNet = new CNetSubSystem (m_pConfig->GetIPAddress (),
					    m_pConfig->GetNetMask (),
					    m_pConfig->GetDefaultGateway (),
					    m_pConfig->GetDNSServer (),
					    m_pConfig->GetHostname (),
					    NetDeviceTypeWLAN);
	}

	if (m_pNet == 0)
	{
		return FALSE;
	}

	if (!m_pNet->Initialize (FALSE))	// do not wait for activation here
	{
		delete m_pNet;
		m_pNet = 0;

		return FALSE;
	}

	// WPA supplicant (reads SD:/wpa_supplicant.conf)
	m_pSupplicant = new CWPASupplicant (SupplicantFile);
	if (m_pSupplicant == 0)
	{
		return FALSE;
	}

	if (!m_pSupplicant->Initialize ())
	{
		delete m_pSupplicant;
		m_pSupplicant = 0;

		return FALSE;
	}

	return TRUE;
}

boolean CNetManager::IsRunning (void) const
{
	return    m_pNet != 0
	       && m_pNet->IsRunning ();
}

boolean CNetManager::IsWLANConnected (void) const
{
	return    m_pSupplicant != 0
	       && CWPASupplicant::IsConnected ();
}

void CNetManager::GetIPAddressString (char *pBuffer, size_t nSize) const
{
	if (pBuffer == 0 || nSize == 0)
	{
		return;
	}

	strcpy (pBuffer, "0.0.0.0");

	if (m_pNet == 0)
	{
		return;
	}

	u8 IPAddress[4];
	m_pNet->GetConfig ()->GetIPAddress ()->CopyTo (IPAddress);

	CString String;
	String.Format ("%u.%u.%u.%u", IPAddress[0], IPAddress[1], IPAddress[2], IPAddress[3]);

	if (String.GetLength () < nSize)
	{
		strcpy (pBuffer, (const char *) String);
	}
}

const char *CNetManager::GetNetworkType (void) const
{
	return m_pConfig != 0 ? m_pConfig->GetNetworkType () : "wlan";
}
