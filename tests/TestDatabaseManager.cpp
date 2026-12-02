#include "database/DatabaseManager.h"

#include <QSqlQuery>
#include <QtTest>

using namespace oop_lab;

class TestDatabaseManager : public QObject {
    Q_OBJECT

private slots:
    void testAddPrimitivesUpdatesTypeCounts()
    {
        DatabaseManager db;
        QVERIFY(db.open(QStringLiteral(":memory:")));
        QVERIFY(db.isOpen());

        const auto r1 = db.addPrimitive({ShapeType::Rectangle, 100.0, 60.0, 4, QPointF(10.0, 20.0)});
        QVERIFY(r1.has_value());
        QCOMPARE(r1->typeCount, 1);

        const auto r2 = db.addPrimitive({ShapeType::Rectangle, 120.0, 80.0, 4, QPointF(50.0, 60.0)});
        QVERIFY(r2.has_value());
        QCOMPARE(r2->typeCount, 2);

        const auto r1Updated = db.primitiveById(r1->id);
        QVERIFY(r1Updated.has_value());
        QCOMPARE(r1Updated->typeCount, 2);

        const auto e1 = db.addPrimitive({ShapeType::Ellipse, 90.0, 90.0, 5, QPointF(0.0, 0.0)});
        QVERIFY(e1.has_value());
        QCOMPARE(e1->typeCount, 1);

        const auto p1 = db.addPrimitive({ShapeType::Polygon, 80.0, 80.0, 6, QPointF(-40.0, 30.0)});
        QVERIFY(p1.has_value());
        QCOMPARE(p1->typeCount, 1);
        QCOMPARE(p1->sides, 6);

        QCOMPARE(db.totalCount(), 4);
        QCOMPARE(db.countByType(ShapeType::Rectangle), 2);
        QCOMPARE(db.countByType(ShapeType::Ellipse), 1);
        QCOMPARE(db.countByType(ShapeType::Polygon), 1);
    }

    void testConnectionsAndValidation()
    {
        DatabaseManager db;
        QVERIFY(db.open(QStringLiteral(":memory:")));

        const auto p1 = db.addPrimitive({ShapeType::Rectangle, 100, 60, 4, {}});
        const auto p2 = db.addPrimitive({ShapeType::Ellipse, 100, 60, 4, {}});
        const auto p3 = db.addPrimitive({ShapeType::Polygon, 100, 60, 5, {}});
        QVERIFY(p1 && p2 && p3);

        // Self-loop and missing ID must fail
        QVERIFY(!db.addConnection(p1->id, p1->id));
        QVERIFY(!db.addConnection(p1->id, 9999));

        // Valid connections
        QVERIFY(db.addConnection(p1->id, p2->id));
        QVERIFY(db.connectionExists(p2->id, p1->id));
        // Duplicate connection must be rejected
        QVERIFY(!db.addConnection(p2->id, p1->id));

        QVERIFY(db.addConnection(p1->id, p3->id));

        const auto rec1 = db.primitiveById(p1->id);
        const auto rec2 = db.primitiveById(p2->id);
        const auto rec3 = db.primitiveById(p3->id);
        QVERIFY(rec1 && rec2 && rec3);

        QCOMPARE(rec1->connectedIds, QList<int>({p2->id, p3->id}));
        QCOMPARE(rec1->connectedIdsText, QStringLiteral("%1, %2").arg(p2->id).arg(p3->id));
        QCOMPARE(rec2->connectedIds, QList<int>({p1->id}));
        QCOMPARE(rec3->connectedIds, QList<int>({p1->id}));
        QCOMPARE(db.allConnections().size(), 2);
    }

    void testRemovePrimitiveCascadesConnectionsAndRecalculatesTypeCount()
    {
        DatabaseManager db;
        QVERIFY(db.open(QStringLiteral(":memory:")));

        const auto r1 = db.addPrimitive({ShapeType::Rectangle, 100, 60, 4, {}});
        const auto r2 = db.addPrimitive({ShapeType::Rectangle, 100, 60, 4, {}});
        const auto e1 = db.addPrimitive({ShapeType::Ellipse, 100, 60, 4, {}});
        QVERIFY(r1 && r2 && e1);

        QVERIFY(db.addConnection(r1->id, r2->id));
        QVERIFY(db.addConnection(r1->id, e1->id));
        QVERIFY(db.addConnection(r2->id, e1->id));

        QVERIFY(db.removePrimitive(r1->id));
        QVERIFY(!db.primitiveById(r1->id).has_value());
        QVERIFY(!db.connectionExists(r1->id, r2->id));
        QVERIFY(!db.connectionExists(r1->id, e1->id));
        QVERIFY(db.connectionExists(r2->id, e1->id));

        const auto r2After = db.primitiveById(r2->id);
        const auto e1After = db.primitiveById(e1->id);
        QVERIFY(r2After && e1After);

        QCOMPARE(r2After->connectedIds, QList<int>({e1->id}));
        QCOMPARE(e1After->connectedIds, QList<int>({r2->id}));
        QCOMPARE(r2After->typeCount, 1);
        QCOMPARE(e1After->typeCount, 1);
        QCOMPARE(db.allConnections().size(), 1);

        // Removing r2 leaves e1 with an empty (non-null) connected_ids string
        QVERIFY(db.removePrimitive(r2->id));
        const auto e1Lonely = db.primitiveById(e1->id);
        QVERIFY(e1Lonely.has_value());
        QVERIFY(e1Lonely->connectedIds.isEmpty());
        QCOMPARE(e1Lonely->connectedIdsText, QStringLiteral(""));
    }

    void testUpdatePositionAndClearAll()
    {
        DatabaseManager db;
        QVERIFY(db.open(QStringLiteral(":memory:")));

        const auto p1 = db.addPrimitive({ShapeType::Polygon, 90, 90, 7, QPointF(0, 0)});
        QVERIFY(p1.has_value());

        QVERIFY(db.updatePrimitivePosition(p1->id, QPointF(145.5, -88.25)));
        const auto reloaded = db.primitiveById(p1->id);
        QVERIFY(reloaded.has_value());
        QCOMPARE(reloaded->position, QPointF(145.5, -88.25));

        QVERIFY(db.clearAll());
        QCOMPARE(db.totalCount(), 0);
        QVERIFY(db.allConnections().isEmpty());
    }
};

QTEST_MAIN(TestDatabaseManager)
#include "TestDatabaseManager.moc"
