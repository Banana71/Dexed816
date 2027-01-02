//
// ftpconfig.h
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
#ifndef _config_ftpconfig_h
#define _config_ftpconfig_h

#include <circle/string.h>
#include <circle/types.h>
#include <fatfs/ff.h>
#include <Properties/propertiesfatfsfile.h>

/// \class CFtpConfig
/// \brief FTP server settings from the user maintained file SD:/ftp.ini
///
/// The file contains FTP settings only (server on/off, mDNS announcement and
/// the login credentials). It is only read, never written back.
/// If SD:/ftp.ini does not provide both credentials, the (deprecated)
/// credential entries in SD:/hardware.ini are used instead. In that case
/// hardware.ini must be protected against FTP downloads (see kernel.cpp).
class CFtpConfig
{
public:
	static const char *const ConfigFile;		///< "SD:/ftp.ini"
	static const char *const CredentialsFile;	///< "SD:/hardware.ini"

public:
	/// \param pFileSystem Mounted FatFs file system (volume "SD")
	explicit CFtpConfig (FATFS *pFileSystem);

	/// \brief Read the configuration file
	/// \return Configuration file SD:/ftp.ini was found and loaded?
	/// \note If the file is missing, FTP stays disabled.
	boolean Load (void);

	boolean IsFTPEnabled (void) const	{ return m_bFTPEnabled; }
	/// \return Announce the FTP service via mDNS as "_ftp._tcp"?
	boolean IsMDNSEnabled (void) const	{ return m_bMDNSEnabled; }

	/// \note The credentials are only kept in memory, they are never logged
	///	   or shown on the display.
	const char *GetFTPUsername (void) const	{ return (const char *) m_FTPUsername; }
	const char *GetFTPPassword (void) const	{ return (const char *) m_FTPPassword; }

	/// \return Are user name and password both not empty?
	boolean HasCredentials (void) const;

	/// \return Were the credentials read from SD:/hardware.ini?
	boolean IsCredentialsFromHardware (void) const { return m_bCredentialsFromHardware; }

private:
	CPropertiesFatFsFile m_Properties;
	CPropertiesFatFsFile m_HardwareProperties;	// fallback for the credentials only

	boolean m_bFTPEnabled;
	boolean m_bMDNSEnabled;
	boolean m_bCredentialsFromHardware;

	CString m_FTPUsername;
	CString m_FTPPassword;
};

#endif
