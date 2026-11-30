/*!
    @file           GuiFallingBars.h

    @brief          Falling-bars view (visualisation mode 1): coloured bars fall onto an on-screen keyboard,
                    the key lights up when it is time; finger numbers and note names are shown in the bars, rests
                    are empty space. The right hand is orange with stripes, the left hand blue with dots, so
                    colour is never the only signal.

    The widget only draws: the position comes from the playback engine through a callback, so it follows the
    wait mode and loops exactly. See FallingBarsModel for the data.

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

#ifndef GUIFALLINGBARS_H
#define GUIFALLINGBARS_H

#include <QWidget>
#include <functional>

#include "course/FallingBarsModel.h"
#include "course/Theme.h"

class QTimer;

class GuiFallingBars : public QWidget
{
    Q_OBJECT

public:
    explicit GuiFallingBars(QWidget* parent = nullptr);

    /// Where the music is now, in quarter notes (set by the main window).
    void setPositionProvider(std::function<double()> provider) { m_position = provider; }
    /// The path of the MIDI file that is currently loaded in the player (checked on every tick).
    void setFileProvider(std::function<QString()> provider) { m_file = provider; }

    void setTheme(const pbcourse::Theme& theme) { m_theme = theme; update(); }
    void setNameStyle(pbcourse::NameStyle style) { m_names = style; update(); }
    void setLookAhead(double quarters) { m_lookAhead = quarters; update(); }
    void setShowFingers(bool on) { m_fingers = on; update(); }
    void setReducedMotion(bool on) { m_reduced = on; }

    /// Load a MIDI file directly (the player normally supplies it through the file provider).
    bool loadFile(const QString& path) { m_loadedFile = path; return m_model.load(path); }
    const pbcourse::FallingBarsModel& model() const { return m_model; }
    QSize sizeHint() const override { return QSize(800, 280); }
    QSize minimumSizeHint() const override { return QSize(320, 160); }

    /// Draws the view for a given position without a timer (used by the screenshot tool and tests).
    void paintAt(QPainter& painter, const QRectF& area, double position);

protected:
    void paintEvent(QPaintEvent*) override;

private slots:
    void onTick();

private:
    void drawBar(QPainter& p, const pbcourse::Bar& b, const QRectF& fall, const QList<pbcourse::KeyBox>& keys,
                 double position, double keyboardTop);

    pbcourse::FallingBarsModel m_model;
    pbcourse::Theme m_theme = pbcourse::themeFor(pbcourse::ThemeId::Light);
    pbcourse::NameStyle m_names = pbcourse::NameStyle::Letters;
    std::function<double()> m_position;
    std::function<QString()> m_file;
    QString m_loadedFile;
    QTimer* m_timer;
    double m_lookAhead = 8.0;
    double m_lastPosition = 0;
    bool m_fingers = true;
    bool m_reduced = false;
};

#endif // GUIFALLINGBARS_H
