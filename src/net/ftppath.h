//
// ftppath.h
//
// Dexed816 - path normalisation and validation for the FTP server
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
#ifndef _net_ftppath_h
#define _net_ftppath_h

#include <circle/string.h>
#include <circle/types.h>

/// \class CFTPPath
/// \brief FTP paths are always absolute and normalised (e.g. "/dir/file.txt") and
///	   are mapped to the FatFs volume "SD:" only
class CFTPPath
{
public:
	static const unsigned MaxPathLength = 255;	///< maximum length of a FTP path
	static const unsigned MaxNameLength = 255;	///< maximum length of a name (FF_MAX_LFN)

public:
	/// \brief Protection of hardware.ini (enabled by default)
	/// \param bProtected FALSE, if the FTP credentials are stored in the
	///	  separate file ftp.ini, so hardware.ini contains no secrets
	static void SetHardwareProtected (boolean bProtected);
	/// \brief Normalise a path from a FTP command
	/// \param rCurrent Current FTP directory (must be normalised, e.g. "/" or "/dir")
	/// \param pInput Path from the FTP command (absolute or relative to rCurrent)
	/// \param pOut Receives the normalised absolute path (e.g. "/dir/file.txt")
	/// \param nOutSize Size of the output buffer (at least MaxPathLength + 1)
	/// \return Path is valid?
	/// \note ".." is resolved but can never leave the SD card root. Names with ':', '\'
	///	   or control characters and over-long names are rejected.
	static boolean Normalize (const CString &rCurrent, const char *pInput,
				  char *pOut, size_t nOutSize);

	/// \brief Convert a normalised FTP path into a FatFs path on the SD card
	/// \param pFTPPath Normalised FTP path (e.g. "/dir/file.txt")
	/// \param pOut Receives the FatFs path (e.g. "SD:/dir/file.txt")
	/// \param nOutSize Size of the output buffer (at least MaxPathLength + 4)
	/// \return Conversion was successful?
	static boolean ToFatFs (const char *pFTPPath, char *pOut, size_t nOutSize);

	/// \brief Is this file protected against download?
	/// \note wpa_supplicant.conf, ftp.ini and the legacy secret file names
	///	   may contain credentials and must not be readable via FTP (in any
	///	   directory). hardware.ini is protected, if it carries the FTP
	///	   credentials itself (see SetHardwareProtected()).
	static boolean IsProtected (const char *pFTPPath);

	/// \brief Is this the name of a temporary upload file?
	static boolean IsUploadTempName (const char *pName);
};

#endif
