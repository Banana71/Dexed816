//
// ftpconfig.cpp
//
// Dexed816 - FTP configuration from SD:/ftp.ini (read only)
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
#include "ftpconfig.h"

#include <circle/util.h>

const char *const CFtpConfig::ConfigFile	 = "SD:/ftp.ini";
const char *const CFtpConfig::CredentialsFile	 = "SD:/hardware.ini";

CFtpConfig::CFtpConfig (FATFS *pFileSystem)
:	m_Properties (ConfigFile, pFileSystem),
	m_HardwareProperties (CredentialsFile, pFileSystem),
	m_bFTPEnabled (FALSE),
	m_bMDNSEnabled (FALSE),
	m_bCredentialsFromHardware (FALSE),
	m_FTPUsername (""),
	m_FTPPassword ("")
{
}

boolean CFtpConfig::Load (void)
{
	boolean bLoaded = m_Properties.Load ();

	if (bLoaded)
	{
		m_bFTPEnabled  = m_Properties.GetNumber ("NetworkFTPEnabled", 0) != 0;
		m_bMDNSEnabled = m_Properties.GetNumber ("NetworkMDNSEnabled", 0) != 0;

		// credentials are only kept in memory
		m_FTPUsername = m_Properties.GetString ("FTPUsername", "");
		m_FTPPassword = m_Properties.GetString ("FTPPassword", "");
	}

	// Deprecated fallback for the credentials: SD:/hardware.ini. It is only
	// used, if SD:/ftp.ini does not provide both values. hardware.ini is then
	// protected against FTP downloads (see kernel.cpp).
	if (!HasCredentials () && m_HardwareProperties.Load ())
	{
		const char *pUser = m_HardwareProperties.GetString ("FTPUsername", "");
		const char *pPass = m_HardwareProperties.GetString ("FTPPassword", "");

		if (   pUser != 0 && pPass != 0
		    && strlen (pUser) > 0 && strlen (pPass) > 0)
		{
			m_FTPUsername = pUser;
			m_FTPPassword = pPass;
			m_bCredentialsFromHardware = TRUE;
		}
	}

	return bLoaded;
}

boolean CFtpConfig::HasCredentials (void) const
{
	const char *pUser = (const char *) m_FTPUsername;
	const char *pPass = (const char *) m_FTPPassword;

	return    pUser != 0 && pPass != 0
	       && strlen (pUser) > 0 && strlen (pPass) > 0;
}
