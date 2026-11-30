// The C++ MIDI reader/writer against the files written by tools/pbtool (the Python writer).
#include <QtTest>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "SmfReader.h"

using namespace pbcourse;

class TstSmf : public QObject
{
    Q_OBJECT

    static QString content(const QString& rel) { return QStringLiteral(PB_CONTENT_DIR "/") + rel; }

private slots:
    void reads_a_python_written_melody()
    {
        MidiSong s;
        QString error;
        QVERIFY2(readSmfFile(content(QStringLiteral("midi/L03/hot_cross_buns_rh.mid")), &s, &error), qPrintable(error));
        QCOMPARE(s.ticksPerQuarter, 480);
        QCOMPARE(s.notes.size(), 17);
        QCOMPARE(s.notes.first().pitch, 64);   // E4
        QCOMPARE(s.notes.first().length, 480);
        QCOMPARE(s.beatsPerBar(), 4);
        QVERIFY(qAbs(s.bpm() - 60.0) < 0.5);
        QVERIFY(qAbs(s.quartersPerBar() - 4.0) < 1e-9);
    }

    void notes_match_the_annotation_files()
    {
        const QStringList files = {QStringLiteral("L03/hot_cross_buns_rh"), QStringLiteral("L21/ode_to_joy_lh"),
                                   QStringLiteral("L34/drieklank_c_groot_beide"), QStringLiteral("L48/toonladder_c_twee_octaven_beide"),
                                   QStringLiteral("L59/blues_in_c_beide")};
        for (const QString& f : files) {
            MidiSong s;
            QString error;
            QVERIFY2(readSmfFile(content(QStringLiteral("midi/") + f + QStringLiteral(".mid")), &s, &error), qPrintable(f + error));
            QFile ann(content(QStringLiteral("annotaties/") + f + QStringLiteral(".json")));
            QVERIFY(ann.open(QIODevice::ReadOnly));
            const QJsonArray notes = QJsonDocument::fromJson(ann.readAll()).object().value(QStringLiteral("noten")).toArray();
            QList<int> a, b;
            for (const MidiNote& n : s.notes) a << n.pitch;
            for (const QJsonValue& v : notes) b << v.toObject().value(QStringLiteral("midi")).toInt();
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            QCOMPARE(a, b);
        }
    }

    void chords_start_together_and_two_hands_use_two_channels()
    {
        MidiSong s;
        QVERIFY(readSmfFile(content(QStringLiteral("midi/L34/drieklank_c_groot_beide.mid")), &s));
        QSet<int> channels;
        QList<int> firstChord;
        for (const MidiNote& n : s.notes) {
            channels.insert(n.channel);
            if (n.start == 0 && n.channel == 0) firstChord << n.pitch;
        }
        QCOMPARE(channels, (QSet<int>{0, 1}));
        QCOMPARE(firstChord, (QList<int>{60, 64, 67}));
    }

    void pedal_events_are_read()
    {
        MidiSong s;
        QVERIFY(readSmfFile(content(QStringLiteral("midi/L49/pedaal_akkoordwissel_beide.mid")), &s));
        int downs = 0, ups = 0;
        for (const PedalEvent& p : s.pedal) (p.value >= 64 ? downs : ups)++;
        QCOMPARE(downs, 4);
        QCOMPARE(ups, 4);
    }

    void three_four_and_six_eight_time_signatures()
    {
        MidiSong s;
        QVERIFY(readSmfFile(content(QStringLiteral("midi/L51/zes_achtste_maat_beide.mid")), &s));
        QCOMPARE(s.beatsPerBar(), 6);
        QCOMPARE(s.beatUnit(), 8);
        QVERIFY(qAbs(s.quartersPerBar() - 3.0) < 1e-9);
    }

    void write_then_read_round_trips()
    {
        SmfTrack rh;
        rh.name = QStringLiteral("RH");
        rh.channel = 0;
        rh.notes = {{0, 480, 60, 80, 0, 0}, {480, 480, 64, 80, 0, 0}, {960, 960, 67, 80, 0, 0}};
        rh.pedal = {{10, 900}};
        SmfTrack lh;
        lh.name = QStringLiteral("LH");
        lh.channel = 1;
        lh.notes = {{0, 1920, 48, 70, 1, 1}};
        const QByteArray data = writeSmf({rh, lh}, 480, 90, 3, 4, QStringLiteral("test"));
        MidiSong s;
        QString error;
        QVERIFY2(readSmf(data, &s, &error), qPrintable(error));
        QCOMPARE(s.notes.size(), 4);
        QCOMPARE(s.beatsPerBar(), 3);
        QVERIFY(qAbs(s.bpm() - 90.0) < 0.5);
        QCOMPARE(s.pedal.size(), 2);
        QCOMPARE(s.notes[0].pitch, 48);          // sorted by start, then pitch
        QCOMPARE(s.notes.last().length, 960);
    }

    void rejects_garbage_and_survives_every_truncation()
    {
        MidiSong s;
        QString error;
        QVERIFY(!readSmf(QByteArray("hello world, this is not midi"), &s, &error));
        QVERIFY(!error.isEmpty());
        MidiSong good;
        QVERIFY(readSmfFile(content(QStringLiteral("midi/L34/drieklank_c_groot_beide.mid")), &good));
        QFile f(content(QStringLiteral("midi/L34/drieklank_c_groot_beide.mid")));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray bytes = f.readAll();
        for (int cut = 0; cut < bytes.size(); ++cut) {
            MidiSong t;
            readSmf(bytes.left(cut), &t, nullptr);   // must not crash; the result does not matter
        }
    }

    void survives_random_bit_flips()
    {
        QFile f(content(QStringLiteral("midi/L59/blues_in_c_beide.mid")));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray good = f.readAll();
        quint32 seed = 12345;
        auto next = [&seed]() { seed = seed * 1664525u + 1013904223u; return seed >> 8; };
        for (int i = 0; i < 3000; ++i) {
            QByteArray data = good;
            for (int k = 0; k < 1 + int(next() % 4); ++k)
                data[int(next() % quint32(data.size()))] = char(next() & 0xFF);
            MidiSong s;
            readSmf(data, &s, nullptr);
        }
    }
};

QTEST_GUILESS_MAIN(TstSmf)
#include "tst_smf.moc"
