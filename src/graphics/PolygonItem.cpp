#include "graphics/PolygonItem.h"

#include <QPainter>
#include <algorithm>
#include <cmath>

namespace oop_lab {

PolygonItem::PolygonItem(int id, double width, double height, int sides, QGraphicsItem* parent)
    : PrimitiveItem(id, width, height, parent)
    , sides_(std::max(3, sides))
{
}

int PolygonItem::sides() const
{
    return sides_;
}

QPolygonF PolygonItem::polygon() const
{
    QPolygonF poly;
    poly.reserve(sides_);
    const double rx = width() / 2.0;
    const double ry = height() / 2.0;
    constexpr double kPi = 3.14159265358979323846;
    const double startAngle = -kPi / 2.0;

    for (int i = 0; i < sides_; ++i) {
        const double angle = startAngle + (2.0 * kPi * i) / sides_;
        poly.append(QPointF(rx * std::cos(angle), ry * std::sin(angle)));
    }
    return poly;
}

ShapeType PolygonItem::shapeType() const
{
    return ShapeType::Polygon;
}

QPainterPath PolygonItem::shape() const
{
    QPainterPath path;
    path.addPolygon(polygon());
    path.closeSubpath();
    return path;
}

void PolygonItem::paintShape(QPainter* painter) const
{
    painter->drawPolygon(polygon());
}

QColor PolygonItem::fillColor() const
{
    return QColor(QStringLiteral("#FEF3C7"));
}

QColor PolygonItem::strokeColor() const
{
    return QColor(QStringLiteral("#B45309"));
}

} // namespace oop_lab
