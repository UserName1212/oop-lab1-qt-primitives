#include "graphics/EllipseItem.h"

#include <QPainter>

namespace oop_lab {

EllipseItem::EllipseItem(int id, double width, double height, QGraphicsItem* parent)
    : PrimitiveItem(id, width, height, parent)
{
}

ShapeType EllipseItem::shapeType() const
{
    return ShapeType::Ellipse;
}

QPainterPath EllipseItem::shape() const
{
    QPainterPath path;
    path.addEllipse(shapeRect());
    return path;
}

void EllipseItem::paintShape(QPainter* painter) const
{
    painter->drawEllipse(shapeRect());
}

QColor EllipseItem::fillColor() const
{
    return QColor(QStringLiteral("#DCFCE7"));
}

QColor EllipseItem::strokeColor() const
{
    return QColor(QStringLiteral("#15803D"));
}

} // namespace oop_lab
