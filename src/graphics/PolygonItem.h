#pragma once

#include "graphics/PrimitiveItem.h"

#include <QPolygonF>

namespace oop_lab {

/**
 * @brief Regular N-sided polygon primitive inscribed in the configured width/height box.
 */
class PolygonItem final : public PrimitiveItem {
    Q_OBJECT

public:
    PolygonItem(int id, double width, double height, int sides = 5, QGraphicsItem* parent = nullptr);

    int sides() const;
    QPolygonF polygon() const;

    ShapeType shapeType() const override;
    QPainterPath shape() const override;

protected:
    void paintShape(QPainter* painter) const override;
    QColor fillColor() const override;
    QColor strokeColor() const override;

private:
    int sides_;
};

} // namespace oop_lab
