// The falling-bars model: bars, fingers from the annotation, visibility window, keyboard layout.
#include <QtTest>

#include "FallingBarsModel.h"

using namespace pbcourse;

static QString content(const QString& rel) { return QStringLiteral(PB_CONTENT_DIR "/") + rel; }

class TstFallingBars : public QObject
{
    Q_OBJECT
private slots:
    void loads_notes_and_fingers()
    {
        FallingBarsModel m;
        QString error;
        QVERIFY2(m.load(content(QStringLiteral("midi/L03/hot_cross_buns_rh.mid")), &error), qPrintable(error));
        QCOMPARE(m.bars().size(), 17);
        QVERIFY(m.hasFingers());
        QCOMPARE(m.bars()[0].pitch, 64);
        QCOMPARE(m.bars()[0].finger, 3);
        QCOMPARE(m.bars()[1].finger, 2);
        QCOMPARE(m.bars()[2].finger, 1);
        QCOMPARE(m.bars()[2].length, 2.0);
        QVERIFY(m.bars()[0].rightHand);
        QCOMPARE(m.lowestPitch(), 60);
        QCOMPARE(m.highestPitch(), 64);
        QVERIFY(qAbs(m.totalQuarters() - 20.0) < 1e-9);
    }

    void two_hands_get_two_colours_and_their_own_fingers()
    {
        FallingBarsModel m;
        QVERIFY(m.load(content(QStringLiteral("midi/L28/canon_frere_jacques_beide.mid"))));
        int right = 0, left = 0;
        for (const Bar& b : m.bars())
            (b.rightHand ? right : left)++;
        QCOMPARE(right, 14);
        QCOMPARE(left, 14);
        QVERIFY(m.hasFingers());
        // the left hand rests for two bars (8 quarters) before it starts: the rest is empty space
        double firstLeft = 1e9;
        for (const Bar& b : m.bars())
            if (!b.rightHand) firstLeft = std::min(firstLeft, b.start);
        QCOMPARE(firstLeft, 8.0);
    }

    void chords_have_one_bar_per_note_with_their_own_fingers()
    {
        FallingBarsModel m;
        QVERIFY(m.load(content(QStringLiteral("midi/L34/drieklank_c_groot_beide.mid"))));
        QList<int> fingers;
        for (const Bar& b : m.bars())
            if (b.rightHand && b.start == 0) fingers << b.finger;
        QCOMPARE(fingers, (QList<int>{1, 3, 5}));
    }

    void visible_window_and_sounding_notes()
    {
        FallingBarsModel m;
        QVERIFY(m.load(content(QStringLiteral("midi/L03/hot_cross_buns_rh.mid"))));
        // at position 0 with 4 quarters ahead the first four notes (start 0, 1, 2 and 4) are in view
        const QList<Bar> v = m.visible(0, 4);
        QVERIFY(v.size() >= 3 && v.size() <= 5);
        for (const Bar& b : v) QVERIFY(b.start <= 4.0);
        QCOMPARE(m.sounding(0.5).size(), 1);
        QCOMPARE(m.sounding(0.5)[0].pitch, 64);
        QCOMPARE(m.sounding(3.5).size(), 1);            // the half note C4 (start 2, length 2) still sounds
        QVERIFY(m.visible(100, 4).isEmpty());           // after the end nothing is left
    }

    void bar_geometry_falls_towards_the_now_line()
    {
        Bar b;
        b.start = 4;
        b.length = 2;
        double top = 0, bottom = 0;
        QVERIFY(FallingBarsModel::barSpan(b, 0, 8, &top, &bottom));   // 4 quarters away, 8 visible: halfway up
        QVERIFY(qAbs(bottom - 0.5) < 1e-9);
        QVERIFY(qAbs(top - 0.25) < 1e-9);
        QVERIFY(FallingBarsModel::barSpan(b, 4, 8, &top, &bottom));   // now: the bar's lower edge is on the line
        QVERIFY(qAbs(bottom - 1.0) < 1e-9);
        QVERIFY(!FallingBarsModel::barSpan(b, 7, 8, &top, &bottom));  // already past
        QVERIFY(!FallingBarsModel::barSpan(b, -10, 8, &top, &bottom)); // far in the future
        QVERIFY(FallingBarsModel::barSpan(b, 5, 8, &top, &bottom));    // half played: clipped at the line
        QVERIFY(qAbs(bottom - 1.0) < 1e-9);
    }

    void keyboard_layout()
    {
        const QList<KeyBox> keys = FallingBarsModel::keyboard(60, 71);   // one octave C4..B4
        int whites = 0, blacks = 0;
        for (const KeyBox& k : keys) (k.black ? blacks : whites)++;
        QCOMPARE(whites, 7);
        QCOMPARE(blacks, 5);
        QVERIFY(qAbs(keys[0].width - 1.0 / 7) < 1e-9);
        // C#4 sits on the border between C4 and D4
        for (const KeyBox& k : keys)
            if (k.pitch == 61) QVERIFY(qAbs(k.x + k.width / 2 - 1.0 / 7) < 1e-9);
        // a range is widened to whole octaves: C3..G3 becomes C3..B3 (7 white keys)
        const QList<KeyBox> small = FallingBarsModel::keyboard(48, 55);
        int w = 0;
        for (const KeyBox& k : small) if (!k.black) ++w;
        QCOMPARE(w, 7);
    }

    void note_names()
    {
        QCOMPARE(FallingBarsModel::noteName(64, NameStyle::Letters), QStringLiteral("E"));
        QCOMPARE(FallingBarsModel::noteName(64, NameStyle::Solfege), QStringLiteral("mi"));
        QCOMPARE(FallingBarsModel::noteName(66, NameStyle::Solfege), QStringLiteral("fa#"));
        QVERIFY(FallingBarsModel::noteName(60, NameStyle::None).isEmpty());
    }

    void annotation_path()
    {
        QCOMPARE(FallingBarsModel::annotationPathFor(QStringLiteral("C:/x/content/midi/L03/a_b.mid")),
                 QStringLiteral("C:/x/content/annotaties/L03/a_b.json"));
        QVERIFY(FallingBarsModel::annotationPathFor(QStringLiteral("C:/music/song.mid")).isEmpty());
    }

    void a_file_without_annotation_still_loads()
    {
        FallingBarsModel m;
        QVERIFY(m.load(content(QStringLiteral("midi/L03/oefeningen/L03-3B-04.mid"))));
        QVERIFY(!m.hasFingers() || m.bars()[0].finger >= 0);
        QVERIFY(m.bars().size() > 3);
    }

    void missing_file_is_reported()
    {
        FallingBarsModel m;
        QString error;
        QVERIFY(!m.load(QStringLiteral("/nope.mid"), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!m.isLoaded());
    }
};

QTEST_GUILESS_MAIN(TstFallingBars)
#include "tst_fallingbars.moc"
