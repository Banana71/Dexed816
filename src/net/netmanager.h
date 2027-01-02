//
// netmanager.h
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
#ifndef _net_netmanager_h
#define _net_netmanager_h

#include <circle/net/netsubsystem.h>
#include <circle/string.h>
#include <circle/types.h>
#include <wlan/bcm4343.h>
#include <wlan/hostap/wpa_supplicant/wpasupplicant.h>

class CHardwareConfig;

/// \class CNetManager
/// \brief Sets up the network device (WLAN), the network subsystem and the supplicant
class CNetManager
{
public:
	static const char *const FirmwarePath;		///< "SD:/firmware/"
	static const char *const SupplicantFile;	///< "SD:/wpa_supplicant.conf"

public:
	explicit CNetManager (CHardwareConfig *pConfig);
	~CNetManager (void);

	/// \brief Initialise the network device and the network subsystem
	/// \note Blocks while the WLAN firmware is loaded into the chip. Must be
	///	  called from the task context, never from the audio path.
	/// \return Network device and subsystem are initialised?
	boolean Start (void);

	/// \brief Network is up (DHCP bound, if DHCP is used)?
	boolean IsRunning (void) const;

	/// \brief WLAN is associated with an access point?
	boolean IsWLANConnected (void) const;

	/// \brief Current IPv4 address as string ("0.0.0.0", if not available)
	/// \param pBuffer Receives the address string (at least 16 bytes)
	/// \param nSize Size of the buffer
	void GetIPAddressString (char *pBuffer, size_t nSize) const;

	/// \return Network device type, which is used ("wlan" or "ethernet")
	const char *GetNetworkType (void) const;

private:
	CHardwareConfig	*m_pConfig;
	CBcm4343Device	*m_pWLAN;
	CNetSubSystem	*m_pNet;
	CWPASupplicant	*m_pSupplicant;
};

#endif
