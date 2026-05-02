#pragma once
#include <QString>
#include <QDateTime>
#include <QVector>

struct BurnRecord {
    qint64    id{0};
    QString   channelId;
    bool      success{false};
    QString   customData;
    QDateTime burnTime;
};

/**
 * @brief SQLite 烧录记录数据库管理
 */
class DatabaseManager
{
public:
    DatabaseManager() = default;
    ~DatabaseManager();

    bool init(const QString& dbPath);

    void insertRecord(const QString& channelId, bool success,
                      const QString& customData, const QDateTime& time);

    /**
     * @brief 查询统计数据
     * @param channelId  为空则统计所有通道
     * @param from/to    时间范围（无效QDateTime表示不限）
     */
    struct Stats {
        int total{0};
        int passCount{0};
        int failCount{0};
        double passRate{0.0};
    };

    Stats queryStats(const QString& channelId = QString(),
                     const QDateTime& from = QDateTime(),
                     const QDateTime& to   = QDateTime()) const;

    QVector<BurnRecord> queryRecords(int limit = 200,
                                     const QString& channelId = QString()) const;

private:
    void createTable();
    QString m_dbPath;
    QString m_connName;
};
