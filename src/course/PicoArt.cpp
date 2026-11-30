/*!
    @file           PicoArt.cpp

    @brief          See PicoArt.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see PicoArt.h).
*/

#include "PicoArt.h"

#include <QPainterPath>
#include <cmath>

namespace pbcourse {

PicoMode picoModeFromString(const QString& s)
{
    if (s == QLatin1String("few")) return PicoMode::Few;
    if (s == QLatin1String("off")) return PicoMode::Off;
    return PicoMode::Many;
}

QString picoModeToString(PicoMode m)
{
    switch (m) {
    case PicoMode::Few: return QStringLiteral("few");
    case PicoMode::Off: return QStringLiteral("off");
    case PicoMode::Many: break;
    }
    return QStringLiteral("many");
}

QColor picoColor(int index)
{
    static const char* colours[] = {"#3D5AFE", "#2EAD6B", "#E8590C", "#9C36B5", "#0C8599"};
    return QColor(colours[((index % 5) + 5) % 5]);
}

namespace {

void star(QPainter& p, QPointF c, double r, const QColor& colour)
{
    QPainterPath path;
    for (int i = 0; i < 10; ++i) {
        const double angle = -M_PI / 2 + i * M_PI / 5;
        const double rr = (i % 2 == 0) ? r : r * 0.45;
        const QPointF pt(c.x() + rr * std::cos(angle), c.y() + rr * std::sin(angle));
        if (i == 0)
            path.moveTo(pt);
        else
            path.lineTo(pt);
    }
    path.closeSubpath();
    p.setPen(Qt::NoPen);
    p.setBrush(colour);
    p.drawPath(path);
}

void arm(QPainter& p, QPointF shoulder, QPointF hand, const QColor& body, const QColor& handColour, bool bendUp)
{
    QPainterPath path(shoulder);
    const QPointF mid((shoulder.x() + hand.x()) / 2, (shoulder.y() + hand.y()) / 2 + (bendUp ? -14 : 14));
    path.quadTo(mid, hand);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(body.darker(130), 9, Qt::SolidLine, Qt::RoundCap));
    p.drawPath(path);
    p.setPen(Qt::NoPen);
    p.setBrush(handColour);
    p.drawEllipse(hand, 9, 9);
}

} // namespace

// The figure is drawn in a 200 x 260 design space and scaled to the target rectangle.
void paintPico(QPainter& p, const QRectF& target, PicoExpression expr, const QColor& bodyColour, bool pointLeft)
{
    const double sx = target.width() / 200.0, sy = target.height() / 260.0;
    const double s = std::min(sx, sy);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.translate(target.center().x() - 100 * s, target.center().y() - 130 * s);
    p.scale(s, s);

    const QColor yellow("#FFB400");
    const QColor dark = bodyColour.darker(150);
    const QColor white("#FFFFFF");

    // legs and shoes
    p.setPen(QPen(dark, 9, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(80, 212), QPointF(80, 236));
    p.drawLine(QPointF(120, 212), QPointF(120, 236));
    p.setPen(Qt::NoPen);
    p.setBrush(yellow);
    p.drawEllipse(QPointF(76, 242), 20, 8);
    p.drawEllipse(QPointF(124, 242), 20, 8);

    // arms (behind the body)
    switch (expr) {
    case PicoExpression::Cheer:
    case PicoExpression::Cheerful:
        arm(p, QPointF(48, 140), QPointF(22, 78), bodyColour, yellow, false);
        arm(p, QPointF(152, 140), QPointF(178, 78), bodyColour, yellow, false);
        break;
    case PicoExpression::Point:
        arm(p, QPointF(48, 150), QPointF(pointLeft ? 8 : 34, pointLeft ? 140 : 190), bodyColour, yellow, false);
        arm(p, QPointF(152, 150), QPointF(pointLeft ? 166 : 196, pointLeft ? 190 : 138), bodyColour, yellow, false);
        break;
    case PicoExpression::Think:
        arm(p, QPointF(48, 150), QPointF(34, 196), bodyColour, yellow, false);
        arm(p, QPointF(152, 150), QPointF(118, 100), bodyColour, yellow, true);
        break;
    case PicoExpression::Greet:
        arm(p, QPointF(48, 145), QPointF(30, 70), bodyColour, yellow, false);
        arm(p, QPointF(152, 150), QPointF(168, 196), bodyColour, yellow, false);
        break;
    case PicoExpression::Listen:
    case PicoExpression::Rest:
        arm(p, QPointF(48, 150), QPointF(32, 198), bodyColour, yellow, false);
        arm(p, QPointF(152, 150), QPointF(168, 198), bodyColour, yellow, false);
        break;
    }

    // body with a small hat (the lid of the piano)
    p.setPen(Qt::NoPen);
    p.setBrush(dark);
    p.drawRoundedRect(QRectF(52, 40, 96, 26), 12, 12);
    p.setBrush(bodyColour);
    p.drawRoundedRect(QRectF(40, 56, 120, 160), 28, 28);

    // cheeks
    p.setBrush(QColor("#E88FC0"));
    p.drawEllipse(QPointF(62, 128), 9, 6);
    p.drawEllipse(QPointF(138, 128), 9, 6);

    // eyes
    auto openEye = [&](QPointF c, double dx) {
        p.setPen(Qt::NoPen);
        p.setBrush(white);
        p.drawEllipse(c, 13, 14);
        p.setBrush(QColor("#1B1B24"));
        p.drawEllipse(QPointF(c.x() + dx, c.y() + 1), 6, 7);
    };
    auto happyEye = [&](QPointF c) {   // a closed, smiling arc
        p.setPen(QPen(QColor("#1B1B24"), 4, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(c.x() - 12, c.y() - 4, 24, 20), 30 * 16, 120 * 16);
    };
    auto sleepEye = [&](QPointF c) {
        p.setPen(QPen(QColor("#1B1B24"), 4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(c.x() - 11, c.y() + 4), QPointF(c.x() + 11, c.y() + 4));
    };
    const QPointF le(78, 98), re(122, 98);
    switch (expr) {
    case PicoExpression::Greet: openEye(le, 0); openEye(re, 0); break;
    case PicoExpression::Cheer:
    case PicoExpression::Cheerful: happyEye(le); happyEye(re); break;
    case PicoExpression::Point: openEye(le, pointLeft ? -5 : 5); openEye(re, pointLeft ? -5 : 5); break;
    case PicoExpression::Listen: openEye(le, 0); openEye(re, 0); break;
    case PicoExpression::Think: openEye(le, 4); openEye(re, 4); break;
    case PicoExpression::Rest: sleepEye(le); sleepEye(re); break;
    }

    // keyboard smile: white keys with black keys on top
    p.setPen(Qt::NoPen);
    p.setBrush(white);
    p.drawRoundedRect(QRectF(56, 152, 88, 46), 8, 8);
    p.setPen(QPen(QColor("#9AA0B5"), 1));
    for (int i = 1; i < 4; ++i)
        p.drawLine(QPointF(56 + i * 22, 156), QPointF(56 + i * 22, 198));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#2B2A33"));
    for (double x : {66.0, 88.0, 121.0})   // groups of two and three black keys
        p.drawRoundedRect(QRectF(x - 5, 152, 10, 26), 3, 3);

    // extras: stars for a cheer, a note when listening, a thought bubble when thinking
    if (expr == PicoExpression::Cheer || expr == PicoExpression::Cheerful) {
        star(p, QPointF(100, 18), 14, yellow);
        star(p, QPointF(22, 60), 11, yellow);
        star(p, QPointF(178, 60), 11, yellow);
    } else if (expr == PicoExpression::Listen) {
        p.setPen(QPen(yellow, 4, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(yellow);
        p.drawEllipse(QPointF(172, 40), 8, 6);
        p.drawLine(QPointF(179, 40), QPointF(179, 12));
    } else if (expr == PicoExpression::Think) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 200));
        p.drawEllipse(QPointF(160, 30), 6, 6);
        p.drawEllipse(QPointF(176, 16), 9, 9);
    } else if (expr == PicoExpression::Rest) {
        // a drawn "z" (no font needed, so it also renders without a GUI application)
        p.setPen(QPen(QColor("#6C757D"), 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        const QPointF z[] = {QPointF(150, 24), QPointF(166, 24), QPointF(150, 40), QPointF(166, 40)};
        p.drawPolyline(z, 4);
    }
    p.restore();
}

QImage renderPico(const QSize& size, PicoExpression expression, const QColor& body, const QColor& background)
{
    QImage img(size, QImage::Format_ARGB32_Premultiplied);
    img.fill(background);
    QPainter p(&img);
    paintPico(p, QRectF(QPointF(0, 0), QSizeF(size)), expression, body);
    p.end();
    return img;
}

} // namespace pbcourse
