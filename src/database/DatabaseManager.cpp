#include "DatabaseManager.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QUuid>

DatabaseManager::~DatabaseManager()
{
    QString name = m_connName;
    if (!name.isEmpty()) {
        QSqlDatabase::removeDatabase(name);
    }
}

bool DatabaseManager::init(const QString& dbPath)
{
    m_dbPath    = dbPath;
    m_connName  = QUuid::createUuid().toString(QUuid::WithoutBraces);

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", m_connName);
    db.setDatabaseName(dbPath);

    if (!db.open()) {
        qWarning() << "数据库打开失败:" << db.lastError().text();
        return false;
    }
    createTable();
    return true;
}

void DatabaseManager::createTable()
{
    QSqlDatabase db = QSqlDatabase::database(m_connName);
    QSqlQuery q(db);
    q.exec(R"(
        CREATE TABLE IF NOT EXISTS burn_records (
            id          INTEGER PRIMARY KEY AUTOINCREMENT,
            channel_id  TEXT    NOT NULL,
            success     INTEGER NOT NULL,
            custom_data TEXT,
            burn_time   TEXT    NOT NULL
        )
    )");
    // 加索引，方便统计查询
    q.exec("CREATE INDEX IF NOT EXISTS idx_channel ON burn_records(channel_id)");
    q.exec("CREATE INDEX IF NOT EXISTS idx_time    ON burn_records(burn_time)");
}

void DatabaseManager::insertRecord(const QString& channelId, bool success,
                                   const QString& customData, const QDateTime& time)
{
    QSqlDatabase db = QSqlDatabase::database(m_connName);
    QSqlQuery q(db);
    q.prepare(R"(
        INSERT INTO burn_records (channel_id, success, custom_data, burn_time)
        VALUES (:ch, :ok, :data, :t)
    )");
    q.bindValue(":ch",   channelId);
    q.bindValue(":ok",   success ? 1 : 0);
    q.bindValue(":data", customData);
    q.bindValue(":t",    time.toString(Qt::ISODate));
    if (!q.exec())
        qWarning() << "insertRecord 失败:" << q.lastError().text();
}

DatabaseManager::Stats DatabaseManager::queryStats(const QString& channelId,
                                                    const QDateTime& from,
                                                    const QDateTime& to) const
{
    QSqlDatabase db = QSqlDatabase::database(m_connName);
    QSqlQuery q(db);

    QString sql = "SELECT COUNT(*), SUM(success) FROM burn_records WHERE 1=1";
    if (!channelId.isEmpty())
        sql += " AND channel_id = :ch";
    if (from.isValid())
        sql += " AND burn_time >= :from";
    if (to.isValid())
        sql += " AND burn_time <= :to";

    q.prepare(sql);
    if (!channelId.isEmpty()) q.bindValue(":ch",   channelId);
    if (from.isValid())       q.bindValue(":from", from.toString(Qt::ISODate));
    if (to.isValid())         q.bindValue(":to",   to.toString(Qt::ISODate));

    Stats s;
    if (q.exec() && q.next()) {
        s.total     = q.value(0).toInt();
        s.passCount = q.value(1).toInt();
        s.failCount = s.total - s.passCount;
        s.passRate  = s.total > 0 ? (100.0 * s.passCount / s.total) : 0.0;
    }
    return s;
}

QVector<BurnRecord> DatabaseManager::queryRecords(int limit,
                                                   const QString& channelId) const
{
    QSqlDatabase db = QSqlDatabase::database(m_connName);
    QSqlQuery q(db);

    QString sql = "SELECT id,channel_id,success,custom_data,burn_time "
                  "FROM burn_records";
    if (!channelId.isEmpty())
        sql += " WHERE channel_id = :ch";
    sql += " ORDER BY id DESC LIMIT :lim";

    q.prepare(sql);
    if (!channelId.isEmpty()) q.bindValue(":ch", channelId);
    q.bindValue(":lim", limit);

    QVector<BurnRecord> records;
    if (q.exec()) {
        while (q.next()) {
            BurnRecord r;
            r.id         = q.value(0).toLongLong();
            r.channelId  = q.value(1).toString();
            r.success    = q.value(2).toInt() != 0;
            r.customData = q.value(3).toString();
            r.burnTime   = QDateTime::fromString(q.value(4).toString(), Qt::ISODate);
            records.append(r);
        }
    }
    return records;
}
