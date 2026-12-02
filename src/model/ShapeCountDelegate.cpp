#include "model/ShapeCountDelegate.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QHelpEvent>
#include <QPainter>
#include <QPolygonF>
#include <QStyle>
#include <QToolTip>
#include <cmath>

namespace oop_lab {

ShapeCountDelegate::ShapeCountDelegate(int shapeTypeColumn, QObject* parent)
    : QStyledItemDelegate(parent)
    , shapeTypeColumn_(shapeTypeColumn)
{
}

int ShapeCountDelegate::iconCountForTotal(int totalCount)
{
    if (totalCount <= 0) {
        return 0;
    }
    if (totalCount <= 3) {
        return 1;
    }
    if (totalCount <= 10) {
        return 2;
    }
    return 3;
}

void ShapeCountDelegate::paint(QPainter* painter,
                               const QStyleOptionViewItem& option,
                               const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    opt.text.clear();

    QStyle* style = opt.widget ? opt.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

    const int totalCount = index.data(Qt::DisplayRole).toInt();
    const int icons = iconCountForTotal(totalCount);
    if (icons <= 0) {
        return;
    }

    const QString shapeText = index.sibling(index.row(), shapeTypeColumn_).data(Qt::DisplayRole).toString();
    const ShapeType shapeType = shapeTypeFromString(shapeText).value_or(ShapeType::Rectangle);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    constexpr double iconSize = 18.0;
    constexpr double spacing = 6.0;
    const double totalWidth = icons * iconSize + (icons - 1) * spacing;
    const double startX = opt.rect.center().x() - totalWidth / 2.0;
    const double topY = opt.rect.center().y() - iconSize / 2.0;

    for (int i = 0; i < icons; ++i) {
        const QRectF iconRect(startX + i * (iconSize + spacing), topY, iconSize, iconSize);
        drawShapeIcon(painter, iconRect, shapeType);
    }

    painter->restore();
}

QSize ShapeCountDelegate::sizeHint(const QStyleOptionViewItem& option,
                                   const QModelIndex& index) const
{
    const QSize base = QStyledItemDelegate::sizeHint(option, index);
    return QSize(std::max(base.width(), 96), std::max(base.height(), 30));
}

bool ShapeCountDelegate::helpEvent(QHelpEvent* event,
                                   QAbstractItemView* view,
                                   const QStyleOptionViewItem& option,
                                   const QModelIndex& index)
{
    if (event != nullptr && event->type() == QEvent::ToolTip && index.isValid()) {
        const int totalCount = index.data(Qt::DisplayRole).toInt();
        const int icons = iconCountForTotal(totalCount);
        const QString shapeText = index.sibling(index.row(), shapeTypeColumn_).data(Qt::DisplayRole).toString();
        const QString tip = QStringLiteral("Тип: %1\nВсего фигур данного типа: %2\nОтображается иконок: %3")
                                .arg(shapeText)
                                .arg(totalCount)
                                .arg(icons);
        QToolTip::showText(event->globalPos(), tip, view);
        return true;
    }
    return QStyledItemDelegate::helpEvent(event, view, option, index);
}

void ShapeCountDelegate::drawShapeIcon(QPainter* painter, const QRectF& rect, ShapeType type)
{
    QColor fill;
    QColor stroke;

    switch (type) {
    case ShapeType::Rectangle:
        fill = QColor(QStringLiteral("#93C5FD"));
        stroke = QColor(QStringLiteral("#1D4ED8"));
        break;
    case ShapeType::Ellipse:
        fill = QColor(QStringLiteral("#86EFAC"));
        stroke = QColor(QStringLiteral("#15803D"));
        break;
    case ShapeType::Polygon:
        fill = QColor(QStringLiteral("#FDE68A"));
        stroke = QColor(QStringLiteral("#B45309"));
        break;
    }

    painter->setPen(QPen(stroke, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(fill);

    switch (type) {
    case ShapeType::Rectangle:
        painter->drawRoundedRect(rect.adjusted(1.0, 2.0, -1.0, -2.0), 2.0, 2.0);
        break;
    case ShapeType::Ellipse:
        painter->drawEllipse(rect.adjusted(1.0, 2.0, -1.0, -2.0));
        break;
    case ShapeType::Polygon: {
        QPolygonF poly;
        constexpr int sides = 5;
        constexpr double kPi = 3.14159265358979323846;
        const QPointF center = rect.center();
        const double radius = (std::min(rect.width(), rect.height()) / 2.0) - 1.0;
        for (int i = 0; i < sides; ++i) {
            const double angle = -kPi / 2.0 + (2.0 * kPi * i) / sides;
            poly.append(QPointF(center.x() + radius * std::cos(angle),
                                center.y() + radius * std::sin(angle)));
        }
        painter->drawPolygon(poly);
        break;
    }
    }
}

} // namespace oop_lab
