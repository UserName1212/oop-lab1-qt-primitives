#include "graphics/ConnectionLineItem.h"
#include "graphics/DiagramScene.h"
#include "graphics/EllipseItem.h"
#include "graphics/PolygonItem.h"
#include "graphics/PrimitiveItem.h"
#include "graphics/RectangleItem.h"

#include <QSignalSpy>
#include <QtTest>

using namespace oop_lab;

class TestGraphicsScene : public QObject {
    Q_OBJECT

private slots:
    void testPolymorphicPrimitivesCreation()
    {
        DiagramScene scene;

        PrimitiveRecord rectRec{1, ShapeType::Rectangle, {}, {}, 1, 120.0, 60.0, 4, QPointF(-50.0, 0.0)};
        PrimitiveRecord ellipseRec{2, ShapeType::Ellipse, {}, {}, 1, 80.0, 80.0, 4, QPointF(100.0, 20.0)};
        PrimitiveRecord polyRec{3, ShapeType::Polygon, {}, {}, 1, 90.0, 90.0, 6, QPointF(20.0, 120.0)};

        auto* rectItem = scene.addPrimitiveRecord(rectRec);
        auto* ellipseItem = scene.addPrimitiveRecord(ellipseRec);
        auto* polyItem = scene.addPrimitiveRecord(polyRec);

        QVERIFY(dynamic_cast<RectangleItem*>(rectItem) != nullptr);
        QVERIFY(dynamic_cast<EllipseItem*>(ellipseItem) != nullptr);
        auto* typedPoly = dynamic_cast<PolygonItem*>(polyItem);
        QVERIFY(typedPoly != nullptr);

        QCOMPARE(rectItem->shapeType(), ShapeType::Rectangle);
        QCOMPARE(ellipseItem->shapeType(), ShapeType::Ellipse);
        QCOMPARE(polyItem->shapeType(), ShapeType::Polygon);
        QCOMPARE(typedPoly->sides(), 6);
        QCOMPARE(typedPoly->polygon().size(), 6);
        QCOMPARE(scene.primitiveCount(), 3);
    }

    void testDynamicConnectionLineFollowsMovement()
    {
        DiagramScene scene;

        PrimitiveItem* a = scene.addPrimitiveRecord(
            PrimitiveRecord{1, ShapeType::Rectangle, {}, {}, 1, 100.0, 70.0, 4, QPointF(0.0, 0.0)});
        PrimitiveItem* b = scene.addPrimitiveRecord(
            PrimitiveRecord{2, ShapeType::Ellipse, {}, {}, 1, 100.0, 70.0, 4, QPointF(200.0, 100.0)});
        QVERIFY(a != nullptr && b != nullptr);

        ConnectionLineItem* line = scene.addConnection(1, 2);
        QVERIFY(line != nullptr);
        QCOMPARE(line->line(), QLineF(QPointF(0.0, 0.0), QPointF(200.0, 100.0)));

        // Duplicate connection should not be added
        QVERIFY(scene.addConnection(2, 1) == nullptr);
        QCOMPARE(scene.connectionCount(), 1);

        QSignalSpy movedSpy(&scene, &DiagramScene::primitiveMoved);
        a->setPos(QPointF(-40.0, 55.0));
        QCOMPARE(line->line(), QLineF(QPointF(-40.0, 55.0), QPointF(200.0, 100.0)));
        QCOMPARE(movedSpy.count(), 1);

        b->setPos(QPointF(310.0, -25.0));
        QCOMPARE(line->line(), QLineF(QPointF(-40.0, 55.0), QPointF(310.0, -25.0)));
        QCOMPARE(movedSpy.count(), 2);
    }

    void testRemovingPrimitiveAutomaticallyDeletesAttachedLines()
    {
        DiagramScene scene;

        scene.addPrimitiveRecord({1, ShapeType::Rectangle, {}, {}, 1, 80.0, 60.0, 4, QPointF(0, 0)});
        scene.addPrimitiveRecord({2, ShapeType::Ellipse, {}, {}, 1, 80.0, 60.0, 4, QPointF(100, 0)});
        scene.addPrimitiveRecord({3, ShapeType::Polygon, {}, {}, 1, 80.0, 60.0, 5, QPointF(200, 0)});

        QVERIFY(scene.addConnection(1, 2) != nullptr);
        QVERIFY(scene.addConnection(1, 3) != nullptr);
        QVERIFY(scene.addConnection(2, 3) != nullptr);
        QCOMPARE(scene.connectionCount(), 3);

        QVERIFY(scene.removePrimitiveItem(1));
        QCOMPARE(scene.primitiveCount(), 2);
        QCOMPARE(scene.connectionCount(), 1);
        QCOMPARE(scene.connectionsForPrimitive(2).size(), 1);
        QCOMPARE(scene.connectionsForPrimitive(3).size(), 1);
        QVERIFY(scene.connectionsForPrimitive(1).isEmpty());
    }
};

QTEST_MAIN(TestGraphicsScene)
#include "TestGraphicsScene.moc"
