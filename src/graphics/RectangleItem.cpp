#include "graphics/RectangleItem.h"

#include <QPainter>

namespace oop_lab {

RectangleItem::RectangleItem(int id, double width, double height, QGraphicsItem* parent)
    : PrimitiveItem(id, width, height, parent)
{
}

ShapeType RectangleItem::shapeType() const
{
    return ShapeType::Rectangle;
}

QPainterPath RectangleItem::shape() const
{
    QPainterPath path;
    path.addRect(shapeRect());
    return path;
}

void RectangleItem::paintShape(QPainter* painter) const
{
    painter->drawRoundedRect(shapeRect(), 4.0, 4.0);
}

QColor RectangleItem::fillColor() const
{
    return QColor(QStringLiteral("#DBEAFE"));
}

QColor RectangleItem::strokeColor() const
{
    return QColor(QStringLiteral("#1D4ED8"));
}

} // namespace oop_lab
