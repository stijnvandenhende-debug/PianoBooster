/*!
    @file           GuiCourseDialog.cpp

    @brief          See GuiCourseDialog.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see GuiCourseDialog.h).
*/

#include <QtWidgets>

#include "GuiCourseDialog.h"
#include "Settings.h"
#include "Util.h"

using namespace pbcourse;

GuiCourseDialog::GuiCourseDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Learning Route"));
    resize(900, 600);

    m_profileCombo = new QComboBox(this);
    m_newProfile = new QPushButton(tr("New profile..."), this);
    m_starsLabel = new QLabel(this);
    m_resumeButton = new QPushButton(tr("Continue"), this);
    m_resumeButton->setMinimumHeight(48);  // big main button, at least 48 px
    m_levels = new QTreeWidget(this);
    m_levels->setHeaderLabels({tr("Level"), tr("Stars")});
    m_levels->setColumnWidth(0, 360);
    m_trackCombo = new QComboBox(this);
    m_trackCombo->addItem(tr("Quick route"), static_cast<int>(Track::Fast));
    m_trackCombo->addItem(tr("Practice route"), static_cast<int>(Track::Supported));  // never called "slow" or "extra"
    m_exercises = new QListWidget(this);
    m_levelInfo = new QLabel(this);
    m_levelInfo->setWordWrap(true);
    m_playButton = new QPushButton(tr("Play"), this);
    m_playButton->setMinimumHeight(48);

    QHBoxLayout* top = new QHBoxLayout;
    top->addWidget(new QLabel(tr("Who is playing?"), this));
    top->addWidget(m_profileCombo, 1);
    top->addWidget(m_newProfile);
    top->addWidget(m_starsLabel);

    QVBoxLayout* right = new QVBoxLayout;
    right->addWidget(m_levelInfo);
    right->addWidget(m_trackCombo);
    right->addWidget(m_exercises, 1);
    right->addWidget(m_playButton);

    QHBoxLayout* middle = new QHBoxLayout;
    middle->addWidget(m_levels, 1);
    middle->addLayout(right, 1);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(m_resumeButton);
    layout->addLayout(middle, 1);

    connect(m_profileCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GuiCourseDialog::onProfileChanged);
    connect(m_newProfile, &QPushButton::clicked, this, &GuiCourseDialog::onNewProfile);
    connect(m_levels, &QTreeWidget::itemSelectionChanged, this, &GuiCourseDialog::onLevelSelected);
    connect(m_trackCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GuiCourseDialog::onTrackChanged);
    connect(m_playButton, &QPushButton::clicked, this, &GuiCourseDialog::onPlay);
    connect(m_exercises, &QListWidget::itemDoubleClicked, this, [this]() { onPlay(); });
    connect(m_resumeButton, &QPushButton::clicked, this, &GuiCourseDialog::onResume);
}

GuiCourseDialog::~GuiCourseDialog() = default;

QString GuiCourseDialog::findCurriculumFile()
{
    QStringList candidates;
    const QByteArray env = qgetenv("PB_CONTENT_DIR");
    if (!env.isEmpty())
        candidates << QString::fromLocal8Bit(env) + QStringLiteral("/curriculum/curriculum.json");
    candidates << QApplication::applicationDirPath() + QStringLiteral("/content/curriculum/curriculum.json")
               << Util::dataDir() + QStringLiteral("/content/curriculum/curriculum.json")
               << QApplication::applicationDirPath() + QStringLiteral("/../Resources/content/curriculum/curriculum.json")
               << QDir::currentPath() + QStringLiteral("/content/curriculum/curriculum.json")
               << QDir::currentPath() + QStringLiteral("/../content/curriculum/curriculum.json")  // run from build/
               << QDir::currentPath() + QStringLiteral("/../../content/curriculum/curriculum.json");
    for (const QString& c : candidates)
        if (QFileInfo::exists(c))
            return QDir::cleanPath(c);
    return QString();
}

QString GuiCourseDialog::profileDatabasePath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/profiles.sqlite");
}

bool GuiCourseDialog::init(CSettings* settings)
{
    m_settings = settings;
    const QString file = findCurriculumFile();
    QString error;
    if (file.isEmpty() || !m_curriculum.load(file, &error)) {
        QMessageBox::warning(this, tr("Learning Route"),
                             tr("The learning route content was not found. Set the PB_CONTENT_DIR environment variable "
                                "to the content folder, or install the content next to the program.")
                                 + (error.isEmpty() ? QString() : QStringLiteral("\n\n") + error));
        return false;
    }
    m_store.reset(new ProfileStore(profileDatabasePath()));
    if (!m_store->open(&error)) {
        QMessageBox::warning(this, tr("Learning Route"), tr("The profile database could not be opened:\n%1").arg(error));
        return false;
    }
    if (m_store->profiles().isEmpty())
        m_store->createProfile(tr("Student"), QStringLiteral("volwassene"));
    reloadProfiles();
    return true;
}

int GuiCourseDialog::currentProfileId() const
{
    return m_profileCombo->currentData().toInt();
}

Track GuiCourseDialog::currentTrack() const
{
    return static_cast<Track>(m_trackCombo->currentData().toInt());
}

QString GuiCourseDialog::selectedLevelId() const
{
    const QList<QTreeWidgetItem*> sel = m_levels->selectedItems();
    return sel.isEmpty() ? QString() : sel.first()->data(0, Qt::UserRole).toString();
}

void GuiCourseDialog::reloadProfiles()
{
    const int previous = currentProfileId();
    m_profileCombo->blockSignals(true);
    m_profileCombo->clear();
    for (const Profile& p : m_store->profiles())
        m_profileCombo->addItem(p.name, p.id);
    const int idx = m_profileCombo->findData(previous);
    m_profileCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    m_profileCombo->blockSignals(false);
    onProfileChanged();
}

void GuiCourseDialog::onProfileChanged()
{
    m_starsLabel->setText(tr("Stars: %1").arg(m_store->totalStars(currentProfileId())));
    fillLevels();
}

void GuiCourseDialog::onNewProfile()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("New profile"), tr("Name or nickname:"), QLineEdit::Normal,
                                               QString(), &ok).trimmed();
    if (!ok || name.isEmpty())
        return;
    const QStringList types = {tr("Child"), tr("Adult (beginner)"), tr("Returning player")};
    const QString chosen = QInputDialog::getItem(this, tr("New profile"), tr("Profile type:"), types, 1, false, &ok);
    if (!ok)
        return;
    const QString type = chosen == types[0] ? QStringLiteral("kind")
                         : chosen == types[2] ? QStringLiteral("terugkeerder") : QStringLiteral("volwassene");
    const int id = m_store->createProfile(name, type);
    reloadProfiles();
    m_profileCombo->setCurrentIndex(m_profileCombo->findData(id));
}

void GuiCourseDialog::fillLevels()
{
    m_levels->clear();
    const int profile = currentProfileId();
    bool unlocked = true;  // levels open up one after the other; nothing is ever taken away
    for (const Phase& phase : m_curriculum.phases()) {
        QTreeWidgetItem* phaseItem = new QTreeWidgetItem(m_levels, {tr("Phase %1: %2").arg(phase.id).arg(phase.name), QString()});
        phaseItem->setFlags(phaseItem->flags() & ~Qt::ItemIsSelectable);
        for (const QString& id : phase.levels) {
            const Level* lv = m_curriculum.level(id);
            if (!lv)
                continue;
            const int stars = m_store->levelStars(profile, id);
            const bool done = m_store->levelComplete(profile, id);
            // Never rely on colour alone: a status word and a symbol too.
            QString status = done ? QStringLiteral("✓ ") : (stars > 0 ? QStringLiteral("◐ ") : QString());
            QTreeWidgetItem* item = new QTreeWidgetItem(phaseItem, {status + id + QStringLiteral("  ") + lv->name,
                                                                    QStringLiteral("%1/9").arg(stars)});
            item->setData(0, Qt::UserRole, id);
            if (!unlocked && !done && stars == 0)
                item->setForeground(0, palette().brush(QPalette::Disabled, QPalette::Text));
            if (!done)
                unlocked = false;
        }
        phaseItem->setExpanded(true);
    }
    onLevelSelected();
}

void GuiCourseDialog::onLevelSelected()
{
    const Level* lv = m_curriculum.level(selectedLevelId());
    if (!lv) {
        m_levelInfo->setText(tr("Choose a level."));
        m_exercises->clear();
        return;
    }
    QString info = QStringLiteral("<b>%1 %2</b>").arg(lv->id, lv->name.toHtmlEscaped());
    if (!lv->tip.isEmpty())
        info += QStringLiteral("<br>") + lv->tip.toHtmlEscaped();
    if (!lv->complete)
        info += QStringLiteral("<br><i>") + tr("The music for this level is still being written.") + QStringLiteral("</i>");
    m_levelInfo->setText(info);
    fillExercises();
}

void GuiCourseDialog::onTrackChanged() { fillExercises(); }

void GuiCourseDialog::fillExercises()
{
    m_exercises->clear();
    const QString id = selectedLevelId();
    if (id.isEmpty())
        return;
    for (const Exercise& e : m_curriculum.exercisesFor(id, currentTrack())) {
        QListWidgetItem* it = new QListWidgetItem(QStringLiteral("%1%2  %3").arg(e.sublevel, QString::number(m_exercises->count() + 1),
                                                                                    e.name), m_exercises);
        it->setData(Qt::UserRole, e.id);
    }
    // phase 0 levels have one exercise on the fast track only
    if (m_exercises->count() == 0 && currentTrack() == Track::Supported)
        for (const Exercise& e : m_curriculum.exercisesFor(id, Track::Fast)) {
            QListWidgetItem* it = new QListWidgetItem(e.name, m_exercises);
            it->setData(Qt::UserRole, e.id);
        }
}

QString GuiCourseDialog::exercisePath(const Exercise& e, QString* problem) const
{
    const Level* lv = m_curriculum.level(e.level);
    if (!e.songId.isEmpty()) {
        const Song* song = m_curriculum.song(e.songId);
        const SongVersion* v = lv ? m_curriculum.versionFor(e.songId, lv->hand, lv->number()) : nullptr;
        if (!song || !v) {
            *problem = tr("There is no music for this exercise yet.");
            return QString();
        }
        // Only songs whose rights status is "vrij" are shipped; others are for developers only.
        if (!song->ships && qgetenv("PB_COURSE_DEV").isEmpty()) {
            *problem = tr("This song is still being checked and is not available yet.");
            return QString();
        }
        return m_curriculum.absolutePath(v->midi);
    }
    // generated reading exercises have their own file
    const QString generated = m_curriculum.absolutePath(
        QStringLiteral("midi/L%1/oefeningen/%2.mid").arg(lv ? lv->number() : 0, 2, 10, QLatin1Char('0')).arg(e.id));
    if (QFileInfo::exists(generated))
        return generated;
    *problem = tr("There is no music for this exercise yet.");
    return QString();
}

void GuiCourseDialog::startExercise(const Exercise& e)
{
    QString problem;
    const QString path = exercisePath(e, &problem);
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        QMessageBox::information(this, tr("Learning Route"), problem.isEmpty() ? tr("The music file was not found.") : problem);
        return;
    }
    ResumePoint rp;
    rp.level = e.level;
    rp.sublevel = e.sublevel;
    rp.track = e.track;
    rp.exercise = e.id;
    rp.lastSession = QDateTime::currentDateTimeUtc();
    m_store->saveResume(currentProfileId(), rp);
    m_settings->openSongFile(path);
    accept();  // back to the main window, which plays the exercise
}

void GuiCourseDialog::onPlay()
{
    QListWidgetItem* it = m_exercises->currentItem();
    if (!it) {
        QMessageBox::information(this, tr("Learning Route"), tr("Choose an exercise first."));
        return;
    }
    const QString id = it->data(Qt::UserRole).toString();
    for (const Exercise& e : m_curriculum.exercises())
        if (e.id == id) {
            startExercise(e);
            return;
        }
}

void GuiCourseDialog::onResume()
{
    const ResumePoint rp = m_store->resume(currentProfileId());
    QString levelId = rp.valid() ? rp.level : (m_curriculum.levels().isEmpty() ? QString() : m_curriculum.levels().first().id);
    // "Continue" starts at the first exercise of the first level that is not finished yet
    if (!rp.valid())
        for (const Level& l : m_curriculum.levels())
            if (!m_store->levelComplete(currentProfileId(), l.id) && l.phase >= 0) {
                levelId = l.id;
                break;
            }
    const Track track = rp.valid() ? rp.track : Track::Fast;
    const QList<Exercise> list = m_curriculum.exercisesFor(levelId, track);
    if (list.isEmpty()) {
        QMessageBox::information(this, tr("Learning Route"), tr("There is nothing to continue yet."));
        return;
    }
    for (const Exercise& e : list)
        if (!rp.valid() || e.id == rp.exercise) {
            startExercise(e);
            return;
        }
    startExercise(list.first());
}
