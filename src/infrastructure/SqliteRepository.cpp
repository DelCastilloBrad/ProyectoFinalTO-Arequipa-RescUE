#include "infrastructure/SqliteRepository.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
namespace are {
namespace {
void sqlError(const QSqlError &e) {
    if (e.nativeErrorCode() == "5" || e.nativeErrorCode() == "6")
        throw StorageConflict("La base está ocupada. Intente nuevamente.");
    throw ValidationError("Error de persistencia: " + e.text());
}
void execute(QSqlQuery &q, const QString &sql) {
    if (!q.exec(sql))
        sqlError(q.lastError());
}
struct Connection {
    QString name = QUuid::createUuid().toString();
    QSqlDatabase db;
    explicit Connection(const QString &path) {
        db = QSqlDatabase::addDatabase("QSQLITE", name);
        db.setDatabaseName(path);
        db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=3000");
        if (!db.open()) {
            auto error = db.lastError();
            db = QSqlDatabase();
            QSqlDatabase::removeDatabase(name);
            sqlError(error);
        }
    }
    ~Connection() {
        db.close();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(name);
    }
};
Snapshot read(QSqlDatabase &db, qint64 *revision = nullptr) {
    QSqlQuery q(db);
    execute(q, "SELECT payload,revision FROM are_native_state WHERE id=1");
    require(q.next(), "Falta el estado de la aplicación.");
    QJsonParseError e;
    auto doc = QJsonDocument::fromJson(q.value(0).toByteArray(), &e);
    require(e.error == QJsonParseError::NoError && doc.isObject(),
            "El estado guardado no es válido. Se conserva sin cambios.");
    if (revision)
        *revision = q.value(1).toLongLong();
    return Snapshot::fromJson(doc.object());
}
} // namespace
SqliteRepository::SqliteRepository(QString path, bool demo) : filePath(QFileInfo(path).absoluteFilePath()) {
    require(QDir().mkpath(QFileInfo(filePath).absolutePath()), "No se puede crear la carpeta de datos.");
    Connection c(filePath);
    QSqlQuery q(c.db);
    execute(q, "PRAGMA journal_mode=WAL");
    execute(q, "CREATE TABLE IF NOT EXISTS are_native_state(id INTEGER PRIMARY KEY CHECK(id=1),payload TEXT "
               "NOT NULL,revision INTEGER NOT NULL)");
    execute(q, "BEGIN IMMEDIATE");
    try {
        execute(q, "SELECT count(*) FROM are_native_state");
        q.next();
        bool empty = q.value(0).toInt() == 0;
        if (empty) {
            auto s = demo ? Snapshot::demo() : Snapshot::empty();
            q.prepare("INSERT INTO are_native_state VALUES(1,?,0)");
            q.addBindValue(QString::fromUtf8(QJsonDocument(s.toJson()).toJson(QJsonDocument::Compact)));
            if (!q.exec())
                sqlError(q.lastError());
        }
        read(c.db);
        execute(q, "COMMIT");
    } catch (...) {
        q.exec("ROLLBACK");
        throw;
    }
}
Snapshot SqliteRepository::load() const {
    Connection c(filePath);
    return read(c.db);
}
Result SqliteRepository::transact(const std::function<Result(Snapshot &)> &action) {
    Connection c(filePath);
    QSqlQuery q(c.db);
    execute(q, "BEGIN IMMEDIATE");
    try {
        qint64 revision;
        auto s = read(c.db, &revision);
        auto result = action(s);
        s.validate();
        q.prepare("UPDATE are_native_state SET payload=?,revision=revision+1 WHERE id=1 AND revision=?");
        q.addBindValue(QString::fromUtf8(QJsonDocument(s.toJson()).toJson(QJsonDocument::Compact)));
        q.addBindValue(revision);
        if (!q.exec())
            sqlError(q.lastError());
        require(q.numRowsAffected() == 1, "Conflicto de versión al guardar.");
        execute(q, "COMMIT");
        return result;
    } catch (...) {
        q.exec("ROLLBACK");
        throw;
    }
}
} // namespace are
