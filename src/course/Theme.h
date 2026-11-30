/*!
    @file           Theme.h

    @brief          Colour themes (light, dark, high contrast), button sizes and the contrast check.

    Values come from the style chapter of docs/leerschema.md. The document asks for a contrast check
    before the colours are fixed: contrastRatio() and Theme::problems() do that (tests/tst_theme.cpp).
    Colour is never the only signal in the program: hand colours also get a pattern (see handPattern()).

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

#ifndef THEME_H
#define THEME_H

#include <QColor>
#include <QPalette>
#include <QString>
#include <QStringList>

namespace pbcourse {

enum class ThemeId { System, Light, Dark, HighContrast, HighContrastYellow };

/// Minimum button height and text size per setting (document: Normaal / Groot / Extra groot / Maximaal).
enum class ButtonSize { Normal, Large, ExtraLarge, Maximum };

struct ButtonMetrics
{
    int minHeightPx;
    int fontPt;
    int spacingPx;
};

ButtonMetrics buttonMetrics(ButtonSize size);
/// Default for a profile type: kind -> ExtraLarge, volwassene -> Large, terugkeerder -> Normal.
ButtonSize defaultButtonSize(const QString& profileType);

struct Theme
{
    QString name;
    bool dark = false;
    QColor background, panel, text, primary, primaryText;
    QColor rightHand, leftHand, good, attention;
    QColor goodText, attentionText, rightHandText, leftHandText;   ///< text colour that sits on each fill
    QColor focus;
    double minTextContrast = 4.5;

    /// Names of contrast requirements that this theme does not meet (empty = fine).
    QStringList problems() const;
    QPalette palette() const;
    /// Application style sheet: button size, rounded corners, visible focus.
    QString styleSheet(ButtonSize size) const;
};

/// Theme for an id. `systemIsDark` decides what "System" means.
Theme themeFor(ThemeId id, bool systemIsDark = false);
ThemeId themeIdFromString(const QString& s);
QString themeIdToString(ThemeId id);
ButtonSize buttonSizeFromString(const QString& s);
QString buttonSizeToString(ButtonSize s);

/// WCAG relative luminance and contrast ratio (1..21).
double relativeLuminance(const QColor& c);
double contrastRatio(const QColor& a, const QColor& b);

/// Pattern that goes with a hand colour so that colour is not the only signal: right hand = stripes, left = dots.
QString handPattern(bool rightHand);

} // namespace pbcourse

#endif // THEME_H
