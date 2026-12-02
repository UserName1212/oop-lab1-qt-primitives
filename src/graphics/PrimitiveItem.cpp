#include "graphics/PrimitiveItem.h"

#include "graphics/EllipseItem.h"
#include "graphics/PolygonItem.h"
#include "graphics/RectangleItem.h"

#include <QFont>
#include <QPainter>
#include <QPen>
#include <QStyleOptionGraphicsItem>
#include <algorithm>

namespace oop_lab {

PrimitiveItem::PrimitiveItem(int id, double width, double height, QGraphicsItem* parent)
    : QGraphicsObject(parent)
    , id_(id)
    , width_(std::max(10.0, width))
    , height_(std::max(10.0, height))
{
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
    setZValue(1.0);
}

int PrimitiveItem::primitiveId() const
{
    return id_;
}

double PrimitiveItem::width() const
{
    return width_;
}

double PrimitiveItem::height() const
{
    return height_;
}

QRectF PrimitiveItem::shapeRect() const
{
    return QRectF(-width_ / 2.0, -height_ / 2.0, width_, height_);
}

QRectF PrimitiveItem::boundingRect() const
{
    constexpr double margin = 6.0;
    return shapeRect().adjusted(-margin, -margin, margin, margin);
}

void PrimitiveItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* /*widget*/)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const bool selected = (option != nullptr) && (option->state & QStyle::State_Selected);
    QColor fill = fillColor();
    if (selected) {
        fill = fill.darker(106);
    }

    QPen pen(selected ? QColor(QStringLiteral("#DC2626")) : strokeColor(), selected ? 2.6 : 1.8);
    pen.setJoinStyle(Qt::RoundJoin);
    painter->setPen(pen);
    painter->setBrush(fill);

    paintShape(painter);

    if (selected) {
        QPen focusPen(QColor(QStringLiteral("#DC2626")), 1.2, Qt::DashLine);
        painter->setPen(focusPen);
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(shapeRect().adjusted(-3.0, -3.0, 3.0, 3.0));
    }

    QFont font = painter->font();
    font.setBold(true);
    font.setPointSize(10);
    painter->setFont(font);
    painter->setPen(QColor(QStringLiteral("#1E293B")));
    painter->drawText(shapeRect(), Qt::AlignCenter, QStringLiteral("#%1").arg(id_));

    painter->restore();
}

QVariant PrimitiveItem::itemChange(GraphicsItemChange change, const QVariant& value)
{
    if (change == ItemPositionHasChanged) {
        emit positionChanged(id_, value.toPointF());
    }
    return QGraphicsObject::itemChange(change, value);
}

PrimitiveItem* PrimitiveItem::createFromRecord(const PrimitiveRecord& record)
{
    PrimitiveItem* item = nullptr;
    switch (record.type) {
    case ShapeType::Rectangle:
        item = new RectangleItem(record.id, record.width, record.height);
        break;
    case ShapeType::Ellipse:
        item = new EllipseItem(record.id, record.width, record.height);
        break;
    case ShapeType::Polygon:
        item = new PolygonItem(record.id, record.width, record.height, record.sides);
        break;
    }
    if (item != nullptr) {
        item->setPos(record.position);
    }
    return item;
}

} // namespace oop_lab
