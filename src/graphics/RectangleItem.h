#pragma once

#include "graphics/PrimitiveItem.h"

namespace oop_lab {

/**
 * @brief Rectangular graphical primitive item.
 */
class RectangleItem final : public PrimitiveItem {
    Q_OBJECT

public:
    RectangleItem(int id, double width, double height, QGraphicsItem* parent = nullptr);

    ShapeType shapeType() const override;
    QPainterPath shape() const override;

protected:
    void paintShape(QPainter* painter) const override;
    QColor fillColor() const override;
    QColor strokeColor() const override;
};

} // namespace oop_lab
