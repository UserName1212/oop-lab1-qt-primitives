#include "graphics/DiagramScene.h"

#include "graphics/ConnectionLineItem.h"
#include "graphics/PrimitiveItem.h"

#include <QGraphicsSceneMouseEvent>
#include <QKeyEvent>
#include <QPen>

namespace oop_lab {

DiagramScene::DiagramScene(QObject* parent)
    : QGraphicsScene(parent)
{
    setSceneRect(-600.0, -450.0, 1200.0, 900.0);
    setBackgroundBrush(QColor(QStringLiteral("#F8FAFC")));

    connect(this, &QGraphicsScene::selectionChanged, this, [this]() {
        emit primitiveSelectionChanged(selectedPrimitiveId());
    });
}

DiagramScene::~DiagramScene()
{
    clearDiagram();
}

DiagramScene::InteractionMode DiagramScene::interactionMode() const
{
    return mode_;
}

void DiagramScene::setInteractionMode(InteractionMode mode)
{
    if (mode_ == mode) {
        return;
    }
    cancelConnectionPreview();
    mode_ = mode;
}

PrimitiveItem* DiagramScene::addPrimitiveRecord(const PrimitiveRecord& record)
{
    if (itemsById_.contains(record.id)) {
        return itemsById_.value(record.id);
    }

    PrimitiveItem* item = PrimitiveItem::createFromRecord(record);
    if (item == nullptr) {
        return nullptr;
    }

    itemsById_.insert(record.id, item);
    addItem(item);

    connect(item, &PrimitiveItem::positionChanged, this, &DiagramScene::primitiveMoved);
    return item;
}

ConnectionLineItem* DiagramScene::addConnection(int sourceId, int targetId)
{
    if (sourceId == targetId || hasConnection(sourceId, targetId)) {
        return nullptr;
    }

    PrimitiveItem* source = itemsById_.value(sourceId, nullptr);
    PrimitiveItem* target = itemsById_.value(targetId, nullptr);
    if (source == nullptr || target == nullptr) {
        return nullptr;
    }

    auto* line = new ConnectionLineItem(source, target);
    connections_.append(line);
    addItem(line);
    return line;
}

bool DiagramScene::removePrimitiveItem(int primitiveId)
{
    PrimitiveItem* item = itemsById_.take(primitiveId);
    if (item == nullptr) {
        return false;
    }

    if (pendingSource_ == item) {
        cancelConnectionPreview();
    }

    for (int i = connections_.size() - 1; i >= 0; --i) {
        ConnectionLineItem* line = connections_.at(i);
        if (line->connectsPrimitive(primitiveId)) {
            connections_.removeAt(i);
            removeItem(line);
            delete line;
        }
    }

    removeItem(item);
    delete item;
    return true;
}

void DiagramScene::clearDiagram()
{
    cancelConnectionPreview();

    for (ConnectionLineItem* line : connections_) {
        removeItem(line);
        delete line;
    }
    connections_.clear();

    const QList<PrimitiveItem*> items = itemsById_.values();
    itemsById_.clear();
    for (PrimitiveItem* item : items) {
        removeItem(item);
        delete item;
    }
}

PrimitiveItem* DiagramScene::primitiveItem(int primitiveId) const
{
    return itemsById_.value(primitiveId, nullptr);
}

QList<ConnectionLineItem*> DiagramScene::connectionsForPrimitive(int primitiveId) const
{
    QList<ConnectionLineItem*> result;
    for (ConnectionLineItem* line : connections_) {
        if (line->connectsPrimitive(primitiveId)) {
            result.append(line);
        }
    }
    return result;
}

int DiagramScene::primitiveCount() const
{
    return itemsById_.size();
}

int DiagramScene::connectionCount() const
{
    return connections_.size();
}

std::optional<int> DiagramScene::selectedPrimitiveId() const
{
    const QList<QGraphicsItem*> selected = selectedItems();
    for (QGraphicsItem* item : selected) {
        if (auto* primitive = dynamic_cast<PrimitiveItem*>(item)) {
            return primitive->primitiveId();
        }
    }
    return std::nullopt;
}

void DiagramScene::selectPrimitive(int primitiveId)
{
    PrimitiveItem* target = itemsById_.value(primitiveId, nullptr);
    if (target == nullptr) {
        clearSelection();
        return;
    }
    if (target->isSelected() && selectedItems().size() == 1) {
        return;
    }

    clearSelection();
    target->setSelected(true);
}

void DiagramScene::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        if (mode_ == InteractionMode::AddPrimitive) {
            emit addPrimitiveRequested(event->scenePos());
            event->accept();
            return;
        }

        if (mode_ == InteractionMode::ConnectPrimitives) {
            PrimitiveItem* hit = primitiveAt(event->scenePos());
            if (hit == nullptr) {
                cancelConnectionPreview();
                event->accept();
                return;
            }

            if (pendingSource_ == nullptr) {
                startConnectionPreview(hit, event->scenePos());
            } else if (pendingSource_ != hit) {
                const int sourceId = pendingSource_->primitiveId();
                const int targetId = hit->primitiveId();
                cancelConnectionPreview();
                emit connectionRequested(sourceId, targetId);
            } else {
                cancelConnectionPreview();
            }
            event->accept();
            return;
        }
    } else if (event->button() == Qt::RightButton && pendingSource_ != nullptr) {
        cancelConnectionPreview();
        event->accept();
        return;
    }

    QGraphicsScene::mousePressEvent(event);
}

void DiagramScene::mouseMoveEvent(QGraphicsSceneMouseEvent* event)
{
    if (mode_ == InteractionMode::ConnectPrimitives && pendingSource_ != nullptr && previewLine_ != nullptr) {
        previewLine_->setLine(QLineF(pendingSource_->scenePos(), event->scenePos()));
        event->accept();
        return;
    }
    QGraphicsScene::mouseMoveEvent(event);
}

void DiagramScene::mouseReleaseEvent(QGraphicsSceneMouseEvent* event)
{
    if (mode_ == InteractionMode::ConnectPrimitives && event->button() == Qt::LeftButton
        && pendingSource_ != nullptr) {
        PrimitiveItem* hit = primitiveAt(event->scenePos());
        if (hit != nullptr && hit != pendingSource_) {
            const int sourceId = pendingSource_->primitiveId();
            const int targetId = hit->primitiveId();
            cancelConnectionPreview();
            emit connectionRequested(sourceId, targetId);
        }
        event->accept();
        return;
    }
    QGraphicsScene::mouseReleaseEvent(event);
}

void DiagramScene::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape && pendingSource_ != nullptr) {
        cancelConnectionPreview();
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Delete) {
        if (const auto selected = selectedPrimitiveId(); selected.has_value()) {
            emit deleteSelectedRequested(*selected);
            event->accept();
            return;
        }
    }

    QGraphicsScene::keyPressEvent(event);
}

PrimitiveItem* DiagramScene::primitiveAt(const QPointF& scenePos) const
{
    const QList<QGraphicsItem*> hitItems = items(scenePos);
    for (QGraphicsItem* item : hitItems) {
        if (auto* primitive = dynamic_cast<PrimitiveItem*>(item)) {
            return primitive;
        }
    }
    return nullptr;
}

void DiagramScene::startConnectionPreview(PrimitiveItem* source, const QPointF& cursorPos)
{
    cancelConnectionPreview();
    pendingSource_ = source;
    previewLine_ = new QGraphicsLineItem(QLineF(source->scenePos(), cursorPos));
    previewLine_->setZValue(2.0);
    previewLine_->setPen(QPen(QColor(QStringLiteral("#EF4444")), 2.0, Qt::DashLine));
    addItem(previewLine_);
}

void DiagramScene::cancelConnectionPreview()
{
    pendingSource_ = nullptr;
    if (previewLine_ != nullptr) {
        removeItem(previewLine_);
        delete previewLine_;
        previewLine_ = nullptr;
    }
}

bool DiagramScene::hasConnection(int firstId, int secondId) const
{
    for (const ConnectionLineItem* line : connections_) {
        if (line->matchesPair(firstId, secondId)) {
            return true;
        }
    }
    return false;
}

} // namespace oop_lab
