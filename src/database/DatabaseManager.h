#pragma once

#include "domain/PrimitiveRecord.h"
#include "domain/ShapeType.h"

#include <QList>
#include <QPointF>
#include <QSqlDatabase>
#include <QString>
#include <optional>

namespace oop_lab {

/**
 * @brief Manages SQLite persistence for primitives, their geometry, and dynamic connections.
 *
 * The main `primitives` table stores exactly the four domain columns exposed to QSqlTableModel:
 * `id`, `shape_type`, `connected_ids`, and `type_count`. Geometry and normalized edges are kept
 * in companion tables with foreign-key cascades so the scene can be restored across sessions.
 */
class DatabaseManager {
public:
    enum Column {
        ColId = 0,
        ColShapeType = 1,
        ColConnectedIds = 2,
        ColTypeCount = 3
    };

    explicit DatabaseManager(const QString& connectionName = QString());
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool open(const QString& databasePath);
    void close();

    bool isOpen() const;
    QSqlDatabase database() const;
    QString connectionName() const;
    QString lastError() const;

    std::optional<PrimitiveRecord> addPrimitive(const PrimitiveSpec& spec);
    bool removePrimitive(int primitiveId);

    bool addConnection(int firstId, int secondId);
    bool removeConnection(int firstId, int secondId);
    bool connectionExists(int firstId, int secondId) const;

    bool updatePrimitivePosition(int primitiveId, const QPointF& position);
    bool clearAll();

    std::optional<PrimitiveRecord> primitiveById(int primitiveId) const;
    QList<PrimitiveRecord> allPrimitives() const;
    QList<ConnectionRecord> allConnections() const;

    int totalCount() const;
    int countByType(ShapeType type) const;

private:
    bool initializeSchema();
    bool recalculateTypeCount(ShapeType type);
    bool syncConnectedIds(int primitiveId);
    bool primitiveExists(int primitiveId) const;
    QList<int> connectedNeighborIds(int primitiveId) const;

    static QString formatConnectedIds(const QList<int>& ids);
    static QList<int> parseConnectedIds(const QString& text);

    QString connectionName_;
    QString lastError_;
    bool isOpen_ = false;
};

} // namespace oop_lab
