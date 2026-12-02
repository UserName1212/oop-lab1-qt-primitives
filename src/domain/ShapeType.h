#pragma once

#include <QList>
#include <QString>
#include <optional>

namespace oop_lab {

/**
 * @brief Supported geometric primitive types on the scene and in the database.
 */
enum class ShapeType {
    Rectangle,
    Ellipse,
    Polygon
};

/**
 * @brief Converts a ShapeType enum value to its canonical database/display string.
 */
QString shapeTypeToString(ShapeType type);

/**
 * @brief Parses a string (Russian or English, case-insensitive) into a ShapeType.
 */
std::optional<ShapeType> shapeTypeFromString(const QString& text);

/**
 * @brief Returns all supported ShapeType values in display order.
 */
QList<ShapeType> allShapeTypes();

} // namespace oop_lab
