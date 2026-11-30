/*!
    @file           SmfReader.h

    @brief          Reads and writes Standard MIDI Files (type 0 and 1) for the learning route tools
                    (falling bars, import and simplify). MIDI files are untrusted input: the reader never
                    reads past the buffer and reports problems instead of crashing.

    The playback engine keeps using its own parser (CMidiFile); this one gives the tools a plain list of notes.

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

#ifndef SMFREADER_H
#define SMFREADER_H

#include <QByteArray>
#include <QList>
#include <QString>

namespace pbcourse {

struct MidiNote
{
    qint64 start = 0;      ///< in ticks
    qint64 length = 0;     ///< in ticks
    int pitch = 0;
    int velocity = 0;
    int channel = 0;
    int track = 0;         ///< index of the track in the file
    bool operator<(const MidiNote& o) const
    {
        if (start != o.start) return start < o.start;
        if (pitch != o.pitch) return pitch < o.pitch;
        return channel < o.channel;
    }
};

struct TempoChange { qint64 tick; int microsPerQuarter; };
struct TimeSignature { qint64 tick; int numerator; int denominator; };
struct LyricEvent { qint64 tick; QString text; };
struct PedalEvent { qint64 tick; int value; int channel; };

struct MidiSong
{
    int ticksPerQuarter = 480;
    QList<MidiNote> notes;            ///< sorted by start, then pitch
    QList<TempoChange> tempos;
    QList<TimeSignature> timeSignatures;
    QList<LyricEvent> lyrics;
    QList<PedalEvent> pedal;
    int trackCount = 0;

    double startQuarters(const MidiNote& n) const { return double(n.start) / ticksPerQuarter; }
    double lengthQuarters(const MidiNote& n) const { return double(n.length) / ticksPerQuarter; }
    double bpm() const { return tempos.isEmpty() ? 120.0 : 60000000.0 / tempos.first().microsPerQuarter; }
    int beatsPerBar() const { return timeSignatures.isEmpty() ? 4 : timeSignatures.first().numerator; }
    int beatUnit() const { return timeSignatures.isEmpty() ? 4 : timeSignatures.first().denominator; }
    double quartersPerBar() const { return beatsPerBar() * 4.0 / beatUnit(); }
    double totalQuarters() const;
};

/// Parse a MIDI file. On failure returns false and sets `error`; `song` is then empty.
bool readSmf(const QByteArray& data, MidiSong* song, QString* error = nullptr);
bool readSmfFile(const QString& path, MidiSong* song, QString* error = nullptr);

/// One track of notes to write: `hand` is used as the track name.
struct SmfTrack
{
    QString name;
    int channel = 0;
    QList<MidiNote> notes;
    QList<QPair<qint64, qint64>> pedal;   ///< pedal down/up in ticks
};

/// Writes a type-1 file with a conductor track (tempo, time signature, optional lyrics) and one track per part.
QByteArray writeSmf(const QList<SmfTrack>& tracks, int ticksPerQuarter, double bpm, int numerator, int denominator,
                    const QString& title = QString());

} // namespace pbcourse

#endif // SMFREADER_H
