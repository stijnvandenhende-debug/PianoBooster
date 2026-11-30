// Writes screenshots of the new screens per theme and button size (docs/leerschema.md, task 5.5).
// Not a test: run it to look at the screens, or in CI to keep them as artefacts.
//   screenshots <output folder>        (QT_QPA_PLATFORM=offscreen works)
#include <QApplication>
#include <QDir>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QCheckBox>
#include <QComboBox>
#include <QTextStream>

#include "GuiHomeDialog.h"
#include "GuiFallingBars.h"
#include <QImage>
#include <QPainter>
#include "course/PicoArt.h"
#include "course/Theme.h"

using namespace pbcourse;

static void shot(QWidget& w, const QString& path)
{
    w.show();
    w.resize(w.sizeHint().expandedTo(QSize(560, 360)));
    QApplication::processEvents();
    w.grab().save(path);
}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    const QString out = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QDir::currentPath();
    QDir().mkpath(out);
    QTextStream log(stdout);

    struct Combo { ThemeId theme; ButtonSize size; const char* name; };
    const Combo combos[] = {{ThemeId::Light, ButtonSize::Large, "light-large"},
                            {ThemeId::Dark, ButtonSize::Large, "dark-large"},
                            {ThemeId::HighContrast, ButtonSize::Maximum, "highcontrast-maximum"},
                            {ThemeId::HighContrastYellow, ButtonSize::Maximum, "yellow-maximum"},
                            {ThemeId::Light, ButtonSize::ExtraLarge, "light-extralarge"}};
    for (const Combo& c : combos) {
        const Theme t = themeFor(c.theme);
        app.setStyle(QStringLiteral("Fusion"));
        app.setPalette(t.palette());
        app.setStyleSheet(t.styleSheet(c.size));
        {
            GuiHomeDialog home(QStringLiteral("Lotte"), false, PicoMode::Many, picoColor(0));
            shot(home, out + QStringLiteral("/home-adult-%1.png").arg(c.name));
        }
        {
            GuiHomeDialog home(QStringLiteral("Lotte"), true, PicoMode::Many, picoColor(0));
            shot(home, out + QStringLiteral("/home-child-%1.png").arg(c.name));
        }
        QWidget sample;   // a few common widgets, to judge the theme and the button size
        QVBoxLayout* l = new QVBoxLayout(&sample);
        l->addWidget(new QLabel(QStringLiteral("Preview: %1").arg(t.name)));
        l->addWidget(new QPushButton(QStringLiteral("Play")));
        l->addWidget(new QCheckBox(QStringLiteral("Light up the keys I have to play")));
        QComboBox* box = new QComboBox;
        box->addItems({QStringLiteral("Quick route"), QStringLiteral("Practice route")});
        l->addWidget(box);
        shot(sample, out + QStringLiteral("/sample-%1.png").arg(c.name));
        log << c.name << " problems: " << t.problems().join("; ") << "\n";
    }
    // falling bars (needs the content folder: screenshots <out> <content>)
    if (argc > 2) {
        const QString content = QString::fromLocal8Bit(argv[2]);
        struct Piece { const char* file; double position; const char* name; };
        const Piece pieces[] = {{"midi/L03/hot_cross_buns_rh.mid", 4.5, "bars-hot-cross-buns"},
                                {"midi/L28/canon_frere_jacques_beide.mid", 9.5, "bars-canon"},
                                {"midi/L34/drieklank_c_groot_beide.mid", 4.5, "bars-chords"}};
        for (ThemeId id : {ThemeId::Light, ThemeId::Dark, ThemeId::HighContrast}) {
            for (const Piece& piece : pieces) {
                GuiFallingBars bars;
                bars.setTheme(themeFor(id));
                bars.loadFile(content + QLatin1Char('/') + QString::fromLatin1(piece.file));
                QImage img(900, 360, QImage::Format_ARGB32_Premultiplied);
                QPainter p(&img);
                bars.paintAt(p, QRectF(0, 0, 900, 360), piece.position);
                p.end();
                img.save(out + QStringLiteral("/%1-%2.png").arg(QString::fromLatin1(piece.name), themeIdToString(id)));
            }
        }
    }
    return 0;
}
