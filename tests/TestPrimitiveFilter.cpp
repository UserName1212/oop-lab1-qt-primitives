#include "database/DatabaseManager.h"
#include "model/PrimitiveFilter.h"

#include <QSqlTableModel>
#include <QtTest>

using namespace oop_lab;

class TestPrimitiveFilter : public QObject {
    Q_OBJECT

private slots:
    void testSqlClauseGeneration()
    {
        PrimitiveFilter empty;
        QVERIFY(empty.isEmpty());
        QVERIFY(empty.hasValidIdExpression());
        QCOMPARE(empty.toSqlWhereClause(), QString());

        PrimitiveFilter idsAndRange;
        idsAndRange.idExpression = QStringLiteral("1, 3, 5-7");
        QVERIFY(idsAndRange.hasValidIdExpression());
        QCOMPARE(idsAndRange.toSqlWhereClause(),
                 QStringLiteral("(id IN (1, 3) OR (id BETWEEN 5 AND 7))"));

        PrimitiveFilter invalidId;
        invalidId.idExpression = QStringLiteral("1, foo");
        QVERIFY(!invalidId.hasValidIdExpression());
        QCOMPARE(invalidId.toSqlWhereClause(), QStringLiteral("1 = 0"));

        PrimitiveFilter combined;
        combined.idExpression = QStringLiteral("2");
        combined.shapeType = ShapeType::Ellipse;
        combined.countOperator = PrimitiveFilter::CountOperator::GreaterOrEqual;
        combined.countValue = 3;
        QCOMPARE(combined.toSqlWhereClause(),
                 QStringLiteral("(id IN (2)) AND shape_type = 'Эллипс' AND type_count >= 3"));
    }

    void testModelFilteringDoesNotDeletePhysicalDatabaseRows()
    {
        DatabaseManager db;
        QVERIFY(db.open(QStringLiteral(":memory:")));

        for (int i = 0; i < 4; ++i) {
            QVERIFY(db.addPrimitive({ShapeType::Rectangle, 100, 70, 4, {}}).has_value());
        }
        for (int i = 0; i < 2; ++i) {
            QVERIFY(db.addPrimitive({ShapeType::Ellipse, 100, 70, 4, {}}).has_value());
        }
        QVERIFY(db.addPrimitive({ShapeType::Polygon, 100, 70, 5, {}}).has_value());

        QCOMPARE(db.totalCount(), 7);

        QSqlTableModel model(nullptr, db.database());
        model.setTable(QStringLiteral("primitives"));
        model.setSort(DatabaseManager::ColId, Qt::AscendingOrder);
        QVERIFY(model.select());
        QCOMPARE(model.rowCount(), 7);

        // Filter by shape type
        PrimitiveFilter typeFilter;
        typeFilter.shapeType = ShapeType::Ellipse;
        model.setFilter(typeFilter.toSqlWhereClause());
        QVERIFY(model.select());
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(db.totalCount(), 7);

        // Filter by type_count >= 4
        PrimitiveFilter countFilter;
        countFilter.countOperator = PrimitiveFilter::CountOperator::GreaterOrEqual;
        countFilter.countValue = 4;
        model.setFilter(countFilter.toSqlWhereClause());
        QVERIFY(model.select());
        QCOMPARE(model.rowCount(), 4);
        QCOMPARE(db.totalCount(), 7);

        // Filter by IDs 1, 5-7
        PrimitiveFilter idFilter;
        idFilter.idExpression = QStringLiteral("1, 5-7");
        model.setFilter(idFilter.toSqlWhereClause());
        QVERIFY(model.select());
        QCOMPARE(model.rowCount(), 4);
        QCOMPARE(db.totalCount(), 7);

        // Reset filter restores all 7 rows
        model.setFilter(QString());
        QVERIFY(model.select());
        QCOMPARE(model.rowCount(), 7);
    }
};

QTEST_MAIN(TestPrimitiveFilter)
#include "TestPrimitiveFilter.moc"
