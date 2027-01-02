//
// netlog.h
//
// Dexed816 - tiny append-only log file on the SD card (diagnostics)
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
#ifndef _net_netlog_h
#define _net_netlog_h

#include <circle/types.h>
#include <fatfs/ff.h>

/// \class CNetLog
/// \brief Appends short diagnostic lines to SD:/system.log
class CNetLog
{
public:
	static const char *const FileName;	///< "SD:/system.log"

public:
	/// \param pFileSystem Mounted FatFs file system (volume "SD")
	/// \param bEnabled Logging of the (verbose) FTP dialogue is enabled?
	static void Initialize (FATFS *pFileSystem, boolean bEnabled);

	/// \brief Is the verbose FTP dialogue logged?
	static boolean IsVerboseEnabled (void) { return s_bVerbose; }

	/// \brief Delete the log file (called once at a cold start)
	/// \note So the log contains only the current session.
	static void Reset (void);

	/// \brief Append one line to the log file (if a file system is set)
	static void Write (const char *pFormat, ...);

private:
	static FATFS	*s_pFileSystem;
	static boolean	 s_bVerbose;
};

#endif
