/*!
    @file           KeyLightPlanner.h

    @brief          Decides which keyboard lights to switch on and off (per hand), without any MIDI or GUI.

    Part of the PianoBooster learning route (see docs/leerschema.md, chapter
    "Lichtgevende toetsen"). Kept free of Qt and of the conductor so that it can be
    unit tested with plain data (tests/tst_keylightplanner.cpp).

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application

    PianoBooster is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    PianoBooster is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with PianoBooster.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef KEYLIGHTPLANNER_H
#define KEYLIGHTPLANNER_H

#include <algorithm>
#include <vector>

namespace pbcourse {

/// The hand a note belongs to (or, for the active hand, which hands are selected).
enum class LightHand { Both, Right, Left };

struct LightNote
{
    int pitch;       ///< MIDI note number
    LightHand hand;  ///< Right or Left (Both is treated as "unknown": lit only if all hands are active)
};

struct LightChange
{
    std::vector<int> off;  ///< notes whose light must be switched off
    std::vector<int> on;   ///< notes whose light must be switched on
    bool empty() const { return off.empty() && on.empty(); }
};

/// Keeps a list of the lights that are currently on, so that exactly those notes are
/// switched off again and no light stays on after a hand change, stop or loop.
class KeyLightPlanner
{
public:
    void setActiveHand(LightHand hand) { m_hand = hand; }
    LightHand activeHand() const { return m_hand; }

    /// True if a note of `hand` should light up for the selected hand(s).
    bool wants(LightHand hand) const
    {
        if (m_hand == LightHand::Both)
            return true;
        return hand == m_hand;
    }

    /// Show the lights for `wanted`: only notes of the active hand, no duplicates.
    /// Lights that stay on are not touched; lights that are no longer wanted go off.
    LightChange show(const std::vector<LightNote>& wanted)
    {
        std::vector<int> target;
        for (const LightNote& n : wanted) {
            if (!wants(n.hand))
                continue;
            if (std::find(target.begin(), target.end(), n.pitch) == target.end())
                target.push_back(n.pitch);
        }
        LightChange change;
        for (int p : m_lit)
            if (std::find(target.begin(), target.end(), p) == target.end())
                change.off.push_back(p);
        for (int p : target)
            if (std::find(m_lit.begin(), m_lit.end(), p) == m_lit.end())
                change.on.push_back(p);
        m_lit = target;
        return change;
    }

    /// Switch everything off (stop, pause, loop, end of exercise, device change, exit).
    LightChange clear()
    {
        LightChange change;
        change.off = m_lit;
        m_lit.clear();
        return change;
    }

    const std::vector<int>& lit() const { return m_lit; }
    bool anyLit() const { return !m_lit.empty(); }

private:
    LightHand m_hand = LightHand::Both;
    std::vector<int> m_lit;
};

} // namespace pbcourse

#endif // KEYLIGHTPLANNER_H
