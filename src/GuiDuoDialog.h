/*!
    @file           GuiDuoDialog.h

    @brief          "Play together": choose solo, two players on one keyboard (split) or two keyboards, and who plays
                    what (profile, role, instrument, colour, help level, split point, wait policy).

    The choice is saved per pair of profiles ("Lotte and Papa") and a session is recorded in the profile
    database. Connecting two players to the playback engine is the next step; see docs/IMPLEMENTATIE.md.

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

#ifndef GUIDUODIALOG_H
#define GUIDUODIALOG_H

#include <QDialog>

#include "course/CourseSession.h"
#include "course/Duo.h"

class CSettings;
class QComboBox;
class QSpinBox;
class QLabel;

class GuiDuoDialog : public QDialog
{
    Q_OBJECT

public:
    GuiDuoDialog(QWidget* parent, CSettings* settings, pbcourse::CourseSession* session);
    pbcourse::DuoSetup setup() const;

private slots:
    void onModeChanged();
    void onAccepted();

private:
    struct Row { QComboBox *profile, *role, *instrument, *color, *help; };
    Row makeRow(int index);
    static QString settingsKey(int a, int b);
    void loadSaved();

    CSettings* m_settings;
    pbcourse::CourseSession* m_session;
    QComboBox* m_mode;
    QComboBox* m_wait;
    QSpinBox* m_split;
    QLabel* m_splitName;
    Row m_rows[2];
    QWidget* m_second;
};

#endif // GUIDUODIALOG_H
