#pragma once

#include "domain/ShapeType.h"

#include <QStyledItemDelegate>

namespace oop_lab {

/**
 * @brief Table view delegate rendering 1, 2, or 3 shape icons according to the type count rule:
 *        1..3 -> 1 icon, 4..10 -> 2 icons, >10 -> 3 icons.
 */
class ShapeCountDelegate final : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit ShapeCountDelegate(int shapeTypeColumn, QObject* parent = nullptr);

    static int iconCountForTotal(int totalCount);

    void paint(QPainter* painter,
               const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;

    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;

    bool helpEvent(QHelpEvent* event,
                   QAbstractItemView* view,
                   const QStyleOptionViewItem& option,
                   const QModelIndex& index) override;

private:
    static void drawShapeIcon(QPainter* painter, const QRectF& rect, ShapeType type);

    int shapeTypeColumn_;
};

} // namespace oop_lab
