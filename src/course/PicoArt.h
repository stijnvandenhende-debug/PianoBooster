/*!
    @file           PicoArt.h

    @brief          Draws the guide "Pico" (a small blue piano with a keyboard smile) in several expressions.

    Pico is our own design (CC BY 4.0), see docs/ui/pico-gids.svg. The drawing is vector based and works
    without any image file: eyes, mouth and arms are separate parts, so every expression is one function call.
    Only Qt Gui is needed (QPainter), so it can be rendered to a QImage in a test.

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

#ifndef PICOART_H
#define PICOART_H

#include <QColor>
#include <QImage>
#include <QPainter>
#include <QRectF>
#include <QString>

namespace pbcourse {

enum class PicoExpression { Greet, Cheer, Point, Listen, Think, Cheerful, Rest };

/// How much Pico is shown: many (children), few (adults), off (experienced players).
enum class PicoMode { Many, Few, Off };

PicoMode picoModeFromString(const QString& s);
QString picoModeToString(PicoMode m);
/// Pico's body colour can be chosen from five; index 0..4.
QColor picoColor(int index);

/// Paint Pico into `target` (the figure keeps its aspect ratio and is centred). `pointLeft` is for Point.
void paintPico(QPainter& painter, const QRectF& target, PicoExpression expression, const QColor& body = QColor("#3D5AFE"),
               bool pointLeft = false);

QImage renderPico(const QSize& size, PicoExpression expression, const QColor& body = QColor("#3D5AFE"),
                  const QColor& background = Qt::transparent);

} // namespace pbcourse

#endif // PICOART_H
