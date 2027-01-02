//
// inputevent.h
//
// Dexed816 - generic hardware input events (application independent)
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
#ifndef _input_inputevent_h
#define _input_inputevent_h

/// \enum TInputEvent
/// \brief Events, which the hardware input layer provides
///
/// The input layer does not know anything about the meaning of these events.
/// The application decides, what a rotation, a shortcut or a button gesture
/// does.
enum class TInputEvent
{
	None = 0,

	RotateLeft,		///< encoder rotated one step to the left
	RotateRight,		///< encoder rotated one step to the right

	ShortcutLeft,		///< button held while rotating to the left
	ShortcutRight,		///< button held while rotating to the right

	Press,			///< button pressed (debounced)
	Release,		///< button released (debounced)

	Click,			///< short press (released before the long press time)
	LongPress,		///< button held longer than the long press time
	DoubleClick,		///< two short presses within the double click time
};

#endif
