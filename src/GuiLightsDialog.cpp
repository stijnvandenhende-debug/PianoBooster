/*!
    @file           GuiLightsDialog.cpp

    @brief          See GuiLightsDialog.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see GuiLightsDialog.h).
*/

#include <QtWidgets>

#include "GuiLightsDialog.h"
#include "Cfg.h"
#include "Settings.h"
#include "Song.h"

namespace {
const char* const kEnabledKey = "Keyboard/lightsEnabled";
const char* const kChannelKey = "Keyboard/lightsChannel";
// C major scale from middle C, used by the test button.
const int kTestNotes[] = {60, 62, 64, 65, 67, 69, 71, 72};
const int kTestNoteCount = 8;
}

GuiLightsDialog::GuiLightsDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Keyboard Lights"));

    m_enabled = new QCheckBox(tr("Light up the keys I have to play"), this);
    m_channel = new QSpinBox(this);
    m_channel->setRange(1, 16);
    m_channel->setValue(1);
    m_hint = new QLabel(this);
    m_hint->setWordWrap(true);
    m_hint->setText(tr("Only the keys of the hand you selected (left, right or both) light up. "
                       "Press \"Test the lights\": the keys should light up one by one. "
                       "If nothing happens, check that your keyboard supports lights and try another MIDI channel."));

    QPushButton* testButton = new QPushButton(tr("Test the lights"), this);
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    QFormLayout* form = new QFormLayout;
    form->addRow(m_enabled);
    form->addRow(tr("MIDI channel (1 to 16)"), m_channel);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(testButton);
    layout->addWidget(m_hint);
    layout->addWidget(buttons);

    m_testTimer = new QTimer(this);
    m_testTimer->setInterval(250);
    connect(m_testTimer, &QTimer::timeout, this, &GuiLightsDialog::onTestStep);
    connect(testButton, &QPushButton::clicked, this, &GuiLightsDialog::onTest);
    connect(buttons, &QDialogButtonBox::accepted, this, &GuiLightsDialog::onAccepted);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void GuiLightsDialog::init(CSong* song, CSettings* settings)
{
    m_song = song;
    m_settings = settings;
    const bool cmdline = Cfg::keyboardLightsCmdline != 0;
    m_enabled->setChecked(Cfg::keyboardLightsChan != -1);
    m_channel->setValue(settings->value(kChannelKey, 1).toInt());
    if (cmdline) {
        m_hint->setText(m_hint->text() + QLatin1Char('\n')
                        + tr("The program was started with --lights or --no-lights; that choice is used until the next start."));
    }
}

void GuiLightsDialog::applySavedSettings(CSettings* settings)
{
    if (Cfg::keyboardLightsCmdline != 0)
        return;  // --lights and --no-lights go before the saved setting
    const bool enabled = settings->value(kEnabledKey, false).toBool();
    int channel = settings->value(kChannelKey, 1).toInt();
    channel = qBound(1, channel, 16);
    Cfg::keyboardLightsChan = enabled ? channel - 1 : -1;
}

void GuiLightsDialog::onAccepted()
{
    // Switch everything off first, so that no light stays on when the channel changes or the lights are disabled.
    if (m_song)
        m_song->clearKeyboardLights();
    m_testTimer->stop();
    if (m_lastNote >= 0 && m_song)
        m_song->sendKeyboardLight(m_lastNote, false);

    const bool enabled = m_enabled->isChecked();
    const int channel = m_channel->value();
    m_settings->setValue(kEnabledKey, enabled);
    m_settings->setValue(kChannelKey, channel);
    if (Cfg::keyboardLightsCmdline == 0)
        Cfg::keyboardLightsChan = enabled ? channel - 1 : -1;
    accept();
}

void GuiLightsDialog::onTest()
{
    if (!m_song)
        return;
    // Test with the channel in the box, even before it is saved.
    Cfg::keyboardLightsChan = m_channel->value() - 1;
    m_testStep = 0;
    m_lastNote = -1;
    m_testTimer->start();
}

void GuiLightsDialog::onTestStep()
{
    if (m_lastNote >= 0)
        m_song->sendKeyboardLight(m_lastNote, false);
    if (m_testStep >= kTestNoteCount) {
        m_testTimer->stop();
        m_lastNote = -1;
        if (!m_enabled->isChecked() && Cfg::keyboardLightsCmdline == 0)
            Cfg::keyboardLightsChan = -1;
        return;
    }
    m_lastNote = kTestNotes[m_testStep++];
    m_song->sendKeyboardLight(m_lastNote, true);
}
