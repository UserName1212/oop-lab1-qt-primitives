#pragma once

#include "domain/PrimitiveRecord.h"
#include "domain/ShapeType.h"

#include <QColor>
#include <QGraphicsObject>
#include <QPainterPath>
#include <QRectF>

namespace oop_lab {

/**
 * @brief Abstract base class for all graphical primitives on the scene.
 *
 * Uses the Template Method pattern for painting and hit-testing while emitting
 * Qt signals whenever the item's position changes so connected lines follow dynamically.
 */
class PrimitiveItem : public QGraphicsObject {
    Q_OBJECT

public:
    ~PrimitiveItem() override = default;

    int primitiveId() const;
    double width() const;
    double height() const;

    virtual ShapeType shapeType() const = 0;

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

    static PrimitiveItem* createFromRecord(const PrimitiveRecord& record);

signals:
    void positionChanged(int primitiveId, const QPointF& newPosition);

protected:
    PrimitiveItem(int id, double width, double height, QGraphicsItem* parent = nullptr);

    virtual void paintShape(QPainter* painter) const = 0;
    virtual QColor fillColor() const = 0;
    virtual QColor strokeColor() const = 0;

    QRectF shapeRect() const;
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

private:
    int id_;
    double width_;
    double height_;
};

} // namespace oop_lab
