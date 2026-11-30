/*!
    @file           GuiLightsDialog.h

    @brief          Settings for the lit keyboard keys: on/off, MIDI channel and a test button.

    Replaces the need to start the program with --lights. The choice is saved in the
    settings (Keyboard/lightsEnabled, Keyboard/lightsChannel); the command line options
    --lights and --no-lights still win over the saved choice.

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

#ifndef GUILIGHTSDIALOG_H
#define GUILIGHTSDIALOG_H

#include <QDialog>

class CSong;
class CSettings;
class QCheckBox;
class QLabel;
class QSpinBox;
class QTimer;

class GuiLightsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GuiLightsDialog(QWidget* parent = nullptr);
    void init(CSong* song, CSettings* settings);

    /// Apply the saved choice at start-up unless the command line decided (Cfg::keyboardLightsCmdline).
    static void applySavedSettings(CSettings* settings);

private slots:
    void onAccepted();
    void onTest();
    void onTestStep();

private:
    CSong* m_song = nullptr;
    CSettings* m_settings = nullptr;
    QCheckBox* m_enabled;
    QSpinBox* m_channel;
    QLabel* m_hint;
    QTimer* m_testTimer;
    int m_testStep = 0;
    int m_lastNote = -1;
};

#endif // GUILIGHTSDIALOG_H
