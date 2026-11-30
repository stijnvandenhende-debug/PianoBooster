// Beat events of the bar counter (used by the metronome) and the start-bar tick offset (issue #352).
#include <QtTest>

#include "Bar.h"
#include "MidiFile.h"
#include "Draw.h"

// StavePosition.cpp (pulled in by MidiTrack) refers to this static of the OpenGL drawing class; the
// test does not link Draw.cpp, so it provides the variable itself.
int CDraw::m_forceCompileRedraw = 0;

class TstBar : public QObject
{
    Q_OBJECT

    static qint64 oneBeat(CBar& bar) { return bar.getBeatLength() * SPEED_ADJUST_FACTOR + 1; }

private slots:
    void every_beat_sets_the_beat_bit_and_the_first_beat_is_number_zero()
    {
        CBar bar;
        bar.reset();
        bar.setTimeSig(4, 4);
        QList<int> beats;
        int newBars = 0;
        for (int i = 0; i < 8; ++i) {
            bar.addDeltaTime(oneBeat(bar));
            const eventBits_t bits = bar.readEventBits();
            QVERIFY((bits & EVENT_BITS_newBeat) != 0);
            if ((bits & EVENT_BITS_newBarNumber) != 0)
                ++newBars;
            beats << bar.getBeatNumber();
        }
        QCOMPARE(beats, (QList<int>{1, 2, 3, 0, 1, 2, 3, 0}));  // 0 = first beat of a bar: accent
        QCOMPARE(newBars, 2);
    }

    void no_beat_before_a_full_beat_has_passed()
    {
        CBar bar;
        bar.reset();
        bar.setTimeSig(3, 4);
        bar.addDeltaTime(bar.getBeatLength() * SPEED_ADJUST_FACTOR / 2);
        QCOMPARE(int(bar.readEventBits() & EVENT_BITS_newBeat), 0);
    }

    void three_four_has_three_beats_per_bar()
    {
        CBar bar;
        bar.reset();
        bar.setTimeSig(3, 4);
        QList<int> beats;
        for (int i = 0; i < 6; ++i) {
            bar.addDeltaTime(oneBeat(bar));
            bar.readEventBits();
            beats << bar.getBeatNumber();
        }
        QCOMPARE(beats, (QList<int>{1, 2, 0, 1, 2, 0}));
    }

    void start_bar_offset_keeps_the_fraction()
    {
        // issue #352: the tick offset to "Start Bar" must not drop the fractional part of the bar
        CBar bar;
        bar.reset();
        bar.setTimeSig(4, 4);
        bar.setPlayFromBar(2.5);
        const qint64 ticks = bar.goToBarNumer();
        const double expected = 2.5 * bar.getBeatLength() * SPEED_ADJUST_FACTOR;
        QVERIFY(qAbs(double(ticks) - expected) <= bar.getBeatLength() * SPEED_ADJUST_FACTOR);
        QVERIFY(ticks > 2 * bar.getBeatLength() * SPEED_ADJUST_FACTOR);
    }
};

QTEST_MAIN(TstBar)
#include "tst_bar.moc"
