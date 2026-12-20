#include "qt/IconFactory.h"

#include <QConicalGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QSvgRenderer>

#include <initializer_list>

namespace lc::qt {
namespace {

constexpr double kUnit = 24.0;

void drawMouse(QPainter& painter, const QColor& color) {
    QPainterPath path;
    path.moveTo(7.0, 3.0);
    path.lineTo(7.0, 19.0);
    path.lineTo(11.3, 14.7);
    path.lineTo(14.4, 21.0);
    path.lineTo(17.1, 19.7);
    path.lineTo(14.0, 13.5);
    path.lineTo(19.3, 13.0);
    path.closeSubpath();
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawPath(path);
}

void drawLasso(QPainter& painter, const QColor& color) {
    painter.save();
    QPen selectionPen(color, 1.8, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(selectionPen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(3.5, 3.5, 13.0, 10.5), 2.0, 2.0);

    QPainterPath cursor;
    cursor.moveTo(14.0, 11.2);
    cursor.lineTo(14.0, 21.2);
    cursor.lineTo(16.2, 19.1);
    cursor.lineTo(17.8, 22.4);
    cursor.lineTo(19.5, 21.6);
    cursor.lineTo(17.9, 18.3);
    cursor.lineTo(20.8, 17.9);
    cursor.closeSubpath();
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawPath(cursor);
    painter.restore();
}

void drawAdjust(QPainter& painter, const QColor& color) {
    painter.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawLine(QPointF(12.0, 5.0), QPointF(12.0, 19.0));
    painter.drawLine(QPointF(5.0, 12.0), QPointF(19.0, 12.0));
    painter.drawLine(QPointF(9.0, 8.0), QPointF(12.0, 5.0));
    painter.drawLine(QPointF(15.0, 8.0), QPointF(12.0, 5.0));
    painter.drawLine(QPointF(9.0, 16.0), QPointF(12.0, 19.0));
    painter.drawLine(QPointF(15.0, 16.0), QPointF(12.0, 19.0));
    painter.drawLine(QPointF(8.0, 9.0), QPointF(5.0, 12.0));
    painter.drawLine(QPointF(8.0, 15.0), QPointF(5.0, 12.0));
    painter.drawLine(QPointF(16.0, 9.0), QPointF(19.0, 12.0));
    painter.drawLine(QPointF(16.0, 15.0), QPointF(19.0, 12.0));
}

void drawPen(QPainter& painter, const QColor& color) {
    painter.save();
    painter.translate(12.0, 12.0);
    painter.rotate(42.0);
    painter.setPen(QPen(color, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(color);
    QPainterPath body;
    body.moveTo(-3.6, -6.2);
    body.lineTo(3.6, -6.2);
    body.lineTo(3.6, 5.2);
    body.lineTo(0.0, 10.0);
    body.lineTo(-3.6, 5.2);
    body.closeSubpath();
    painter.drawPath(body);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(248, 250, 252), 1.3));
    painter.drawLine(QPointF(-3.6, -2.8), QPointF(3.6, -2.8));
    painter.restore();
}

void drawEraser(QPainter& painter, const QColor& color, bool withLine) {
    painter.save();
    painter.translate(12.0, 11.6);
    painter.rotate(-42.0);
    painter.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(color);
    painter.drawRoundedRect(QRectF(-7.4, -4.8, 15.0, 9.8), 2.0, 2.0);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(248, 250, 252), 1.2));
    painter.drawLine(QPointF(1.0, -4.6), QPointF(1.0, 4.8));
    painter.restore();

    if (withLine) {
        painter.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(4.0, 19.0), QPointF(12.0, 19.0));
        painter.drawLine(QPointF(15.0, 19.0), QPointF(20.0, 19.0));
    }
}

void drawClear(QPainter& painter, const QColor& color) {
    painter.setPen(QPen(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(color);
    painter.drawRoundedRect(QRectF(6.2, 8.6, 11.6, 12.0), 1.8, 1.8);
    painter.setPen(QPen(color, 1.9, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(4.8, 6.2), QPointF(19.2, 6.2));
    painter.drawLine(QPointF(9.6, 4.2), QPointF(14.4, 4.2));
    painter.setPen(QPen(QColor(248, 250, 252), 1.3, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(9.4, 11.0), QPointF(9.4, 17.2));
    painter.drawLine(QPointF(14.6, 11.0), QPointF(14.6, 17.2));
}

void drawMathDraw(QPainter& painter, const QColor& color) {
    painter.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    QPainterPath triangle;
    triangle.moveTo(10.5, 5.5);
    triangle.lineTo(16.8, 16.0);
    triangle.lineTo(4.5, 16.0);
    triangle.closeSubpath();
    painter.drawPath(triangle);
    painter.setBrush(color);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(QRectF(14.0, 14.1, 6.4, 6.4));
}

void drawOpenFile(QPainter& painter, const QColor& color) {
    painter.setPen(QPen(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(QColor(0, 0, 0, 0));
    QPainterPath folder;
    folder.moveTo(3.5, 7.0);
    folder.lineTo(9.8, 7.0);
    folder.lineTo(12.0, 9.2);
    folder.lineTo(20.5, 9.2);
    folder.lineTo(20.5, 18.2);
    folder.quadTo(20.5, 19.8, 18.8, 19.8);
    folder.lineTo(5.2, 19.8);
    folder.quadTo(3.5, 19.8, 3.5, 18.2);
    folder.closeSubpath();
    painter.drawPath(folder);
    painter.drawLine(QPointF(12.0, 11.5), QPointF(12.0, 16.0));
    painter.drawLine(QPointF(9.8, 13.8), QPointF(12.0, 16.0));
    painter.drawLine(QPointF(14.2, 13.8), QPointF(12.0, 16.0));
}

void drawTools(QPainter& painter, const QColor& color) {
    painter.setPen(QPen(color, 1.6, Qt::SolidLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(4.5, 4.5, 6.0, 6.0), 1.4, 1.4);
    painter.drawRoundedRect(QRectF(13.5, 4.5, 6.0, 6.0), 1.4, 1.4);
    painter.drawRoundedRect(QRectF(4.5, 13.5, 6.0, 6.0), 1.4, 1.4);
    painter.drawRoundedRect(QRectF(13.5, 13.5, 6.0, 6.0), 1.4, 1.4);
}

void drawExitWhiteboard(QPainter& painter, const QColor& color) {
    painter.setPen(QPen(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(3.5, 5.2, 13.2, 10.5), 1.2, 1.2);
    painter.drawLine(QPointF(7.2, 19.2), QPointF(15.4, 19.2));
    painter.drawLine(QPointF(11.3, 15.7), QPointF(11.3, 19.2));
    painter.drawLine(QPointF(14.2, 11.6), QPointF(21.0, 11.6));
    painter.drawLine(QPointF(18.2, 8.8), QPointF(21.0, 11.6));
    painter.drawLine(QPointF(18.2, 14.4), QPointF(21.0, 11.6));
}

void drawHide(QPainter& painter, const QColor& color) {
    painter.setPen(QPen(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    QPainterPath eye;
    eye.moveTo(3.3, 12.0);
    eye.quadTo(12.0, 3.2, 20.7, 12.0);
    eye.quadTo(12.0, 20.8, 3.3, 12.0);
    painter.drawPath(eye);
    painter.drawEllipse(QRectF(9.1, 9.1, 5.8, 5.8));
    painter.drawLine(QPointF(5.0, 19.5), QPointF(19.0, 4.5));
}

void drawUndoRedo(QPainter& painter, const QColor& color, bool redo) {
    painter.save();
    if (redo) {
        painter.translate(kUnit, 0.0);
        painter.scale(-1.0, 1.0);
    }
    painter.setPen(QPen(color, 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    QPainterPath arc;
    arc.moveTo(7.2, 8.2);
    arc.cubicTo(11.0, 5.3, 17.0, 5.5, 19.0, 9.0);
    arc.cubicTo(20.4, 11.6, 19.4, 14.0, 17.4, 15.8);
    painter.drawPath(arc);
    painter.drawLine(QPointF(7.2, 8.2), QPointF(10.4, 5.4));
    painter.drawLine(QPointF(7.2, 8.2), QPointF(10.4, 11.0));
    painter.restore();
}

void drawChevron(QPainter& painter, const QColor& color, bool left) {
    painter.save();
    if (!left) {
        painter.translate(kUnit, 0.0);
        painter.scale(-1.0, 1.0);
    }
    painter.setPen(QPen(color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawLine(QPointF(14.5, 5.0), QPointF(8.0, 12.0));
    painter.drawLine(QPointF(8.0, 12.0), QPointF(14.5, 19.0));
    painter.restore();
}

} // namespace

QIcon makeIcon(ToolIcon icon, const QColor& color) {
    QIcon result;
    for (int size : {16, 20, 24, 32, 48, 64}) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::TextAntialiasing, true);
        painter.scale(static_cast<double>(size) / kUnit, static_cast<double>(size) / kUnit);

        switch (icon) {
        case ToolIcon::Mouse:
            drawMouse(painter, color);
            break;
        case ToolIcon::Lasso:
            drawLasso(painter, color);
            break;
        case ToolIcon::Adjust:
            drawAdjust(painter, color);
            break;
        case ToolIcon::Pen:
            drawPen(painter, color);
            break;
        case ToolIcon::EraserArea:
            drawEraser(painter, color, false);
            break;
        case ToolIcon::EraserLine:
            drawEraser(painter, color, true);
            break;
        case ToolIcon::Clear:
            drawClear(painter, color);
            break;
        case ToolIcon::MathDraw:
            drawMathDraw(painter, color);
            break;
        case ToolIcon::OpenFile:
            drawOpenFile(painter, color);
            break;
        case ToolIcon::Tools:
            drawTools(painter, color);
            break;
        case ToolIcon::ExitWhiteboard:
            drawExitWhiteboard(painter, color);
            break;
        case ToolIcon::Hide:
            drawHide(painter, color);
            break;
        case ToolIcon::Undo:
            drawUndoRedo(painter, color, false);
            break;
        case ToolIcon::Redo:
            drawUndoRedo(painter, color, true);
            break;
        case ToolIcon::Previous:
            drawChevron(painter, color, true);
            break;
        case ToolIcon::Next:
            drawChevron(painter, color, false);
            break;
        case ToolIcon::Palette:
            break;
        }
        painter.end();
        result.addPixmap(pixmap);
    }
    return result;
}

QIcon makePaletteIcon(const QColor& customBorder) {
    QIcon result;
    for (int size : {16, 20, 24, 32, 48, 64}) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.scale(static_cast<double>(size) / kUnit, static_cast<double>(size) / kUnit);

        const QRectF disc(3.2, 3.2, 17.6, 17.6);
        QConicalGradient gradient(QPointF(12.0, 12.0), 0.0);
        gradient.setColorAt(0.00, QColor(239, 68, 68));
        gradient.setColorAt(0.17, QColor(245, 158, 11));
        gradient.setColorAt(0.34, QColor(250, 204, 21));
        gradient.setColorAt(0.50, QColor(34, 197, 94));
        gradient.setColorAt(0.67, QColor(14, 165, 233));
        gradient.setColorAt(0.84, QColor(139, 92, 246));
        gradient.setColorAt(1.00, QColor(239, 68, 68));
        painter.setPen(QPen(customBorder, 1.8));
        painter.setBrush(gradient);
        painter.drawEllipse(disc);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(248, 250, 252));
        painter.drawEllipse(QRectF(9.1, 9.1, 5.8, 5.8));
        painter.setBrush(customBorder);
        painter.drawEllipse(QRectF(10.9, 10.9, 2.2, 2.2));
        painter.end();
        result.addPixmap(pixmap);
    }
    return result;
}

QIcon appIcon() {
    QIcon icon;
    QSvgRenderer renderer(QStringLiteral(":/assets/app_icon.svg"));
    if (renderer.isValid()) {
        for (int size : {16, 20, 24, 32, 48, 64, 128}) {
            QPixmap pixmap(size, size);
            pixmap.fill(Qt::transparent);
            QPainter painter(&pixmap);
            painter.setRenderHint(QPainter::Antialiasing, true);
            renderer.render(&painter, QRectF(0.0, 0.0, size, size));
            painter.end();
            icon.addPixmap(pixmap);
        }
        if (!icon.isNull()) {
            return icon;
        }
    }

    // 资源缺失时的兜底图标。
    return makeIcon(ToolIcon::Tools, QColor(37, 99, 235));
}

} // namespace lc::qt
