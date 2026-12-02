#pragma once

#include <QGraphicsLineItem>
#include <QObject>
#include <QPointer>

namespace oop_lab {

class PrimitiveItem;

/**
 * @brief Dynamic line connecting two PrimitiveItem instances on the scene.
 *
 * Automatically updates its endpoints whenever either connected primitive moves.
 */
class ConnectionLineItem final : public QObject, public QGraphicsLineItem {
    Q_OBJECT

public:
    ConnectionLineItem(PrimitiveItem* source, PrimitiveItem* target, QGraphicsItem* parent = nullptr);

    int sourceId() const;
    int targetId() const;
    bool connectsPrimitive(int primitiveId) const;
    bool matchesPair(int firstId, int secondId) const;

public slots:
    void updatePosition();

protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    QPointer<PrimitiveItem> source_;
    QPointer<PrimitiveItem> target_;
    int sourceId_;
    int targetId_;
};

} // namespace oop_lab
