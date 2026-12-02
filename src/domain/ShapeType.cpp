#include "domain/ShapeType.h"

namespace oop_lab {

QString shapeTypeToString(ShapeType type)
{
    switch (type) {
    case ShapeType::Rectangle:
        return QStringLiteral("Прямоугольник");
    case ShapeType::Ellipse:
        return QStringLiteral("Эллипс");
    case ShapeType::Polygon:
        return QStringLiteral("Многоугольник");
    }
    return QStringLiteral("Прямоугольник");
}

std::optional<ShapeType> shapeTypeFromString(const QString& text)
{
    const QString normalized = text.trimmed().toLower();
    if (normalized == QStringLiteral("прямоугольник") || normalized == QStringLiteral("rectangle")) {
        return ShapeType::Rectangle;
    }
    if (normalized == QStringLiteral("эллипс") || normalized == QStringLiteral("ellipse")) {
        return ShapeType::Ellipse;
    }
    if (normalized == QStringLiteral("многоугольник") || normalized == QStringLiteral("polygon")) {
        return ShapeType::Polygon;
    }
    return std::nullopt;
}

QList<ShapeType> allShapeTypes()
{
    return {ShapeType::Rectangle, ShapeType::Ellipse, ShapeType::Polygon};
}

} // namespace oop_lab
