/*!
    @file           GuiImportDialog.cpp

    @brief          See GuiImportDialog.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see GuiImportDialog.h).
*/

#include <QtWidgets>

#include "GuiImportDialog.h"
#include "Settings.h"

using namespace pbcourse;

GuiImportDialog::GuiImportDialog(QWidget* parent, CSettings* settings, CourseSession* session)
    : QDialog(parent), m_settings(settings), m_session(session)
{
    setWindowTitle(tr("Import and simplify"));
    resize(640, 520);

    QPushButton* choose = new QPushButton(tr("Choose a MIDI file..."), this);
    m_fileLabel = new QLabel(tr("No file chosen"), this);
    m_analysis = new QLabel(this);
    m_analysis->setWordWrap(true);

    m_level = new QComboBox(this);
    int current = 0;
    const Exercise* resume = session->resumeExercise();
    for (const Level& l : session->curriculum().levels()) {
        if (l.phase == 0)
            continue;
        if (resume && l.id == resume->level)
            current = m_level->count();
        m_level->addItem(tr("Level %1: %2").arg(l.id, l.name), l.id);
    }
    m_level->setCurrentIndex(current);

    m_difficulty = new QSlider(Qt::Horizontal, this);
    m_difficulty->setRange(0, 3);
    m_difficulty->setValue(1);
    m_difficulty->setTickPosition(QSlider::TicksBelow);
    m_difficulty->setAccessibleName(tr("Difficulty"));
    m_difficultyName = new QLabel(this);
    m_rightOnly = new QCheckBox(tr("Right hand only"), this);
    m_startBar = new QSpinBox(this);
    m_startBar->setRange(1, 9999);
    m_bars = new QSpinBox(this);
    m_bars->setRange(0, 9999);
    m_bars->setSpecialValueText(tr("all"));
    m_changes = new QLabel(this);
    m_changes->setWordWrap(true);
    m_play = new QPushButton(tr("Play"), this);
    m_play->setMinimumHeight(48);
    m_play->setEnabled(false);

    QLabel* rights = new QLabel(tr("This is for your own use. You are responsible for the rights of the file. "
                                   "The file stays on this computer: nothing is uploaded or shared, and the "
                                   "original is not changed. This is no legal advice."), this);
    rights->setWordWrap(true);

    QFormLayout* form = new QFormLayout;
    form->addRow(tr("My level"), m_level);
    form->addRow(tr("Difficulty"), m_difficulty);
    form->addRow(QString(), m_difficultyName);
    form->addRow(QString(), m_rightOnly);
    form->addRow(tr("Start at bar"), m_startBar);
    form->addRow(tr("Number of bars"), m_bars);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(choose);
    layout->addWidget(m_fileLabel);
    layout->addWidget(m_analysis);
    layout->addLayout(form);
    layout->addWidget(m_changes);
    layout->addWidget(rights);
    layout->addWidget(m_play);

    connect(choose, &QPushButton::clicked, this, &GuiImportDialog::onChooseFile);
    connect(m_level, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GuiImportDialog::onSettingsChanged);
    connect(m_difficulty, &QSlider::valueChanged, this, &GuiImportDialog::onSettingsChanged);
    connect(m_rightOnly, &QCheckBox::toggled, this, &GuiImportDialog::onSettingsChanged);
    connect(m_startBar, QOverload<int>::of(&QSpinBox::valueChanged), this, &GuiImportDialog::onSettingsChanged);
    connect(m_bars, QOverload<int>::of(&QSpinBox::valueChanged), this, &GuiImportDialog::onSettingsChanged);
    connect(m_play, &QPushButton::clicked, this, &GuiImportDialog::onPlay);
    onSettingsChanged();
}

QString GuiImportDialog::importFolder(int profileId)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/imports/%1").arg(profileId);
    QDir().mkpath(dir);
    return dir;
}

LevelProfile GuiImportDialog::profile() const
{
    return LevelProfile::forLevel(m_session->curriculum(), m_level->currentData().toString());
}

SimplifyOptions GuiImportDialog::options() const
{
    SimplifyOptions o;
    o.difficulty = static_cast<Difficulty>(m_difficulty->value());
    o.leftHand = !m_rightOnly->isChecked();
    o.startBar = m_startBar->value() - 1;
    o.bars = m_bars->value();
    return o;
}

void GuiImportDialog::onChooseFile()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("Open MIDI File"), QDir::homePath(),
                                                     tr("MIDI Files") + QStringLiteral(" (*.mid *.MID *.midi *.MIDI *.kar *.KAR)"));
    if (file.isEmpty())
        return;
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, windowTitle(), tr("The file could not be opened."));
        return;
    }
    m_fileBytes = f.readAll();
    QString error;
    if (!readSmf(m_fileBytes, &m_song, &error)) {
        // a friendly message, never a crash: a damaged or unsupported file just cannot be used
        QMessageBox::information(this, windowTitle(), tr("This file cannot be used: it is damaged or not a standard MIDI file."));
        m_fileBytes.clear();
        m_song = MidiSong();
        m_fileLabel->setText(tr("No file chosen"));
        recompute();
        return;
    }
    m_fileName = QFileInfo(file).completeBaseName();
    m_fileLabel->setText(QFileInfo(file).fileName());
    recompute();
}

void GuiImportDialog::onSettingsChanged()
{
    static const char* const names[] = {QT_TR_NOOP("Basic"), QT_TR_NOOP("Easy"), QT_TR_NOOP("Medium"), QT_TR_NOOP("Almost original")};
    m_difficultyName->setText(tr(names[m_difficulty->value()]));
    recompute();
}

void GuiImportDialog::recompute()
{
    if (m_song.notes.isEmpty()) {
        m_analysis->setText(QString());
        m_changes->setText(tr("Choose a MIDI file of a song you like."));
        m_play->setEnabled(false);
        return;
    }
    const LevelProfile p = profile();
    const Analysis a = analyze(m_song, p);
    m_analysis->setText(tr("%1 notes, %2 bars, tempo %3, %4 notes you do not know yet at this level.")
                            .arg(a.notes).arg(qRound(a.bars)).arg(qRound(a.bpm)).arg(a.unknownForProfile));
    m_result = simplify(m_song, p, options());
    if (!m_result.ok) {
        m_changes->setText(tr("There is nothing to play yet with the notes you know. Try a higher level."));
        m_play->setEnabled(false);
        return;
    }
    m_changes->setText(tr("What changed: %1. (%2 notes left of %3.)")
                           .arg(m_result.report.summary()).arg(m_result.report.resultNotes).arg(m_result.report.originalNotes));
    m_play->setEnabled(true);
}

void GuiImportDialog::onPlay()
{
    if (!m_result.ok)
        return;
    const int profileId = m_session->profile();
    const QByteArray hash = QCryptographicHash::hash(m_fileBytes + QByteArray::number(m_difficulty->value()) + m_level->currentData().toByteArray()
                                                     + QByteArray::number(m_startBar->value()) + QByteArray::number(m_bars->value())
                                                     + (m_rightOnly->isChecked() ? "R" : "B"), QCryptographicHash::Sha1).toHex();
    const QString base = importFolder(profileId) + QLatin1Char('/') + m_fileName + QStringLiteral("-") + QString::fromLatin1(hash.left(8));
    QFile mid(base + QStringLiteral(".mid"));
    QFile ann(base + QStringLiteral(".json"));
    if (!mid.open(QIODevice::WriteOnly) || !ann.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, windowTitle(), tr("The simplified file could not be saved."));
        return;
    }
    mid.write(m_result.toMidi());
    ann.write(m_result.toAnnotationJson(m_fileName));
    mid.close();
    ann.close();

    ProfileStore::ImportRecord rec;
    rec.hash = QString::fromLatin1(hash);
    rec.title = m_fileName;
    rec.midiPath = mid.fileName();
    rec.settingsJson = QStringLiteral("{\"difficulty\":%1,\"level\":\"%2\",\"rightOnly\":%3,\"startBar\":%4,\"bars\":%5}")
                           .arg(m_difficulty->value()).arg(m_level->currentData().toString())
                           .arg(m_rightOnly->isChecked() ? 1 : 0).arg(m_startBar->value()).arg(m_bars->value());
    m_session->store().recordImport(profileId, rec);

    m_settings->openSongFile(mid.fileName());
    accept();
}
