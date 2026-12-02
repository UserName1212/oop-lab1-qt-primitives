#include "graphics/ConnectionLineItem.h"

#include "graphics/PrimitiveItem.h"

#include <QPainter>
#include <QPen>

namespace oop_lab {

ConnectionLineItem::ConnectionLineItem(PrimitiveItem* source,
                                       PrimitiveItem* target,
                                       QGraphicsItem* parent)
    : QObject(nullptr)
    , QGraphicsLineItem(parent)
    , source_(source)
    , target_(target)
    , sourceId_(source ? source->primitiveId() : 0)
    , targetId_(target ? target->primitiveId() : 0)
{
    setZValue(-1.0);
    setPen(QPen(QColor(QStringLiteral("#334155")), 2.2, Qt::SolidLine, Qt::RoundCap));

    if (source_) {
        connect(source_, &PrimitiveItem::positionChanged, this, &ConnectionLineItem::updatePosition);
    }
    if (target_) {
        connect(target_, &PrimitiveItem::positionChanged, this, &ConnectionLineItem::updatePosition);
    }
    updatePosition();
}

int ConnectionLineItem::sourceId() const
{
    return sourceId_;
}

int ConnectionLineItem::targetId() const
{
    return targetId_;
}

bool ConnectionLineItem::connectsPrimitive(int primitiveId) const
{
    return sourceId_ == primitiveId || targetId_ == primitiveId;
}

bool ConnectionLineItem::matchesPair(int firstId, int secondId) const
{
    return (sourceId_ == firstId && targetId_ == secondId)
        || (sourceId_ == secondId && targetId_ == firstId);
}

void ConnectionLineItem::updatePosition()
{
    if (!source_ || !target_) {
        return;
    }
    setLine(QLineF(source_->scenePos(), target_->scenePos()));
}

void ConnectionLineItem::paint(QPainter* painter,
                               const QStyleOptionGraphicsItem* option,
                               QWidget* widget)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    QGraphicsLineItem::paint(painter, option, widget);
    painter->restore();
}

} // namespace oop_lab
