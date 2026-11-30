// SQLite profiles: separation of profiles, migrations, items, export.
#include <QtTest>

#include "ProfileStore.h"

using namespace pbcourse;

class TstProfileStore : public QObject
{
    Q_OBJECT
private slots:
    void creates_and_migrates()
    {
        ProfileStore s(QStringLiteral(":memory:"));
        QString error;
        QVERIFY2(s.open(&error), qPrintable(error));
        QCOMPARE(s.schemaVersion(), ProfileStore::currentSchemaVersion());
        QVERIFY(s.profiles().isEmpty());
    }

    void persists_after_reopen()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("p.sqlite"));
        int id = 0;
        {
            ProfileStore s(path);
            QVERIFY(s.open());
            id = s.createProfile(QStringLiteral("Lotte"), QStringLiteral("kind"));
            SublevelProgress p;
            p.level = QStringLiteral("3");
            p.sublevel = QStringLiteral("A");
            p.stars = 2;
            p.lastScore = 88;
            p.attempts = 4;
            QVERIFY(s.saveSublevelProgress(id, p));
        }
        ProfileStore s(path);
        QVERIFY(s.open());
        QCOMPARE(s.profiles().size(), 1);
        QCOMPARE(s.profiles().first().name, QStringLiteral("Lotte"));
        QVERIFY(s.profiles().first().childMode);
        QCOMPARE(s.sublevelProgress(id, QStringLiteral("3"), QStringLiteral("A")).stars, 2);
    }

    void profiles_are_strictly_separated()
    {
        ProfileStore s(QStringLiteral(":memory:"));
        QVERIFY(s.open());
        const int a = s.createProfile(QStringLiteral("Lotte"));
        const int b = s.createProfile(QStringLiteral("Papa"));
        SublevelProgress p;
        p.level = QStringLiteral("1");
        p.sublevel = QStringLiteral("A");
        p.stars = 3;
        s.saveSublevelProgress(a, p);
        QCOMPARE(s.totalStars(a), 3);
        QCOMPARE(s.totalStars(b), 0);
        ItemStat st;
        st.update(true, 0.5, false);
        s.saveItemStat(a, QStringLiteral("noot"), QStringLiteral("F4"), st, QDate(2026, 12, 1));
        QCOMPARE(s.itemStat(b, QStringLiteral("noot"), QStringLiteral("F4")).attempts, 0);
        QCOMPARE(s.itemStat(a, QStringLiteral("noot"), QStringLiteral("F4")).attempts, 1);
        s.setPreference(a, QStringLiteral("thema"), QStringLiteral("donker"));
        QCOMPARE(s.preference(b, QStringLiteral("thema"), QStringLiteral("licht")), QStringLiteral("licht"));
        QCOMPARE(s.preference(a, QStringLiteral("thema")), QStringLiteral("donker"));
    }

    void level_badge_needs_three_sublevel_stars()
    {
        ProfileStore s(QStringLiteral(":memory:"));
        QVERIFY(s.open());
        const int id = s.createProfile(QStringLiteral("x"));
        for (const char* sub : {"A", "B"}) {
            SublevelProgress p;
            p.level = QStringLiteral("3");
            p.sublevel = QString::fromLatin1(sub);
            p.stars = 1;
            s.saveSublevelProgress(id, p);
        }
        QVERIFY(!s.levelComplete(id, QStringLiteral("3")));
        SublevelProgress c;
        c.level = QStringLiteral("3");
        c.sublevel = QStringLiteral("C");
        c.stars = 1;
        s.saveSublevelProgress(id, c);
        QVERIFY(s.levelComplete(id, QStringLiteral("3")));
        QCOMPARE(s.levelStars(id, QStringLiteral("3")), 3);
    }

    void resume_point()
    {
        ProfileStore s(QStringLiteral(":memory:"));
        QVERIFY(s.open());
        const int id = s.createProfile(QStringLiteral("x"));
        QVERIFY(!s.resume(id).valid());
        ResumePoint rp;
        rp.level = QStringLiteral("4");
        rp.sublevel = QStringLiteral("B");
        rp.track = Track::Supported;
        rp.exercise = QStringLiteral("L04-4B-03");
        QVERIFY(s.saveResume(id, rp));
        const ResumePoint r = s.resume(id);
        QCOMPARE(r.level, QStringLiteral("4"));
        QVERIFY(r.track == Track::Supported);
        QCOMPARE(r.exercise, QStringLiteral("L04-4B-03"));
    }

    void attempts_events_and_due_items()
    {
        ProfileStore s(QStringLiteral(":memory:"));
        QVERIFY(s.open());
        const int id = s.createProfile(QStringLiteral("x"));
        const int attempt = s.recordAttempt(id, QStringLiteral("L03-3B-04"), 60, 88.0, 2);
        QVERIFY(attempt > 0);
        QList<NoteEvent> events;
        for (int i = 0; i < 1000; ++i) {
            NoteEvent e;
            e.sequence = i;
            e.hand = QStringLiteral("RH");
            e.expectedNote = 60;
            e.playedNote = 60;
            events.append(e);
        }
        QVERIFY(s.recordEvents(attempt, id, events));
        QCOMPARE(s.eventCount(attempt), 1000);
        QCOMPARE(s.attemptCount(id), 1);
        QCOMPARE(s.practiceDays(id).size(), 1);

        ItemStat st;
        st.update(true, 0.5, false);
        s.saveItemStat(id, QStringLiteral("noot"), QStringLiteral("F4"), st, QDate(2026, 11, 30));
        s.saveItemStat(id, QStringLiteral("noot"), QStringLiteral("G4"), st, QDate(2026, 12, 25));
        const QList<ItemKey> due = s.dueItems(id, QDate(2026, 12, 1));
        QCOMPARE(int(due.size()), 1);
        QCOMPARE(QString::fromStdString(due.first().second), QStringLiteral("F4"));
    }

    void delete_removes_everything()
    {
        ProfileStore s(QStringLiteral(":memory:"));
        QVERIFY(s.open());
        const int id = s.createProfile(QStringLiteral("x"));
        const int attempt = s.recordAttempt(id, QStringLiteral("e"), 60, 50, 0);
        NoteEvent e;
        s.recordEvents(attempt, id, {e});
        s.setPreference(id, QStringLiteral("k"), QStringLiteral("v"));
        ItemStat st;
        st.update(false, 1, false);
        s.saveItemStat(id, QStringLiteral("noot"), QStringLiteral("C4"), st, QDate());
        QVERIFY(s.deleteProfile(id));
        QVERIFY(s.profiles().isEmpty());
        QCOMPARE(s.attemptCount(id), 0);
        QCOMPARE(s.eventCount(attempt), 0);
        QVERIFY(s.allItemStats(id).empty());
        QCOMPARE(s.preference(id, QStringLiteral("k"), QStringLiteral("none")), QStringLiteral("none"));
    }

    void imports_are_stored_per_profile()
    {
        ProfileStore s(QStringLiteral(":memory:"));
        QVERIFY(s.open());
        const int a = s.createProfile(QStringLiteral("Lotte"));
        const int b = s.createProfile(QStringLiteral("Papa"));
        ProfileStore::ImportRecord r;
        r.hash = QStringLiteral("abc");
        r.title = QStringLiteral("My song");
        r.settingsJson = QStringLiteral("{\"difficulty\":1}");
        r.midiPath = QStringLiteral("/x/song.mid");
        QVERIFY(s.recordImport(a, r));
        QCOMPARE(s.imports(a).size(), 1);
        QCOMPARE(s.imports(a).first().title, QStringLiteral("My song"));
        QCOMPARE(s.imports(b).size(), 0);
        QVERIFY(s.recordImport(a, r));              // the same file with the same settings is one entry
        QCOMPARE(s.imports(a).size(), 1);
        QVERIFY(s.deleteProfile(a));
        QCOMPARE(s.imports(a).size(), 0);
    }

    void reopening_keeps_the_data_at_the_current_version()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("old.sqlite"));
        {
            ProfileStore s(path);
            QVERIFY(s.open());
            s.createProfile(QStringLiteral("Old"));
        }
        ProfileStore again(path);
        QVERIFY(again.open());
        QCOMPARE(again.schemaVersion(), 2);
        QCOMPARE(again.profiles().size(), 1);   // data survives the upgrade
    }

    void export_json_and_csv()
    {
        ProfileStore s(QStringLiteral(":memory:"));
        QVERIFY(s.open());
        const int id = s.createProfile(QStringLiteral("Lotte"), QStringLiteral("kind"));
        s.recordAttempt(id, QStringLiteral("L01-1A-01"), 60, 90, 2);
        const QJsonObject o = s.exportProfile(id);
        QCOMPARE(o.value(QStringLiteral("naam")).toString(), QStringLiteral("Lotte"));
        QVERIFY(s.exportAttemptsCsv(id).contains(QStringLiteral("L01-1A-01")));
    }
};

QTEST_MAIN(TstProfileStore)
#include "tst_profilestore.moc"
