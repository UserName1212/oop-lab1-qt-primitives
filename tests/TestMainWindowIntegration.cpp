#include "ui/MainWindow.h"

#include <QComboBox>
#include <QLineEdit>
#include <QSqlTableModel>
#include <QTableView>
#include <QTemporaryDir>
#include <QtTest>

using namespace oop_lab;

class TestMainWindowIntegration : public QObject {
    Q_OBJECT

private slots:
    void testEndToEndWorkflowAndPersistence()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());
        const QString dbPath = tempDir.filePath(QStringLiteral("test_lab.db"));

        {
            MainWindow window(dbPath);

            // Create 3 primitives at distinct positions
            window.createPrimitiveAt(QPointF(0.0, 0.0));
            window.createPrimitiveAt(QPointF(150.0, 0.0));

            auto* shapeCombo = window.findChild<QComboBox*>();
            QVERIFY(shapeCombo != nullptr);

            window.createPrimitiveAt(QPointF(75.0, 120.0));

            QCOMPARE(window.databaseManager().totalCount(), 3);
            QCOMPARE(window.scene()->primitiveCount(), 3);
            QCOMPARE(window.model()->rowCount(), 3);

            // Connect 1 <-> 2 and 1 <-> 3
            window.connectPrimitives(1, 2);
            window.connectPrimitives(1, 3);
            QCOMPARE(window.scene()->connectionCount(), 2);

            const auto rec1 = window.databaseManager().primitiveById(1);
            QVERIFY(rec1.has_value());
            QCOMPARE(rec1->connectedIds, QList<int>({2, 3}));

            // Filter by ID via UI widget: physical DB count must remain 3
            auto* idFilterEdit = window.findChild<QLineEdit*>(QStringLiteral("idFilterEdit"));
            QVERIFY(idFilterEdit != nullptr);
            idFilterEdit->setText(QStringLiteral("2"));
            QCOMPARE(window.model()->rowCount(), 1);
            QCOMPARE(window.databaseManager().totalCount(), 3);

            window.resetFilters();
            QCOMPARE(window.model()->rowCount(), 3);

            // Select primitive #1 and delete it -> both lines must disappear
            window.scene()->selectPrimitive(1);
            QCOMPARE(window.scene()->selectedPrimitiveId(), std::optional<int>(1));
            window.deleteSelectedPrimitive();

            QVERIFY2(window.databaseManager().lastError().isEmpty(),
                     qPrintable(window.databaseManager().lastError()));
            QCOMPARE(window.databaseManager().totalCount(), 2);
            QCOMPARE(window.scene()->primitiveCount(), 2);
            QCOMPARE(window.scene()->connectionCount(), 0);
            QCOMPARE(window.model()->rowCount(), 2);
        }

        // Reopen DB in a fresh MainWindow instance to verify persistence
        {
            MainWindow reopened(dbPath);
            QCOMPARE(reopened.databaseManager().totalCount(), 2);
            QCOMPARE(reopened.scene()->primitiveCount(), 2);
            QCOMPARE(reopened.model()->rowCount(), 2);
        }
    }
};

QTEST_MAIN(TestMainWindowIntegration)
#include "TestMainWindowIntegration.moc"
