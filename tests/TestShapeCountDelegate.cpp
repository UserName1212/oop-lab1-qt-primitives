#include "domain/ShapeType.h"
#include "model/ShapeCountDelegate.h"

#include <QImage>
#include <QPainter>
#include <QStandardItemModel>
#include <QStyleOptionViewItem>
#include <QtTest>

using namespace oop_lab;

class TestShapeCountDelegate : public QObject {
    Q_OBJECT

private:
    static int countNonBackgroundPixels(const QImage& image, const QColor& bg)
    {
        int count = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                if (image.pixelColor(x, y) != bg) {
                    ++count;
                }
            }
        }
        return count;
    }

private slots:
    void testIconCountRules()
    {
        QCOMPARE(ShapeCountDelegate::iconCountForTotal(0), 0);
        QCOMPARE(ShapeCountDelegate::iconCountForTotal(1), 1);
        QCOMPARE(ShapeCountDelegate::iconCountForTotal(2), 1);
        QCOMPARE(ShapeCountDelegate::iconCountForTotal(3), 1);

        QCOMPARE(ShapeCountDelegate::iconCountForTotal(4), 2);
        QCOMPARE(ShapeCountDelegate::iconCountForTotal(7), 2);
        QCOMPARE(ShapeCountDelegate::iconCountForTotal(10), 2);

        QCOMPARE(ShapeCountDelegate::iconCountForTotal(11), 3);
        QCOMPARE(ShapeCountDelegate::iconCountForTotal(42), 3);
    }

    void testDelegateRendersExpectedIconAmounts()
    {
        QStandardItemModel model(3, 4);
        model.setData(model.index(0, 1), shapeTypeToString(ShapeType::Rectangle));
        model.setData(model.index(0, 3), 2); // 1..3 -> 1 icon

        model.setData(model.index(1, 1), shapeTypeToString(ShapeType::Ellipse));
        model.setData(model.index(1, 3), 6); // 4..10 -> 2 icons

        model.setData(model.index(2, 1), shapeTypeToString(ShapeType::Polygon));
        model.setData(model.index(2, 3), 12); // >10 -> 3 icons

        ShapeCountDelegate delegate(1);
        const QColor bg(Qt::white);

        auto renderRow = [&](int row) {
            QImage img(120, 36, QImage::Format_ARGB32);
            img.fill(bg);
            QPainter painter(&img);
            QStyleOptionViewItem opt;
            opt.rect = QRect(0, 0, 120, 36);
            delegate.paint(&painter, opt, model.index(row, 3));
            return countNonBackgroundPixels(img, bg);
        };

        const int pixelsOneIcon = renderRow(0);
        const int pixelsTwoIcons = renderRow(1);
        const int pixelsThreeIcons = renderRow(2);

        QVERIFY(pixelsOneIcon > 50);
        QVERIFY(pixelsTwoIcons > pixelsOneIcon);
        QVERIFY(pixelsThreeIcons > pixelsTwoIcons);
    }
};

QTEST_MAIN(TestShapeCountDelegate)
#include "TestShapeCountDelegate.moc"
