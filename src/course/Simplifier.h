/*!
    @file           Simplifier.h

    @brief          Import of an own MIDI file and automatic simplification to the student's level
                    (docs/leerschema.md, chapter "Eigen MIDI-bestanden inlezen en aanpassen aan je niveau").

    Steps, in the order of the document: choose the melody and split the hands, transpose to the key that
    fits the known notes best, move notes outside the range, simplify the rhythm, reduce chords, check the
    hand position (jumps), add fingerings, take a part of the piece, and finally check that everything lies
    inside the profile. The original file is never changed. Nothing is sent anywhere.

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

#ifndef SIMPLIFIER_H
#define SIMPLIFIER_H

#include <QList>
#include <QSet>
#include <QString>

#include "Curriculum.h"
#include "SmfReader.h"

namespace pbcourse {

/// What the student can play: known notes per hand, range, biggest jump, whether both hands may play.
struct LevelProfile
{
    QSet<int> knownRight, knownLeft;
    int rightLow = 60, rightHigh = 72, leftLow = 48, leftHigh = 60;
    int maxJump = 9;              ///< semitones between two notes of one hand
    bool bothHands = false;
    bool chromatic = false;       ///< all notes inside the range are allowed (scales and keys, level 41 and up)

    /// Profile of a level: all notes of the levels up to and including `levelId`.
    static LevelProfile forLevel(const Curriculum& curriculum, const QString& levelId);
    /// The white keys between two notes (for a profile typed in by hand: "I only know the white keys").
    static LevelProfile whiteKeys(int low, int high, bool leftHand);
    bool allowsRight(int pitch) const { return knownRight.contains(pitch) || (chromatic && pitch >= rightLow && pitch <= rightHigh); }
    bool allowsLeft(int pitch) const { return knownLeft.contains(pitch) || (chromatic && pitch >= leftLow && pitch <= leftHigh); }
};

/// The slider "Moeilijkheid": from very easy to almost the original.
enum class Difficulty { Basic, Easy, Medium, NearOriginal };

struct SimplifyOptions
{
    Difficulty difficulty = Difficulty::Easy;
    int splitPoint = 60;          ///< single-track files: notes below are the left hand
    int startBar = 0;             ///< 0-based bar to start from
    int bars = 0;                 ///< number of bars to take; 0 = all
    bool leftHand = true;         ///< leave the left hand out (right hand only)
};

struct SimplifiedNote
{
    double start = 0;             ///< in quarter notes
    double length = 0;
    int pitch = 0;
    int finger = 0;
    bool challenge = false;       ///< outside the profile, kept because the student asked for "almost original"
};

struct ChangeReport
{
    int transposed = 0;           ///< semitones
    int notesMoved = 0;           ///< notes that got another pitch (octave or nearest known note)
    int notesDropped = 0;
    int chordsReduced = 0;
    int rhythmChanged = 0;
    int jumpsFixed = 0;
    int challengeNotes = 0;
    int originalNotes = 0;
    int resultNotes = 0;
    QString summary() const;      ///< e.g. "12 notes moved, 4 chords made simpler, ..."
};

struct SimplifyResult
{
    QList<SimplifiedNote> right, left;
    ChangeReport report;
    double bpm = 100;
    int beatsPerBar = 4;
    int beatUnit = 4;
    bool ok = false;
    QString error;

    /// Standard MIDI file with one track per hand (channel 0 and 1).
    QByteArray toMidi() const;
    /// Fingering sidecar in the format of content/annotaties (notes per hand in playing order).
    QByteArray toAnnotationJson(const QString& title) const;
    /// True if every note lies inside the profile (or is marked as a challenge).
    bool withinProfile(const LevelProfile& profile) const;
};

/// A short description of a file before simplifying: notes, hands, range, unknown notes.
struct Analysis
{
    int notes = 0;
    int tracks = 0;
    int low = 0, high = 0;
    double bars = 0;
    double bpm = 0;
    int beatsPerBar = 4;
    int unknownForProfile = 0;    ///< notes the student does not know yet (after the best transposition)
    int bestTransposition = 0;
};

Analysis analyze(const MidiSong& song, const LevelProfile& profile, int splitPoint = 60);

/// Splits a song in right and left hand (document: per track if there are two, otherwise at a split point).
void splitHands(const MidiSong& song, int splitPoint, QList<SimplifiedNote>* right, QList<SimplifiedNote>* left);

/// Fingering for one melodic line by dynamic programming. Chords are given as notes with the same start.
/// `rightHand` mirrors the rules for the left hand. Fills `finger` of every note (1 to 5).
void assignFingering(QList<SimplifiedNote>* line, bool rightHand);

SimplifyResult simplify(const MidiSong& song, const LevelProfile& profile, const SimplifyOptions& options);

} // namespace pbcourse

#endif // SIMPLIFIER_H
