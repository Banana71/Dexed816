//
// dexnetconfig.cpp
//
// Dexed816 - network and FTP settings from SD:/minidexed.ini (read only)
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
#include "dexnetconfig.h"

#include <circle/util.h>

const char *const CDexNetConfig::ConfigFile = "SD:/minidexed.ini";
const char *const CDexNetConfig::SecretFile = "SD:/dexed816.ini";

CDexNetConfig::CDexNetConfig (FATFS *pFileSystem)
:	m_Properties (ConfigFile, pFileSystem),
	m_SecretProperties (SecretFile, pFileSystem),
	m_bNetworkEnabled (FALSE),
	m_bDHCP (TRUE),
	m_bFTPEnabled (FALSE),
	m_bMDNSEnabled (FALSE),
	m_bDebugEnabled (FALSE),
	m_bSecretFileLoaded (FALSE),
	m_NetworkType ("wlan"),
	m_Hostname ("dexed816"),
	m_FTPUsername (""),
	m_FTPPassword (""),
	m_bHasIP (FALSE),
	m_bHasNetMask (FALSE),
	m_bHasGateway (FALSE),
	m_bHasDNS (FALSE)
{
	memset (m_IPAddress, 0, sizeof m_IPAddress);
	memset (m_NetMask, 0, sizeof m_NetMask);
	memset (m_DefaultGateway, 0, sizeof m_DefaultGateway);
	memset (m_DNSServer, 0, sizeof m_DNSServer);
}

boolean CDexNetConfig::Load (void)
{
	if (!m_Properties.Load ())
	{
		return FALSE;			// keep the defaults (network disabled)
	}

	m_bNetworkEnabled = m_Properties.GetNumber ("NetworkEnabled", 0) != 0;
	m_bDHCP		   = m_Properties.GetNumber ("NetworkDHCP", 1) != 0;
	m_bFTPEnabled	   = m_Properties.GetNumber ("NetworkFTPEnabled", 0) != 0;
	m_bMDNSEnabled	   = m_Properties.GetNumber ("NetworkMDNSEnabled", 0) != 0;
	m_bDebugEnabled	   = m_Properties.GetNumber ("NetworkDebug", 0) != 0;

	m_NetworkType	   = m_Properties.GetString ("NetworkType", "wlan");
	m_Hostname	   = m_Properties.GetString ("NetworkHostname", "dexed816");

	// Credentials are only kept in memory, they are never logged or displayed
	m_FTPUsername	   = m_Properties.GetString ("FTPUsername", "");
	m_FTPPassword	   = m_Properties.GetString ("FTPPassword", "");

	// Optional separate secret file SD:/dexed816.ini. If it provides the FTP
	// credentials, minidexed.ini contains no secrets and may be accessed via FTP.
	if (m_SecretProperties.Load ())
	{
		const char *pUser = m_SecretProperties.GetString ("FTPUsername", "");
		const char *pPass = m_SecretProperties.GetString ("FTPPassword", "");

		if (   pUser != 0 && pPass != 0
		    && strlen (pUser) > 0 && strlen (pPass) > 0)
		{
			m_FTPUsername = pUser;
			m_FTPPassword = pPass;
			m_bSecretFileLoaded = TRUE;
		}
	}

	m_bHasIP       = ReadIPAddress ("NetworkIPAddress", m_IPAddress);
	m_bHasNetMask  = ReadIPAddress ("NetworkSubnetMask", m_NetMask);
	m_bHasGateway  = ReadIPAddress ("NetworkDefaultGateway", m_DefaultGateway);
	m_bHasDNS      = ReadIPAddress ("NetworkDNSServer", m_DNSServer);

	return TRUE;
}

boolean CDexNetConfig::ReadIPAddress (const char *pName, u8 *pAddress)
{
	const u8 *pIP = m_Properties.GetIPAddress (pName);
	if (pIP == 0)
	{
		return FALSE;
	}

	memcpy (pAddress, pIP, 4);

	return TRUE;
}
