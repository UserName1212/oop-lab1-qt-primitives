#pragma once

#include "domain/ShapeType.h"

#include <QString>
#include <optional>

namespace oop_lab {

/**
 * @brief Builds safe SQL WHERE filter expressions for QSqlTableModel without altering DB rows.
 *
 * Supports filtering by primitive IDs (single values, comma-separated lists, and ranges like 2-5),
 * shape type, and total count of primitives of that type.
 */
struct PrimitiveFilter {
    enum class CountOperator {
        Any,
        Equal,
        GreaterOrEqual,
        LessOrEqual
    };

    QString idExpression;
    std::optional<ShapeType> shapeType;
    CountOperator countOperator = CountOperator::Any;
    int countValue = 1;

    bool isEmpty() const;
    bool hasValidIdExpression() const;
    QString toSqlWhereClause() const;
};

} // namespace oop_lab
