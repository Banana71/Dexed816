//
// dexnetconfig.h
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
#ifndef _net_dexnetconfig_h
#define _net_dexnetconfig_h

#include <circle/string.h>
#include <circle/types.h>
#include <fatfs/ff.h>
#include <Properties/propertiesfatfsfile.h>

/// \class CDexNetConfig
/// \brief Reads the network settings from the user maintained file SD:/minidexed.ini
/// \note The file is only read, it is never written back by Dexed816.
class CDexNetConfig
{
public:
	static const char *const ConfigFile;		///< "SD:/minidexed.ini"
	static const char *const SecretFile;		///< "SD:/dexed816.ini" (FTP credentials)

public:
	/// \param pFileSystem Mounted FatFs file system (volume "SD")
	CDexNetConfig (FATFS *pFileSystem);

	/// \brief Read the configuration file
	/// \return Configuration file was found and loaded?
	/// \note If the file is missing, all settings keep their defaults (network off).
	boolean Load (void);

	boolean IsNetworkEnabled (void) const	{ return m_bNetworkEnabled; }
	const char *GetNetworkType (void) const	{ return (const char *) m_NetworkType; }
	boolean IsDHCP (void) const		{ return m_bDHCP; }
	const char *GetHostname (void) const	{ return (const char *) m_Hostname; }

	/// \return Pointer to 4 byte IPv4 address or 0, if not configured
	const u8 *GetIPAddress (void) const	{ return m_bHasIP ? m_IPAddress : 0; }
	const u8 *GetNetMask (void) const	{ return m_bHasNetMask ? m_NetMask : 0; }
	const u8 *GetDefaultGateway (void) const { return m_bHasGateway ? m_DefaultGateway : 0; }
	const u8 *GetDNSServer (void) const	{ return m_bHasDNS ? m_DNSServer : 0; }

	boolean IsFTPEnabled (void) const	{ return m_bFTPEnabled; }
	const char *GetFTPUsername (void) const	{ return (const char *) m_FTPUsername; }
	const char *GetFTPPassword (void) const	{ return (const char *) m_FTPPassword; }
	boolean IsMDNSEnabled (void) const	{ return m_bMDNSEnabled; }
	boolean IsDebugEnabled (void) const	{ return m_bDebugEnabled; }

	/// \return Were the FTP credentials read from the separate file dexed816.ini?
	/// \note If yes, minidexed.ini contains no secrets and may be accessed via FTP.
	boolean IsFTPSecretExternal (void) const { return m_bSecretFileLoaded; }

private:
	boolean ReadIPAddress (const char *pName, u8 *pAddress);

private:
	CPropertiesFatFsFile m_Properties;
	CPropertiesFatFsFile m_SecretProperties;	// optional SD:/dexed816.ini

	boolean m_bNetworkEnabled;
	boolean m_bDHCP;
	boolean m_bFTPEnabled;
	boolean m_bMDNSEnabled;
	boolean m_bDebugEnabled;
	boolean m_bSecretFileLoaded;

	CString m_NetworkType;
	CString m_Hostname;
	CString m_FTPUsername;
	CString m_FTPPassword;

	u8 m_IPAddress[4];
	u8 m_NetMask[4];
	u8 m_DefaultGateway[4];
	u8 m_DNSServer[4];

	boolean m_bHasIP;
	boolean m_bHasNetMask;
	boolean m_bHasGateway;
	boolean m_bHasDNS;
};

#endif
