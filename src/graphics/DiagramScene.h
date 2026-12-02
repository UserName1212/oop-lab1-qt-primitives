#pragma once

#include "domain/PrimitiveRecord.h"

#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QHash>
#include <QList>
#include <QPointF>
#include <optional>

namespace oop_lab {

class ConnectionLineItem;
class PrimitiveItem;

/**
 * @brief Interactive graphics scene managing primitives and dynamic connection lines.
 */
class DiagramScene final : public QGraphicsScene {
    Q_OBJECT

public:
    enum class InteractionMode {
        SelectAndMove,
        AddPrimitive,
        ConnectPrimitives
    };

    explicit DiagramScene(QObject* parent = nullptr);
    ~DiagramScene() override;

    InteractionMode interactionMode() const;
    void setInteractionMode(InteractionMode mode);

    PrimitiveItem* addPrimitiveRecord(const PrimitiveRecord& record);
    ConnectionLineItem* addConnection(int sourceId, int targetId);
    bool removePrimitiveItem(int primitiveId);
    void clearDiagram();

    PrimitiveItem* primitiveItem(int primitiveId) const;
    QList<ConnectionLineItem*> connectionsForPrimitive(int primitiveId) const;
    int primitiveCount() const;
    int connectionCount() const;

    std::optional<int> selectedPrimitiveId() const;
    void selectPrimitive(int primitiveId);

signals:
    void addPrimitiveRequested(const QPointF& scenePosition);
    void connectionRequested(int sourceId, int targetId);
    void primitiveMoved(int primitiveId, const QPointF& newPosition);
    void primitiveSelectionChanged(std::optional<int> primitiveId);
    void deleteSelectedRequested(int primitiveId);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    PrimitiveItem* primitiveAt(const QPointF& scenePos) const;
    void startConnectionPreview(PrimitiveItem* source, const QPointF& cursorPos);
    void cancelConnectionPreview();
    bool hasConnection(int firstId, int secondId) const;

    InteractionMode mode_ = InteractionMode::SelectAndMove;
    QHash<int, PrimitiveItem*> itemsById_;
    QList<ConnectionLineItem*> connections_;

    PrimitiveItem* pendingSource_ = nullptr;
    QGraphicsLineItem* previewLine_ = nullptr;
};

} // namespace oop_lab
