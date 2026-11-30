// Loads the generated content/curriculum/curriculum.json (run `python -m pbtool build` first).
#include <QtTest>

#include "Curriculum.h"

using namespace pbcourse;

class TstCurriculum : public QObject
{
    Q_OBJECT
    Curriculum cur;

private slots:
    void initTestCase()
    {
        QString error;
        QVERIFY2(cur.load(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), &error), qPrintable(error));
    }

    void structure()
    {
        QCOMPARE(cur.phases().size(), 8);
        QCOMPARE(cur.levels().size(), 68);  // 8 preparation levels (0.1-0.8) and levels 1-60
        QVERIFY(cur.level(QStringLiteral("0.1")) != nullptr);
        QVERIFY(cur.level(QStringLiteral("60")) != nullptr);
        QVERIFY(cur.level(QStringLiteral("61")) == nullptr);
        QCOMPARE(cur.nextLevel(QStringLiteral("0.8"))->id, QStringLiteral("1"));
        QCOMPARE(cur.previousLevel(QStringLiteral("1"))->id, QStringLiteral("0.8"));
        QVERIFY(cur.nextLevel(QStringLiteral("60")) == nullptr);
    }

    void level3_matches_the_document()
    {
        const Level* l = cur.level(QStringLiteral("3"));
        QVERIFY(l);
        QCOMPARE(l->hand, QStringLiteral("RH"));
        QCOMPARE(l->newNotes, QList<int>{64});
        QCOMPARE(l->knownNotes, (QList<int>{60, 62, 64}));
        QCOMPARE(l->startTempo, 60);
        QCOMPARE(l->startTempoSupported, 45);
        QVERIFY(l->complete);
        QCOMPARE(l->songs, (QStringList{QStringLiteral("hot-cross-buns"), QStringLiteral("au-clair-de-la-lune")}));
    }

    void both_tracks()
    {
        QCOMPARE(cur.exercisesFor(QStringLiteral("3"), Track::Fast).size(), 12);
        QCOMPARE(cur.exercisesFor(QStringLiteral("3"), Track::Supported).size(), 23);
        QCOMPARE(cur.exercisesFor(QStringLiteral("3"), Track::Supported, QStringLiteral("A")).size(), 7);
        const QList<Exercise> sup = cur.exercisesFor(QStringLiteral("3"), Track::Supported, QStringLiteral("B"));
        QCOMPARE(sup.at(5).id, QStringLiteral("L03-3B-06"));
        QCOMPARE(sup.at(5).songId, QStringLiteral("hot-cross-buns"));
        QVERIFY(sup.at(5).optionalForFastTrack);
        QVERIFY(!sup.at(5).pieces.isEmpty());
    }

    void songs_and_rights()
    {
        const Song* hcb = cur.song(QStringLiteral("hot-cross-buns"));
        QVERIFY(hcb);
        QVERIFY(hcb->ships);
        const Song* hb = cur.song(QStringLiteral("happy-birthday"));
        QVERIFY(hb);
        QVERIFY(!hb->ships);  // rights status "onzeker": not shipped until checked
        const SongVersion* v = cur.versionFor(QStringLiteral("hot-cross-buns"), QStringLiteral("RH"), 3);
        QVERIFY(v);
        QVERIFY(QFile::exists(cur.absolutePath(v->midi)));
        QVERIFY(QFile::exists(cur.absolutePath(v->annotation)));
        // a left-hand version appears only from level 21
        QVERIFY(cur.versionFor(QStringLiteral("hot-cross-buns"), QStringLiteral("LH"), 20) == nullptr);
        QVERIFY(cur.versionFor(QStringLiteral("hot-cross-buns"), QStringLiteral("LH"), 21) != nullptr);
    }

    void missing_file_is_reported()
    {
        Curriculum c;
        QString error;
        QVERIFY(!c.load(QStringLiteral("/does/not/exist.json"), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!c.isLoaded());
    }
};

QTEST_APPLESS_MAIN(TstCurriculum)
#include "tst_curriculum.moc"
