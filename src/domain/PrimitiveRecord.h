#pragma once

#include "domain/ShapeType.h"

#include <QList>
#include <QPointF>
#include <QString>

namespace oop_lab {

/**
 * @brief Input specification for creating a new primitive.
 */
struct PrimitiveSpec {
    ShapeType type = ShapeType::Rectangle;
    double width = 100.0;
    double height = 70.0;
    int sides = 5;
    QPointF position = QPointF(0.0, 0.0);
};

/**
 * @brief Full database representation of a stored primitive and its geometry.
 */
struct PrimitiveRecord {
    int id = 0;
    ShapeType type = ShapeType::Rectangle;
    QList<int> connectedIds;
    QString connectedIdsText;
    int typeCount = 0;
    double width = 100.0;
    double height = 70.0;
    int sides = 5;
    QPointF position = QPointF(0.0, 0.0);
};

/**
 * @brief Undirected connection edge between two primitives.
 */
struct ConnectionRecord {
    int sourceId = 0;
    int targetId = 0;
};

} // namespace oop_lab
