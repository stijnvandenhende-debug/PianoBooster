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

bool GuiCourseDialog::openSession(CourseSession* session, QWidget* parent)
{
    if (session->isOpen())
        return true;
    const QString file = findCurriculumFile();
    QString error;
    if (file.isEmpty()) {
        QMessageBox::warning(parent, tr("Learning Route"),
                             tr("The learning route content was not found. Set the PB_CONTENT_DIR environment variable "
                                "to the content folder, or install the content next to the program."));
        return false;
    }
    if (!session->open(file, profileDatabasePath(), &error)) {
        QMessageBox::warning(parent, tr("Learning Route"), tr("The learning route could not be opened:\n%1").arg(error));
        return false;
    }
    return true;
}

bool GuiCourseDialog::startExercise(QWidget* parent, CSettings* settings, CourseSession* session, const Exercise& e)
{
    CourseSession::MusicProblem problem;
    const QString path = session->musicPath(e, &problem, !qgetenv("PB_COURSE_DEV").isEmpty());
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        QString why = tr("The music file was not found.");
        if (problem == CourseSession::MusicProblem::NoMusic)
            why = tr("There is no music for this exercise yet.");
        else if (problem == CourseSession::MusicProblem::NotAvailable)
            why = tr("This song is still being checked and is not available yet.");
        QMessageBox::information(parent, tr("Learning Route"), why);
        return false;
    }
    const Level* lv = session->curriculum().level(e.level);
    session->begin(e, lv ? (e.track == Track::Supported ? lv->startTempoSupported : lv->startTempo) : 60);
    settings->openSongFile(path);
    return true;
}

GuiCourseDialog::ResultChoice GuiCourseDialog::showResult(QWidget* parent, const CourseSession& session, const Outcome& o,
                                                           PicoMode pico, const QColor& picoColor)
{
    QMessageBox box(parent);
    box.setWindowTitle(tr("Learning Route"));
    // stars as symbols AND words: colour is never the only signal
    const QString starText = QString(o.stars, QChar(0x2605)) + QString(3 - o.stars, QChar(0x2606));
    QString headline = o.stars >= 3 ? tr("Well done!") : o.stars == 2 ? tr("Good job!") : o.stars == 1 ? tr("Nice try!")
                                                                                                      : tr("Let's practise this a bit more.");
    QString tip;
    if (o.levelComplete)
        tip = tr("You finished this level!");
    else if (o.sublevelStarEarned)
        tip = tr("You earned a star for this part.");
    else if (o.trackChanged && o.track == Track::Supported)
        tip = tr("Let's take the practice route for a while. Small steps work!");
    else if (o.trackChanged)
        tip = tr("You are doing great: back to the quick route.");
    else if (o.offerSkipSublevel)
        tip = tr("You can skip this part and come back to it later if you like.");
    else if (o.repeat)
        tip = tr("Let's try this one more time, a little slower.");
    else if (o.passed)
        tip = tr("On to the next one!");
    box.setText(QStringLiteral("<h2>%1</h2><p style='font-size:28pt'>%2</p><p>%3</p><p>%4%</p>")
                    .arg(headline.toHtmlEscaped(), starText, tip.toHtmlEscaped()).arg(qRound(o.score)));
    if (pico != PicoMode::Off) {  // Pico cheers after a good result and encourages gently otherwise
        const PicoExpression e = o.stars >= 2 ? PicoExpression::Cheer : (o.stars == 1 ? PicoExpression::Cheerful : PicoExpression::Think);
        const QSize size = pico == PicoMode::Many ? QSize(120, 156) : QSize(72, 94);
        box.setIconPixmap(QPixmap::fromImage(renderPico(size, e, picoColor)));
    }
    QPushButton* next = nullptr;
    QPushButton* again = nullptr;
    if (!o.nextExerciseId.isEmpty() && !o.repeat) {
        next = box.addButton(tr("Next"), QMessageBox::AcceptRole);
        again = box.addButton(tr("Play again"), QMessageBox::ActionRole);
    } else {
        again = box.addButton(o.repeat ? tr("Try again") : tr("Play again"), QMessageBox::AcceptRole);
    }
    QPushButton* stop = box.addButton(tr("Stop for now"), QMessageBox::RejectRole);
    box.setDefaultButton(next ? next : again);
    box.exec();
    Q_UNUSED(session);
    if (box.clickedButton() == next)
        return ResultChoice::Next;
    if (box.clickedButton() == again)
        return ResultChoice::TryAgain;
    Q_UNUSED(stop);
    return ResultChoice::Stop;
}

bool GuiCourseDialog::init(CSettings* settings, CourseSession* session)
{
    m_settings = settings;
    m_session = session;
    if (!m_session || !m_session->isOpen())
        return false;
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
    const int previous = m_session->profile();
    m_profileCombo->blockSignals(true);
    m_profileCombo->clear();
    for (const Profile& p : m_session->store().profiles())
        m_profileCombo->addItem(p.name, p.id);
    const int idx = m_profileCombo->findData(previous);
    m_profileCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    m_profileCombo->blockSignals(false);
    onProfileChanged();
}

void GuiCourseDialog::onProfileChanged()
{
    m_session->setProfile(currentProfileId());
    m_starsLabel->setText(tr("Stars: %1").arg(m_session->store().totalStars(currentProfileId())));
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
    const int id = m_session->store().createProfile(name, type);
    m_session->setProfile(id);
    reloadProfiles();
}

void GuiCourseDialog::fillLevels()
{
    m_levels->clear();
    const int profile = currentProfileId();
    for (const Phase& phase : m_session->curriculum().phases()) {
        QTreeWidgetItem* phaseItem = new QTreeWidgetItem(m_levels, {tr("Phase %1: %2").arg(phase.id).arg(phase.name), QString()});
        phaseItem->setFlags(phaseItem->flags() & ~Qt::ItemIsSelectable);
        for (const QString& id : phase.levels) {
            const Level* lv = m_session->curriculum().level(id);
            if (!lv)
                continue;
            const int stars = m_session->store().levelStars(profile, id);
            const bool done = m_session->levelDone(id);
            // Never rely on colour alone: a symbol too.
            const QString status = done ? QStringLiteral("✓ ") : (stars > 0 ? QStringLiteral("◐ ") : QString());
            QTreeWidgetItem* item = new QTreeWidgetItem(phaseItem, {status + id + QStringLiteral("  ") + lv->name,
                                                                    QStringLiteral("%1").arg(stars)});
            item->setData(0, Qt::UserRole, id);
        }
        phaseItem->setExpanded(true);
    }
    onLevelSelected();
}

void GuiCourseDialog::onLevelSelected()
{
    const Level* lv = m_session->curriculum().level(selectedLevelId());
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
    QList<Exercise> list = m_session->curriculum().exercisesFor(id, currentTrack());
    if (list.isEmpty())  // phase 0 has one track
        list = m_session->curriculum().exercisesFor(id, Track::Fast);
    int nr = 0;
    for (const Exercise& e : list) {
        QListWidgetItem* it = new QListWidgetItem(QStringLiteral("%1%2  %3").arg(e.sublevel).arg(++nr).arg(e.name), m_exercises);
        it->setData(Qt::UserRole, e.id);
    }
}

void GuiCourseDialog::onPlay()
{
    QListWidgetItem* it = m_exercises->currentItem();
    if (!it) {
        QMessageBox::information(this, tr("Learning Route"), tr("Choose an exercise first."));
        return;
    }
    const QString id = it->data(Qt::UserRole).toString();
    for (const Exercise& e : m_session->curriculum().exercises())
        if (e.id == id) {
            if (startExercise(this, m_settings, m_session, e))
                accept();  // back to the main window, which plays the exercise
            return;
        }
}

bool GuiCourseDialog::resume(QWidget* parent, CSettings* settings, CourseSession* session)
{
    // Every start (and after a pause of more than an hour) begins with a short warm-up on the previous level.
    const Exercise* e = nullptr;
    if (session->prepareWarmup(QDateTime::currentDateTimeUtc())) {
        QMessageBox box(parent);
        box.setWindowTitle(tr("Learning Route"));
        box.setText(tr("Shall we start with a short warm-up game? It takes a few minutes."));
        QPushButton* go = box.addButton(tr("Yes, let's go"), QMessageBox::AcceptRole);
        QPushButton* skip = box.addButton(tr("Skip it today"), QMessageBox::RejectRole);
        box.setDefaultButton(go);
        box.exec();
        if (box.clickedButton() == skip)
            session->skipWarmup();
        else
            e = session->warmupNext();
    }
    if (!e)
        e = session->resumeExercise();
    if (!e) {
        QMessageBox::information(parent, tr("Learning Route"), tr("There is nothing to continue yet."));
        return false;
    }
    if (startExercise(parent, settings, session, *e))
        return true;
    if (session->warmupActive())
        session->skipWarmup();  // the warm-up music is missing: do not get stuck
    return false;
}

void GuiCourseDialog::onResume()
{
    if (resume(this, m_settings, m_session))
        accept();
}
