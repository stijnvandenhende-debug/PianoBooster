/*!
    @file           FallingBarsModel.h

    @brief          The data and geometry behind the falling-bars view (visualisation mode 1 of
                    docs/leerschema.md): bars per note with hand, finger and name, which bars are visible at a
                    position, and the layout of the keyboard. No drawing here, so it can be tested.

    Rests are simply the empty space between bars. Fingers come from the annotation file next to the MIDI file
    (content/annotaties/...), matched per hand in playing order.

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

#ifndef FALLINGBARSMODEL_H
#define FALLINGBARSMODEL_H

#include <QList>
#include <QRectF>
#include <QString>

#include "SmfReader.h"

namespace pbcourse {

enum class NameStyle { Letters, Solfege, None };

struct Bar
{
    double start = 0;        ///< in quarter notes from the start of the piece
    double length = 0;       ///< in quarter notes
    int pitch = 0;
    bool rightHand = true;
    int finger = 0;          ///< 0 = unknown
};

/// Position of a key on the on-screen keyboard (0..1 of the keyboard width).
struct KeyBox
{
    int pitch;
    bool black;
    double x;      ///< left edge, 0..1
    double width;  ///< 0..1
};

class FallingBarsModel
{
public:
    /// Load the notes of a MIDI file; the annotation file next to it (if any) adds the fingers.
    bool load(const QString& midiPath, QString* error = nullptr);
    void clear();
    bool isLoaded() const { return !m_bars.isEmpty(); }

    const QList<Bar>& bars() const { return m_bars; }
    int lowestPitch() const { return m_low; }
    int highestPitch() const { return m_high; }
    double totalQuarters() const { return m_total; }
    double quartersPerBar() const { return m_quartersPerBar; }
    bool hasFingers() const { return m_hasFingers; }
    QString path() const { return m_path; }

    /// Bars that are on screen when the music is at `position` (quarters) and `lookAhead` quarters are visible.
    QList<Bar> visible(double position, double lookAhead) const;
    /// Bars that sound at `position` (their keys light up).
    QList<Bar> sounding(double position) const;

    /// Keyboard for [low, high] widened to whole octaves (C to B); white keys first, black keys on top.
    static QList<KeyBox> keyboard(int low, int high);
    /// Vertical placement of a bar: 0 = top of the falling area, 1 = the "now" line. Returns false if not visible.
    static bool barSpan(const Bar& b, double position, double lookAhead, double* top, double* bottom);

    static QString noteName(int pitch, NameStyle style);
    /// The annotation path for a MIDI path (".../midi/L03/x.mid" -> ".../annotaties/L03/x.json"), or empty.
    static QString annotationPathFor(const QString& midiPath);

private:
    QList<Bar> m_bars;
    int m_low = 60, m_high = 72;
    double m_total = 0, m_quartersPerBar = 4;
    bool m_hasFingers = false;
    QString m_path;
};

} // namespace pbcourse

#endif // FALLINGBARSMODEL_H
