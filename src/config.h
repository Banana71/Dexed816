//
// config.h
//
// Dexed816 - I2S audio test (PCM5102) configuration
//
// Derived from the Circle sample sample/34-sounddevices/config.h
// (Circle - A C++ bare metal environment for Raspberry Pi,
//  Copyright (C) 2017-2026  R. Stange <rsta2@gmx.net>).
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
#ifndef _config_h
#define _config_h

#define SAMPLE_RATE		48000			// overall system clock (Hz)

#define WRITE_CHANNELS		2			// 2: stereo (both channels identical)

#define VOLUME			0.2f			// [0.0, 1.0] -> about 20 % output level

#define QUEUE_SIZE_MSECS	1000			// size of the sound queue in milliseconds (max. of Circle API)
#define REFILL_MSECS		20			// refill the sound queue every 20 ms
#define CHUNK_SIZE		(384 * 20)		// I2S DMA chunk size in 32-bit words (80 ms)

#define TONE_FREQUENCY		440.0f			// test tone in Hz (concert A)
#define TONE_FRAMES		SAMPLE_RATE		// 1 second tone
#define TONE_PAUSE_FRAMES	SAMPLE_RATE		// 1 second pause
#define FADE_FRAMES		(SAMPLE_RATE / 100)	// 10 ms fade in / out to avoid clicks

#endif
