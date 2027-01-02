//
// netlogdev.h
//
// Dexed816 - CDevice, which forwards the Circle logger output to SD:/system.log
// Copyright (C) 2027 Peter Berghoff
//
// Circle's logger (and the Plan 9 print() of the WLAN driver) reports errors
// like "wlan: ether4330: no response to sdio access" or assertion failures.
// This device makes them visible in the system log.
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
#ifndef _net_netlogdev_h
#define _net_netlogdev_h

#include <circle/device.h>
#include <circle/types.h>

/// \class CNetLogDevice
/// \brief Logger target, which appends each line to SD:/system.log
class CNetLogDevice : public CDevice
{
public:
	static const unsigned MaxLineLength = 200;

public:
	CNetLogDevice (void);
	~CNetLogDevice (void);

	/// \brief Accept a text block from the logger and write complete lines
	int Write (const void *pBuffer, size_t nCount) override;

private:
	void FlushLine (void);

private:
	char	m_Line[MaxLineLength + 1];
	size_t	m_nLength;
};

#endif
