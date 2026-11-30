// Pico is drawn from code: every expression renders, looks different, and keeps its brand colours.
#include <QtTest>

#include "PicoArt.h"

using namespace pbcourse;

static bool hasColour(const QImage& img, const QColor& c, int tolerance = 12)
{
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x) {
            const QColor p = img.pixelColor(x, y);
            if (p.alpha() > 200 && qAbs(p.red() - c.red()) < tolerance && qAbs(p.green() - c.green()) < tolerance &&
                qAbs(p.blue() - c.blue()) < tolerance)
                return true;
        }
    return false;
}

class TstPico : public QObject
{
    Q_OBJECT
private slots:
    void every_expression_renders_something()
    {
        for (PicoExpression e : {PicoExpression::Greet, PicoExpression::Cheer, PicoExpression::Point, PicoExpression::Listen,
                                 PicoExpression::Think, PicoExpression::Cheerful, PicoExpression::Rest}) {
            const QImage img = renderPico(QSize(200, 260), e);
            int opaque = 0;
            for (int y = 0; y < img.height(); y += 4)
                for (int x = 0; x < img.width(); x += 4)
                    if (img.pixelColor(x, y).alpha() > 0)
                        ++opaque;
            QVERIFY2(opaque > 300, "an empty Pico");
        }
    }

    void dump_images_for_a_visual_check()
    {
        // run with PB_PICO_DUMP=<folder> to write one PNG per expression
        const QString dir = qEnvironmentVariable("PB_PICO_DUMP");
        if (dir.isEmpty())
            QSKIP("set PB_PICO_DUMP to write the images");
        int i = 0;
        QImage sheet(7 * 220, 280, QImage::Format_ARGB32_Premultiplied);
        sheet.fill(QColor("#F6F1E9"));
        QPainter p(&sheet);
        for (PicoExpression e : {PicoExpression::Greet, PicoExpression::Cheer, PicoExpression::Point, PicoExpression::Listen,
                                 PicoExpression::Think, PicoExpression::Cheerful, PicoExpression::Rest})
            paintPico(p, QRectF(i++ * 220 + 10, 10, 200, 260), e);
        p.end();
        QVERIFY(sheet.save(dir + QStringLiteral("/pico-sheet.png")));
    }

    void expressions_differ()
    {
        const QImage a = renderPico(QSize(200, 260), PicoExpression::Greet);
        const QImage b = renderPico(QSize(200, 260), PicoExpression::Cheer);
        const QImage c = renderPico(QSize(200, 260), PicoExpression::Rest);
        QVERIFY(a != b);
        QVERIFY(a != c);
        QVERIFY(b != c);
    }

    void uses_the_brand_colours()
    {
        const QImage img = renderPico(QSize(200, 260), PicoExpression::Greet);
        QVERIFY(hasColour(img, QColor("#3D5AFE")));     // blue body
        QVERIFY(hasColour(img, QColor("#FFB400")));     // yellow hands and shoes
        QVERIFY(hasColour(img, QColor("#E88FC0")));     // pink cheeks
        QVERIFY(hasColour(img, QColor("#FFFFFF")));     // white keys and eyes
    }

    void body_colour_can_be_chosen()
    {
        const QImage img = renderPico(QSize(200, 260), PicoExpression::Greet, picoColor(1));
        QVERIFY(hasColour(img, picoColor(1)));
        QVERIFY(!hasColour(img, QColor("#3D5AFE")));
    }

    void scales_to_any_size_and_keeps_the_aspect_ratio()
    {
        const QImage wide = renderPico(QSize(600, 260), PicoExpression::Greet);
        // the left and right margins stay empty because the figure is centred, not stretched
        QCOMPARE(wide.pixelColor(5, 130).alpha(), 0);
        QCOMPARE(wide.pixelColor(594, 130).alpha(), 0);
        QVERIFY(renderPico(QSize(40, 52), PicoExpression::Cheer).width() == 40);
    }

    void guide_modes_round_trip()
    {
        for (PicoMode m : {PicoMode::Many, PicoMode::Few, PicoMode::Off})
            QVERIFY(picoModeFromString(picoModeToString(m)) == m);
        QVERIFY(picoModeFromString(QStringLiteral("nonsense")) == PicoMode::Many);
        QCOMPARE(picoColor(5), picoColor(0));   // five colours, wraps around
    }
};

QTEST_GUILESS_MAIN(TstPico)
#include "tst_pico.moc"
