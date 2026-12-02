#include "model/PrimitiveFilter.h"

#include <QList>
#include <QRegularExpression>
#include <QStringList>
#include <utility>

namespace oop_lab {

namespace {

bool parseIdTokens(const QString& expr, QList<int>& singleIds, QList<std::pair<int, int>>& ranges)
{
    const QString trimmed = expr.trimmed();
    if (trimmed.isEmpty()) {
        return true;
    }

    static const QRegularExpression separatorRe(QStringLiteral("[,;\\s]+"));
    const QStringList tokens = trimmed.split(separatorRe, Qt::SkipEmptyParts);
    if (tokens.isEmpty()) {
        return true;
    }

    for (const QString& token : tokens) {
        if (token.contains(QLatin1Char('-'))) {
            const QStringList bounds = token.split(QLatin1Char('-'));
            if (bounds.size() != 2) {
                return false;
            }
            bool okStart = false;
            bool okEnd = false;
            const int start = bounds[0].toInt(&okStart);
            const int end = bounds[1].toInt(&okEnd);
            if (!okStart || !okEnd || start <= 0 || end <= 0 || start > end) {
                return false;
            }
            ranges.append({start, end});
        } else {
            bool ok = false;
            const int id = token.toInt(&ok);
            if (!ok || id <= 0) {
                return false;
            }
            singleIds.append(id);
        }
    }

    return true;
}

} // namespace

bool PrimitiveFilter::isEmpty() const
{
    return idExpression.trimmed().isEmpty()
        && !shapeType.has_value()
        && countOperator == CountOperator::Any;
}

bool PrimitiveFilter::hasValidIdExpression() const
{
    QList<int> ids;
    QList<std::pair<int, int>> ranges;
    return parseIdTokens(idExpression, ids, ranges);
}

QString PrimitiveFilter::toSqlWhereClause() const
{
    QStringList clauses;

    const QString trimmedId = idExpression.trimmed();
    if (!trimmedId.isEmpty()) {
        QList<int> singleIds;
        QList<std::pair<int, int>> ranges;
        if (!parseIdTokens(trimmedId, singleIds, ranges)) {
            return QStringLiteral("1 = 0");
        }

        QStringList idParts;
        if (!singleIds.isEmpty()) {
            QStringList idStrings;
            idStrings.reserve(singleIds.size());
            for (int id : singleIds) {
                idStrings.append(QString::number(id));
            }
            idParts.append(QStringLiteral("id IN (%1)").arg(idStrings.join(QStringLiteral(", "))));
        }
        for (const auto& range : ranges) {
            idParts.append(QStringLiteral("(id BETWEEN %1 AND %2)").arg(range.first).arg(range.second));
        }

        if (!idParts.isEmpty()) {
            clauses.append(QStringLiteral("(%1)").arg(idParts.join(QStringLiteral(" OR "))));
        }
    }

    if (shapeType.has_value()) {
        QString escaped = shapeTypeToString(*shapeType);
        escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
        clauses.append(QStringLiteral("shape_type = '%1'").arg(escaped));
    }

    switch (countOperator) {
    case CountOperator::Any:
        break;
    case CountOperator::Equal:
        clauses.append(QStringLiteral("type_count = %1").arg(countValue));
        break;
    case CountOperator::GreaterOrEqual:
        clauses.append(QStringLiteral("type_count >= %1").arg(countValue));
        break;
    case CountOperator::LessOrEqual:
        clauses.append(QStringLiteral("type_count <= %1").arg(countValue));
        break;
    }

    return clauses.join(QStringLiteral(" AND "));
}

} // namespace oop_lab
