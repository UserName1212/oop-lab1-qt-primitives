#include "database/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
#include <algorithm>
#include <atomic>

namespace oop_lab {

namespace {
std::atomic<int> gConnectionCounter{0};

QString generateConnectionName()
{
    const int index = ++gConnectionCounter;
    return QStringLiteral("oop_lab_sqlite_%1").arg(index);
}
} // namespace

DatabaseManager::DatabaseManager(const QString& connectionName)
    : connectionName_(connectionName.isEmpty() ? generateConnectionName() : connectionName)
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::open(const QString& databasePath)
{
    close();

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName_);
    db.setDatabaseName(databasePath);

    if (!db.open()) {
        lastError_ = db.lastError().text();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(connectionName_);
        return false;
    }

    isOpen_ = true;
    if (!initializeSchema()) {
        close();
        return false;
    }

    lastError_.clear();
    return true;
}

void DatabaseManager::close()
{
    if (!isOpen_ && !QSqlDatabase::contains(connectionName_)) {
        return;
    }

    {
        QSqlDatabase db = QSqlDatabase::database(connectionName_, false);
        if (db.isOpen()) {
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(connectionName_);
    isOpen_ = false;
}

bool DatabaseManager::isOpen() const
{
    return isOpen_;
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(connectionName_, false);
}

QString DatabaseManager::connectionName() const
{
    return connectionName_;
}

QString DatabaseManager::lastError() const
{
    return lastError_;
}

bool DatabaseManager::initializeSchema()
{
    QSqlDatabase db = database();
    QSqlQuery query(db);

    if (!query.exec(QStringLiteral("PRAGMA foreign_keys = ON;"))) {
        lastError_ = query.lastError().text();
        return false;
    }

    const QStringList ddlStatements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS primitives ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  shape_type TEXT NOT NULL,"
            "  connected_ids TEXT NOT NULL DEFAULT '',"
            "  type_count INTEGER NOT NULL DEFAULT 0"
            ");"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS primitive_geometry ("
            "  primitive_id INTEGER PRIMARY KEY,"
            "  pos_x REAL NOT NULL,"
            "  pos_y REAL NOT NULL,"
            "  width REAL NOT NULL,"
            "  height REAL NOT NULL,"
            "  sides INTEGER NOT NULL DEFAULT 5,"
            "  FOREIGN KEY (primitive_id) REFERENCES primitives(id) ON DELETE CASCADE"
            ");"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS connections ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  source_id INTEGER NOT NULL,"
            "  target_id INTEGER NOT NULL,"
            "  UNIQUE(source_id, target_id),"
            "  FOREIGN KEY (source_id) REFERENCES primitives(id) ON DELETE CASCADE,"
            "  FOREIGN KEY (target_id) REFERENCES primitives(id) ON DELETE CASCADE"
            ");")
    };

    for (const QString& ddl : ddlStatements) {
        if (!query.exec(ddl)) {
            lastError_ = query.lastError().text();
            return false;
        }
    }

    return true;
}

std::optional<PrimitiveRecord> DatabaseManager::addPrimitive(const PrimitiveSpec& spec)
{
    if (!isOpen_) {
        lastError_ = QStringLiteral("База данных не открыта.");
        return std::nullopt;
    }

    QSqlDatabase db = database();
    if (!db.transaction()) {
        lastError_ = db.lastError().text();
        return std::nullopt;
    }

    QSqlQuery insertPrimitive(db);
    insertPrimitive.prepare(QStringLiteral(
        "INSERT INTO primitives (shape_type, connected_ids, type_count) "
        "VALUES (:shape_type, '', 0);"));
    insertPrimitive.bindValue(QStringLiteral(":shape_type"), shapeTypeToString(spec.type));

    if (!insertPrimitive.exec()) {
        lastError_ = insertPrimitive.lastError().text();
        db.rollback();
        return std::nullopt;
    }

    const int newId = insertPrimitive.lastInsertId().toInt();

    QSqlQuery insertGeom(db);
    insertGeom.prepare(QStringLiteral(
        "INSERT INTO primitive_geometry (primitive_id, pos_x, pos_y, width, height, sides) "
        "VALUES (:id, :x, :y, :w, :h, :sides);"));
    insertGeom.bindValue(QStringLiteral(":id"), newId);
    insertGeom.bindValue(QStringLiteral(":x"), spec.position.x());
    insertGeom.bindValue(QStringLiteral(":y"), spec.position.y());
    insertGeom.bindValue(QStringLiteral(":w"), std::max(10.0, spec.width));
    insertGeom.bindValue(QStringLiteral(":h"), std::max(10.0, spec.height));
    insertGeom.bindValue(QStringLiteral(":sides"), std::max(3, spec.sides));

    if (!insertGeom.exec()) {
        lastError_ = insertGeom.lastError().text();
        db.rollback();
        return std::nullopt;
    }

    if (!recalculateTypeCount(spec.type)) {
        db.rollback();
        return std::nullopt;
    }

    if (!db.commit()) {
        lastError_ = db.lastError().text();
        db.rollback();
        return std::nullopt;
    }

    lastError_.clear();
    return primitiveById(newId);
}

bool DatabaseManager::removePrimitive(int primitiveId)
{
    if (!isOpen_) {
        lastError_ = QStringLiteral("База данных не открыта.");
        return false;
    }

    const auto existing = primitiveById(primitiveId);
    if (!existing.has_value()) {
        lastError_ = QStringLiteral("Фигура с ID %1 не найдена.").arg(primitiveId);
        return false;
    }

    const QList<int> neighbors = connectedNeighborIds(primitiveId);

    QSqlDatabase db = database();
    if (!db.transaction()) {
        lastError_ = db.lastError().text();
        return false;
    }

    QSqlQuery delConn(db);
    delConn.prepare(QStringLiteral(
        "DELETE FROM connections WHERE source_id = :id OR target_id = :id;"));
    delConn.bindValue(QStringLiteral(":id"), primitiveId);
    if (!delConn.exec()) {
        lastError_ = delConn.lastError().text();
        db.rollback();
        return false;
    }

    QSqlQuery delGeom(db);
    delGeom.prepare(QStringLiteral(
        "DELETE FROM primitive_geometry WHERE primitive_id = :id;"));
    delGeom.bindValue(QStringLiteral(":id"), primitiveId);
    if (!delGeom.exec()) {
        lastError_ = delGeom.lastError().text();
        db.rollback();
        return false;
    }

    QSqlQuery delPrim(db);
    delPrim.prepare(QStringLiteral("DELETE FROM primitives WHERE id = :id;"));
    delPrim.bindValue(QStringLiteral(":id"), primitiveId);
    if (!delPrim.exec()) {
        lastError_ = delPrim.lastError().text();
        db.rollback();
        return false;
    }

    for (int neighborId : neighbors) {
        if (!syncConnectedIds(neighborId)) {
            db.rollback();
            return false;
        }
    }

    if (!recalculateTypeCount(existing->type)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        lastError_ = db.lastError().text();
        db.rollback();
        return false;
    }

    lastError_.clear();
    return true;
}

bool DatabaseManager::addConnection(int firstId, int secondId)
{
    if (!isOpen_) {
        lastError_ = QStringLiteral("База данных не открыта.");
        return false;
    }
    if (firstId == secondId) {
        lastError_ = QStringLiteral("Нельзя связать фигуру саму с собой.");
        return false;
    }
    if (!primitiveExists(firstId) || !primitiveExists(secondId)) {
        lastError_ = QStringLiteral("Одна из связываемых фигур не существует.");
        return false;
    }
    if (connectionExists(firstId, secondId)) {
        lastError_ = QStringLiteral("Связь между фигурами #%1 и #%2 уже существует.")
                         .arg(firstId)
                         .arg(secondId);
        return false;
    }

    const int sourceId = std::min(firstId, secondId);
    const int targetId = std::max(firstId, secondId);

    QSqlDatabase db = database();
    if (!db.transaction()) {
        lastError_ = db.lastError().text();
        return false;
    }

    QSqlQuery insertConn(db);
    insertConn.prepare(QStringLiteral(
        "INSERT INTO connections (source_id, target_id) VALUES (:src, :dst);"));
    insertConn.bindValue(QStringLiteral(":src"), sourceId);
    insertConn.bindValue(QStringLiteral(":dst"), targetId);
    if (!insertConn.exec()) {
        lastError_ = insertConn.lastError().text();
        db.rollback();
        return false;
    }

    if (!syncConnectedIds(sourceId) || !syncConnectedIds(targetId)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        lastError_ = db.lastError().text();
        db.rollback();
        return false;
    }

    lastError_.clear();
    return true;
}

bool DatabaseManager::removeConnection(int firstId, int secondId)
{
    if (!isOpen_) {
        lastError_ = QStringLiteral("База данных не открыта.");
        return false;
    }

    const int sourceId = std::min(firstId, secondId);
    const int targetId = std::max(firstId, secondId);

    QSqlDatabase db = database();
    if (!db.transaction()) {
        lastError_ = db.lastError().text();
        return false;
    }

    QSqlQuery delConn(db);
    delConn.prepare(QStringLiteral(
        "DELETE FROM connections WHERE source_id = :src AND target_id = :dst;"));
    delConn.bindValue(QStringLiteral(":src"), sourceId);
    delConn.bindValue(QStringLiteral(":dst"), targetId);
    if (!delConn.exec()) {
        lastError_ = delConn.lastError().text();
        db.rollback();
        return false;
    }

    if (!syncConnectedIds(sourceId) || !syncConnectedIds(targetId)) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        lastError_ = db.lastError().text();
        db.rollback();
        return false;
    }

    lastError_.clear();
    return true;
}

bool DatabaseManager::connectionExists(int firstId, int secondId) const
{
    if (!isOpen_ || firstId == secondId) {
        return false;
    }

    const int sourceId = std::min(firstId, secondId);
    const int targetId = std::max(firstId, secondId);

    QSqlQuery query(database());
    query.prepare(QStringLiteral(
        "SELECT 1 FROM connections WHERE source_id = :src AND target_id = :dst LIMIT 1;"));
    query.bindValue(QStringLiteral(":src"), sourceId);
    query.bindValue(QStringLiteral(":dst"), targetId);
    return query.exec() && query.next();
}

bool DatabaseManager::updatePrimitivePosition(int primitiveId, const QPointF& position)
{
    if (!isOpen_) {
        lastError_ = QStringLiteral("База данных не открыта.");
        return false;
    }

    QSqlQuery query(database());
    query.prepare(QStringLiteral(
        "UPDATE primitive_geometry SET pos_x = :x, pos_y = :y WHERE primitive_id = :id;"));
    query.bindValue(QStringLiteral(":x"), position.x());
    query.bindValue(QStringLiteral(":y"), position.y());
    query.bindValue(QStringLiteral(":id"), primitiveId);

    if (!query.exec()) {
        lastError_ = query.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::clearAll()
{
    if (!isOpen_) {
        return false;
    }

    QSqlDatabase db = database();
    if (!db.transaction()) {
        lastError_ = db.lastError().text();
        return false;
    }

    QSqlQuery query(db);
    const QStringList statements = {
        QStringLiteral("DELETE FROM connections;"),
        QStringLiteral("DELETE FROM primitive_geometry;"),
        QStringLiteral("DELETE FROM primitives;")
    };
    for (const QString& sql : statements) {
        if (!query.exec(sql)) {
            lastError_ = query.lastError().text();
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        lastError_ = db.lastError().text();
        db.rollback();
        return false;
    }
    return true;
}

std::optional<PrimitiveRecord> DatabaseManager::primitiveById(int primitiveId) const
{
    if (!isOpen_) {
        return std::nullopt;
    }

    QSqlQuery query(database());
    query.prepare(QStringLiteral(
        "SELECT p.id, p.shape_type, p.connected_ids, p.type_count, "
        "       COALESCE(g.pos_x, 0.0), COALESCE(g.pos_y, 0.0), "
        "       COALESCE(g.width, 100.0), COALESCE(g.height, 70.0), "
        "       COALESCE(g.sides, 5) "
        "FROM primitives p "
        "LEFT JOIN primitive_geometry g ON g.primitive_id = p.id "
        "WHERE p.id = :id;"));
    query.bindValue(QStringLiteral(":id"), primitiveId);

    if (!query.exec() || !query.next()) {
        return std::nullopt;
    }

    PrimitiveRecord record;
    record.id = query.value(0).toInt();
    record.type = shapeTypeFromString(query.value(1).toString()).value_or(ShapeType::Rectangle);
    record.connectedIdsText = query.value(2).toString();
    record.connectedIds = parseConnectedIds(record.connectedIdsText);
    record.typeCount = query.value(3).toInt();
    record.position = QPointF(query.value(4).toDouble(), query.value(5).toDouble());
    record.width = query.value(6).toDouble();
    record.height = query.value(7).toDouble();
    record.sides = query.value(8).toInt();
    return record;
}

QList<PrimitiveRecord> DatabaseManager::allPrimitives() const
{
    QList<PrimitiveRecord> records;
    if (!isOpen_) {
        return records;
    }

    QSqlQuery query(database());
    if (!query.exec(QStringLiteral(
            "SELECT p.id, p.shape_type, p.connected_ids, p.type_count, "
            "       COALESCE(g.pos_x, 0.0), COALESCE(g.pos_y, 0.0), "
            "       COALESCE(g.width, 100.0), COALESCE(g.height, 70.0), "
            "       COALESCE(g.sides, 5) "
            "FROM primitives p "
            "LEFT JOIN primitive_geometry g ON g.primitive_id = p.id "
            "ORDER BY p.id ASC;"))) {
        return records;
    }

    while (query.next()) {
        PrimitiveRecord record;
        record.id = query.value(0).toInt();
        record.type = shapeTypeFromString(query.value(1).toString()).value_or(ShapeType::Rectangle);
        record.connectedIdsText = query.value(2).toString();
        record.connectedIds = parseConnectedIds(record.connectedIdsText);
        record.typeCount = query.value(3).toInt();
        record.position = QPointF(query.value(4).toDouble(), query.value(5).toDouble());
        record.width = query.value(6).toDouble();
        record.height = query.value(7).toDouble();
        record.sides = query.value(8).toInt();
        records.append(record);
    }
    return records;
}

QList<ConnectionRecord> DatabaseManager::allConnections() const
{
    QList<ConnectionRecord> list;
    if (!isOpen_) {
        return list;
    }

    QSqlQuery query(database());
    if (!query.exec(QStringLiteral(
            "SELECT source_id, target_id FROM connections ORDER BY source_id ASC, target_id ASC;"))) {
        return list;
    }

    while (query.next()) {
        list.append(ConnectionRecord{query.value(0).toInt(), query.value(1).toInt()});
    }
    return list;
}

int DatabaseManager::totalCount() const
{
    if (!isOpen_) {
        return 0;
    }

    QSqlQuery query(database());
    if (query.exec(QStringLiteral("SELECT COUNT(*) FROM primitives;")) && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

int DatabaseManager::countByType(ShapeType type) const
{
    if (!isOpen_) {
        return 0;
    }

    QSqlQuery query(database());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM primitives WHERE shape_type = :type;"));
    query.bindValue(QStringLiteral(":type"), shapeTypeToString(type));
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

bool DatabaseManager::recalculateTypeCount(ShapeType type)
{
    const QString typeStr = shapeTypeToString(type);
    QSqlDatabase db = database();

    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM primitives WHERE shape_type = :type;"));
    countQuery.bindValue(QStringLiteral(":type"), typeStr);
    if (!countQuery.exec() || !countQuery.next()) {
        lastError_ = countQuery.lastError().text();
        return false;
    }
    const int total = countQuery.value(0).toInt();

    QSqlQuery updateQuery(db);
    updateQuery.prepare(QStringLiteral(
        "UPDATE primitives SET type_count = :count WHERE shape_type = :type;"));
    updateQuery.bindValue(QStringLiteral(":count"), total);
    updateQuery.bindValue(QStringLiteral(":type"), typeStr);
    if (!updateQuery.exec()) {
        lastError_ = updateQuery.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::syncConnectedIds(int primitiveId)
{
    const QList<int> neighbors = connectedNeighborIds(primitiveId);
    const QString formatted = formatConnectedIds(neighbors);

    QSqlQuery updateQuery(database());
    updateQuery.prepare(QStringLiteral(
        "UPDATE primitives SET connected_ids = :connected WHERE id = :id;"));
    updateQuery.bindValue(QStringLiteral(":connected"), formatted);
    updateQuery.bindValue(QStringLiteral(":id"), primitiveId);
    if (!updateQuery.exec()) {
        lastError_ = updateQuery.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::primitiveExists(int primitiveId) const
{
    QSqlQuery query(database());
    query.prepare(QStringLiteral("SELECT 1 FROM primitives WHERE id = :id LIMIT 1;"));
    query.bindValue(QStringLiteral(":id"), primitiveId);
    return query.exec() && query.next();
}

QList<int> DatabaseManager::connectedNeighborIds(int primitiveId) const
{
    QList<int> neighbors;
    QSqlQuery query(database());
    query.prepare(QStringLiteral(
        "SELECT CASE WHEN source_id = :id THEN target_id ELSE source_id END AS neighbor_id "
        "FROM connections "
        "WHERE source_id = :id OR target_id = :id "
        "ORDER BY neighbor_id ASC;"));
    query.bindValue(QStringLiteral(":id"), primitiveId);

    if (!query.exec()) {
        return neighbors;
    }
    while (query.next()) {
        neighbors.append(query.value(0).toInt());
    }
    return neighbors;
}

QString DatabaseManager::formatConnectedIds(const QList<int>& ids)
{
    if (ids.isEmpty()) {
        return QStringLiteral("");
    }
    QStringList parts;
    parts.reserve(ids.size());
    for (int id : ids) {
        parts.append(QString::number(id));
    }
    return parts.join(QStringLiteral(", "));
}

QList<int> DatabaseManager::parseConnectedIds(const QString& text)
{
    QList<int> result;
    const QStringList parts = text.split(QLatin1Char(','), Qt::SkipEmptyParts);
    for (const QString& part : parts) {
        bool ok = false;
        const int value = part.trimmed().toInt(&ok);
        if (ok) {
            result.append(value);
        }
    }
    return result;
}

} // namespace oop_lab
