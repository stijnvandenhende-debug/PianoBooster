/*!
    @file           GuiHomeDialog.h

    @brief          Start screen (wireframe 1 of docs/leerschema.md): Pico greets the student by name, one big
                    "Play on" button, smaller buttons for levels and songs. In child mode only the big button
                    is shown and everything is larger.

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

#ifndef GUIHOMEDIALOG_H
#define GUIHOMEDIALOG_H

#include <QDialog>
#include <QWidget>

#include "course/PicoArt.h"
#include "course/Theme.h"

/// A widget that paints Pico (gentle: no animation when `reducedMotion` is set).
class PicoWidget : public QWidget
{
public:
    explicit PicoWidget(QWidget* parent = nullptr) : QWidget(parent) { setMinimumSize(100, 130); }
    void setExpression(pbcourse::PicoExpression e) { m_expression = e; update(); }
    void setBodyColor(const QColor& c) { m_color = c; update(); }
    QSize sizeHint() const override { return QSize(200, 260); }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    pbcourse::PicoExpression m_expression = pbcourse::PicoExpression::Greet;
    QColor m_color = QColor("#3D5AFE");
};

class GuiHomeDialog : public QDialog
{
    Q_OBJECT

public:
    enum class Choice { None, Continue, Levels, Songs };

    /// `name` is the student's name; `childMode` makes the screen simpler and bigger; `mode` is Pico's setting.
    GuiHomeDialog(const QString& name, bool childMode, pbcourse::PicoMode mode, const QColor& picoColor,
                  QWidget* parent = nullptr);
    Choice choice() const { return m_choice; }

private:
    Choice m_choice = Choice::None;
};

#endif // GUIHOMEDIALOG_H
