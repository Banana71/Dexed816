//
// ftppath.cpp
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
#include "ftppath.h"

#include <circle/util.h>

// Files, which contain credentials and must not be downloaded via FTP
static const char *const ProtectedNames[] =
{
	"wpa_supplicant.conf",		// WLAN passphrase
	"ftp.ini",			// FTP credentials (separate secret file)
	"dexed816.ini",			// legacy name of the FTP credentials file
	"minidexed.ini",		// legacy name, may still contain credentials
};

// hardware.ini contains the FTP credentials only, if no separate ftp.ini provides them
static boolean s_bHardwareProtected = TRUE;

// Suffix of temporary files, which are created while a file is uploaded
static const char UploadTempSuffix[] = ".dxpart";

void CFTPPath::SetHardwareProtected (boolean bProtected)
{
	s_bHardwareProtected = bProtected;
}

boolean CFTPPath::Normalize (const CString &rCurrent, const char *pInput,
			     char *pOut, size_t nOutSize)
{
	if (pInput == 0 || pOut == 0)
	{
		return FALSE;
	}

	char Work[MaxPathLength + 1];
	size_t nWorkLen = 0;
	Work[0] = '\0';

	// relative paths start at the current directory
	if (*pInput != '/')
	{
		const char *pCur = (const char *) rCurrent;
		if (pCur == 0 || *pCur != '/')
		{
			return FALSE;
		}

		nWorkLen = strlen (pCur);
		if (nWorkLen == 0 || nWorkLen > MaxPathLength)
		{
			return FALSE;
		}

		memcpy (Work, pCur, nWorkLen);
		Work[nWorkLen] = '\0';

		while (nWorkLen > 1 && Work[nWorkLen-1] == '/')
		{
			Work[--nWorkLen] = '\0';
		}
	}

	const char *pIn = pInput;

	while (*pIn != '\0')
	{
		while (*pIn == '/')
		{
			++pIn;
		}

		if (*pIn == '\0')
		{
			break;
		}

		const char *pSegment = pIn;
		while (*pIn != '\0' && *pIn != '/')
		{
			++pIn;
		}
		size_t nSegmentLen = pIn - pSegment;

		if (nSegmentLen == 1 && pSegment[0] == '.')
		{
			continue;			// current directory
		}

		if (nSegmentLen == 2 && pSegment[0] == '.' && pSegment[1] == '.')
		{
			// go one directory up, but never above the SD card root
			while (nWorkLen > 0 && Work[nWorkLen-1] != '/')
			{
				--nWorkLen;
			}
			if (nWorkLen > 0)
			{
				--nWorkLen;
			}
			Work[nWorkLen] = '\0';
			continue;
		}

		if (nSegmentLen > MaxNameLength)
		{
			return FALSE;
		}

		for (size_t i = 0; i < nSegmentLen; i++)
		{
			u8 uchChar = (u8) pSegment[i];

			if (   uchChar < 0x20
			    || uchChar == 0x7F
			    || uchChar == ':'
			    || uchChar == '\\')
			{
				return FALSE;		// no drive letters, no separator tricks
			}
		}

		if (nWorkLen + 1 + nSegmentLen > MaxPathLength)
		{
			return FALSE;
		}

		Work[nWorkLen++] = '/';
		memcpy (Work + nWorkLen, pSegment, nSegmentLen);
		nWorkLen += nSegmentLen;
		Work[nWorkLen] = '\0';
	}

	if (nWorkLen == 0)
	{
		if (nOutSize < 2)
		{
			return FALSE;
		}

		strcpy (pOut, "/");

		return TRUE;
	}

	if (nWorkLen + 1 > nOutSize)
	{
		return FALSE;
	}

	memcpy (pOut, Work, nWorkLen + 1);

	return TRUE;
}

boolean CFTPPath::ToFatFs (const char *pFTPPath, char *pOut, size_t nOutSize)
{
	if (   pFTPPath == 0
	    || pOut == 0
	    || pFTPPath[0] != '/')
	{
		return FALSE;
	}

	size_t nLength = strlen (pFTPPath);
	if (nLength + 1 + 3 > nOutSize)		// + '\0' + "SD:"
	{
		return FALSE;
	}

	strcpy (pOut, "SD:");
	strcpy (pOut + 3, pFTPPath);

	return TRUE;
}

boolean CFTPPath::IsProtected (const char *pFTPPath)
{
	if (pFTPPath == 0)
	{
		return FALSE;
	}

	// file name is the part after the last slash
	const char *pName = pFTPPath;
	for (const char *p = pFTPPath; *p != '\0'; p++)
	{
		if (*p == '/')
		{
			pName = p + 1;
		}
	}

	for (unsigned i = 0; i < sizeof ProtectedNames / sizeof ProtectedNames[0]; i++)
	{
		if (strcasecmp (pName, ProtectedNames[i]) == 0)
		{
			return TRUE;
		}
	}

	// hardware.ini is only protected, if it contains the FTP credentials
	// (no separate ftp.ini with credentials)
	if (   s_bHardwareProtected
	    && strcasecmp (pName, "hardware.ini") == 0)
	{
		return TRUE;
	}

	return FALSE;
}

boolean CFTPPath::IsUploadTempName (const char *pName)
{
	if (pName == 0)
	{
		return FALSE;
	}

	size_t nLength = strlen (pName);
	size_t nSuffix = sizeof UploadTempSuffix - 1;

	if (nLength <= nSuffix)
	{
		return FALSE;
	}

	return strcasecmp (pName + nLength - nSuffix, UploadTempSuffix) == 0;
}
