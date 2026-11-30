/*!
    @file           Duo.h

    @brief          Playing together (docs/leerschema.md, chapter "Duo en split in elke speeloptie"): which player
                    a played note belongs to, when the piece may go on, the "together in time" score, and the rule
                    that duo exercises never give level stars.

    This is the rules part only. The playback engine (CConductor) still has one pianist; connecting two
    players to the engine is the next step (see docs/IMPLEMENTATIE.md). Everything here is plain C++ so that
    it can be tested without hardware.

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

#ifndef DUO_H
#define DUO_H

#include <QJsonObject>
#include <QList>
#include <QString>
#include <vector>

namespace pbcourse {

enum class PlayMode { Solo, SplitOneKeyboard, TwoKeyboards };
enum class PlayerRole { RightHand, LeftHand, BothHands, Melody, Accompaniment };
/// What happens when one player is slower: wait for both, each player waits for their own part, or keep going.
enum class WaitPolicy { OnBoth, OnOwn, KeepGoing };

/// General MIDI programs offered in the "Who plays what?" screen.
struct Instrument { const char* id; int program; bool percussion; };
const std::vector<Instrument>& instruments();
int instrumentProgram(const QString& id);

struct PlayerSetup
{
    int profileId = 0;
    PlayerRole role = PlayerRole::RightHand;
    QString instrument = QStringLiteral("piano");
    QString device;                 ///< MIDI input device name (two keyboards); empty = the shared keyboard
    int channel = 0;                ///< MIDI output channel of this player (percussion always uses 9)
    QString color;                  ///< "#rrggbb"
    int helpLevel = 2;
};

struct DuoSetup
{
    PlayMode mode = PlayMode::Solo;
    int splitPoint = 60;            ///< middle C: notes below belong to the left player
    WaitPolicy wait = WaitPolicy::OnBoth;
    QList<PlayerSetup> players;     ///< 1 for solo, 2 otherwise

    QJsonObject toJson() const;
    static DuoSetup fromJson(const QJsonObject& o);
    /// A sensible start: Lotte (right hand, melody) and a parent (left hand, accompaniment).
    static DuoSetup defaultFor(PlayMode mode, int profileA, int profileB);
};

/// Index of the player that a played note belongs to; -1 if nobody plays this note (wrong device).
int routeNote(const DuoSetup& setup, int midiNote, const QString& device = QString());

/// May the piece go on? `ready[i]` is true when player i has played the notes that are due.
bool mayAdvance(WaitPolicy policy, const std::vector<bool>& ready, int player = -1);

/// "Together in time": notes that must sound together may be at most `toleranceMs` apart (document: 60 ms).
/// `a` and `b` are the times (ms) at which the two players played the same expected moment; missing = -1.
double togetherScore(const std::vector<double>& a, const std::vector<double>& b, double toleranceMs = 60.0);

/// Duo exercises never give stars for a level: only solo exercises count (document, decision 1).
bool countsForLevelStars(PlayMode mode);

/// Output channels: every player gets an own channel so that two instruments can sound at once; drums use 9.
std::vector<int> assignChannels(const QList<PlayerSetup>& players);

QString roleToString(PlayerRole r);
PlayerRole roleFromString(const QString& s);

} // namespace pbcourse

#endif // DUO_H
