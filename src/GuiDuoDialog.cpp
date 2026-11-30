/*!
    @file           GuiDuoDialog.cpp

    @brief          See GuiDuoDialog.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see GuiDuoDialog.h).
*/

#include <QtWidgets>

#include "GuiDuoDialog.h"
#include "Settings.h"
#include "course/FallingBarsModel.h"

using namespace pbcourse;

GuiDuoDialog::GuiDuoDialog(QWidget* parent, CSettings* settings, CourseSession* session)
    : QDialog(parent), m_settings(settings), m_session(session)
{
    setWindowTitle(tr("Play together"));

    m_mode = new QComboBox(this);
    m_mode->addItem(tr("Solo (one player)"), static_cast<int>(PlayMode::Solo));
    m_mode->addItem(tr("Two players on one keyboard"), static_cast<int>(PlayMode::SplitOneKeyboard));
    m_mode->addItem(tr("Two keyboards"), static_cast<int>(PlayMode::TwoKeyboards));
    m_wait = new QComboBox(this);
    m_wait->addItem(tr("Wait for both players"), static_cast<int>(WaitPolicy::OnBoth));
    m_wait->addItem(tr("Everyone waits for their own part"), static_cast<int>(WaitPolicy::OnOwn));
    m_wait->addItem(tr("Keep going"), static_cast<int>(WaitPolicy::KeepGoing));
    m_split = new QSpinBox(this);
    m_split->setRange(36, 84);
    m_split->setValue(60);
    m_splitName = new QLabel(this);
    connect(m_split, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        m_splitName->setText(tr("(notes below %1 are for the left player)").arg(FallingBarsModel::noteName(v, NameStyle::Letters)));
    });
    m_split->valueChanged(60);

    QFormLayout* top = new QFormLayout;
    top->addRow(tr("Playing"), m_mode);
    top->addRow(tr("When one player is slower"), m_wait);
    top->addRow(tr("Split point"), m_split);
    top->addRow(QString(), m_splitName);

    QGroupBox* first = new QGroupBox(tr("Player 1"), this);
    m_rows[0] = makeRow(0);
    QFormLayout* f1 = new QFormLayout(first);
    f1->addRow(tr("Profile"), m_rows[0].profile);
    f1->addRow(tr("Plays"), m_rows[0].role);
    f1->addRow(tr("Instrument"), m_rows[0].instrument);
    f1->addRow(tr("Colour"), m_rows[0].color);
    f1->addRow(tr("Help level"), m_rows[0].help);
    QGroupBox* second = new QGroupBox(tr("Player 2"), this);
    m_second = second;
    m_rows[1] = makeRow(1);
    QFormLayout* f2 = new QFormLayout(second);
    f2->addRow(tr("Profile"), m_rows[1].profile);
    f2->addRow(tr("Plays"), m_rows[1].role);
    f2->addRow(tr("Instrument"), m_rows[1].instrument);
    f2->addRow(tr("Colour"), m_rows[1].color);
    f2->addRow(tr("Help level"), m_rows[1].help);

    QLabel* note = new QLabel(tr("Playing together does not give stars for a level; it counts for the daily goal "
                                 "and gives a duo star. Everyone keeps their own scores."), this);
    note->setWordWrap(true);
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(first);
    layout->addWidget(second);
    layout->addWidget(note);
    layout->addWidget(buttons);

    connect(m_mode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GuiDuoDialog::onModeChanged);
    connect(buttons, &QDialogButtonBox::accepted, this, &GuiDuoDialog::onAccepted);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    loadSaved();
    onModeChanged();
}

GuiDuoDialog::Row GuiDuoDialog::makeRow(int index)
{
    Row r;
    r.profile = new QComboBox(this);
    for (const Profile& p : m_session->store().profiles())
        r.profile->addItem(p.name, p.id);
    if (index == 1 && r.profile->count() > 1)
        r.profile->setCurrentIndex(1);
    r.role = new QComboBox(this);
    r.role->addItem(tr("Right hand"), roleToString(PlayerRole::RightHand));
    r.role->addItem(tr("Left hand"), roleToString(PlayerRole::LeftHand));
    r.role->addItem(tr("Both hands"), roleToString(PlayerRole::BothHands));
    r.role->addItem(tr("Melody"), roleToString(PlayerRole::Melody));
    r.role->addItem(tr("Accompaniment"), roleToString(PlayerRole::Accompaniment));
    r.role->setCurrentIndex(index == 0 ? 0 : 1);
    r.instrument = new QComboBox(this);
    static const char* const names[] = {QT_TR_NOOP("Piano"), QT_TR_NOOP("Electric piano"), QT_TR_NOOP("Organ"), QT_TR_NOOP("Strings"),
                                        QT_TR_NOOP("Guitar"), QT_TR_NOOP("Marimba"), QT_TR_NOOP("Flute"), QT_TR_NOOP("Bass"), QT_TR_NOOP("Drums")};
    int i = 0;
    for (const Instrument& ins : instruments())
        r.instrument->addItem(tr(names[i++]), QLatin1String(ins.id));
    r.color = new QComboBox(this);
    r.color->addItem(tr("Orange"), QStringLiteral("#FF9F1C"));
    r.color->addItem(tr("Blue"), QStringLiteral("#3D5AFE"));
    r.color->addItem(tr("Green"), QStringLiteral("#2EAD6B"));
    r.color->addItem(tr("Purple"), QStringLiteral("#9C36B5"));
    r.color->setCurrentIndex(index == 0 ? 0 : 1);
    r.help = new QComboBox(this);
    for (int h = 0; h <= 3; ++h)
        r.help->addItem(tr("Level %1").arg(h), h);
    r.help->setCurrentIndex(2);
    return r;
}

QString GuiDuoDialog::settingsKey(int a, int b) { return QStringLiteral("Duo/%1-%2").arg(qMin(a, b)).arg(qMax(a, b)); }

void GuiDuoDialog::loadSaved()
{
    // the last pair that played together
    const QString saved = m_settings->value("Duo/last").toString();
    if (saved.isEmpty())
        return;
    const DuoSetup s = DuoSetup::fromJson(QJsonDocument::fromJson(saved.toUtf8()).object());
    m_mode->setCurrentIndex(m_mode->findData(static_cast<int>(s.mode)));
    m_wait->setCurrentIndex(m_wait->findData(static_cast<int>(s.wait)));
    m_split->setValue(s.splitPoint);
    for (int i = 0; i < 2 && i < s.players.size(); ++i) {
        const PlayerSetup& p = s.players[i];
        m_rows[i].profile->setCurrentIndex(qMax(0, m_rows[i].profile->findData(p.profileId)));
        m_rows[i].role->setCurrentIndex(qMax(0, m_rows[i].role->findData(roleToString(p.role))));
        m_rows[i].instrument->setCurrentIndex(qMax(0, m_rows[i].instrument->findData(p.instrument)));
        m_rows[i].color->setCurrentIndex(qMax(0, m_rows[i].color->findData(p.color)));
        m_rows[i].help->setCurrentIndex(qBound(0, p.helpLevel, 3));
    }
}

void GuiDuoDialog::onModeChanged()
{
    const PlayMode mode = static_cast<PlayMode>(m_mode->currentData().toInt());
    m_second->setVisible(mode != PlayMode::Solo);
    m_split->setEnabled(mode == PlayMode::SplitOneKeyboard);
    m_wait->setEnabled(mode != PlayMode::Solo);
}

DuoSetup GuiDuoDialog::setup() const
{
    DuoSetup s;
    s.mode = static_cast<PlayMode>(m_mode->currentData().toInt());
    s.wait = static_cast<WaitPolicy>(m_wait->currentData().toInt());
    s.splitPoint = m_split->value();
    const int count = s.mode == PlayMode::Solo ? 1 : 2;
    for (int i = 0; i < count; ++i) {
        PlayerSetup p;
        p.profileId = m_rows[i].profile->currentData().toInt();
        p.role = roleFromString(m_rows[i].role->currentData().toString());
        p.instrument = m_rows[i].instrument->currentData().toString();
        p.color = m_rows[i].color->currentData().toString();
        p.helpLevel = m_rows[i].help->currentData().toInt();
        s.players.append(p);
    }
    const std::vector<int> ch = assignChannels(s.players);
    for (int i = 0; i < s.players.size(); ++i)
        s.players[i].channel = ch[i];
    return s;
}

void GuiDuoDialog::onAccepted()
{
    const DuoSetup s = setup();
    if (s.players.size() == 2 && s.players[0].profileId == s.players[1].profileId) {
        QMessageBox::information(this, windowTitle(), tr("Choose two different players."));
        return;
    }
    const QString json = QString::fromUtf8(QJsonDocument(s.toJson()).toJson(QJsonDocument::Compact));
    m_settings->setValue("Duo/last", json);
    if (s.players.size() == 2)
        m_settings->setValue(settingsKey(s.players[0].profileId, s.players[1].profileId), json);
    // record the session with both players (the scores are filled in at the end of the exercise)
    const int session = m_session->store().startSession(s.mode == PlayMode::Solo ? QStringLiteral("solo") : QStringLiteral("duo"));
    for (const PlayerSetup& p : s.players)
        m_session->store().addSessionPlayer(session, {p.profileId, roleToString(p.role), p.instrument, p.device, p.color, 0.0});
    accept();
}
