#include "StatisticsDialog.h"
#include "database/DatabaseManager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QHeaderView>

StatisticsDialog::StatisticsDialog(DatabaseManager* db, QWidget* parent)
    : QDialog(parent)
    , m_db(db)
{
    setWindowTitle("烧录统计");
    setMinimumSize(640, 480);

    auto* layout = new QVBoxLayout(this);

    // ── 筛选区 ───────────────────────────────────────────────
    auto* filterGroup = new QGroupBox("查询条件", this);
    auto* filterLayout = new QHBoxLayout(filterGroup);

    filterLayout->addWidget(new QLabel("通道:", this));
    m_cmbChannel = new QComboBox(this);
    m_cmbChannel->addItem("全部", "");
    m_cmbChannel->addItem("A", "A");
    m_cmbChannel->addItem("B", "B");
    m_cmbChannel->addItem("C", "C");
    m_cmbChannel->addItem("D", "D");
    filterLayout->addWidget(m_cmbChannel);

    filterLayout->addWidget(new QLabel("从:", this));
    m_dtFrom = new QDateTimeEdit(QDateTime::currentDateTime().addDays(-1), this);
    m_dtFrom->setDisplayFormat("yyyy-MM-dd HH:mm");
    filterLayout->addWidget(m_dtFrom);

    filterLayout->addWidget(new QLabel("至:", this));
    m_dtTo = new QDateTimeEdit(QDateTime::currentDateTime(), this);
    m_dtTo->setDisplayFormat("yyyy-MM-dd HH:mm");
    filterLayout->addWidget(m_dtTo);

    auto* btnRefresh = new QPushButton("查询", this);
    connect(btnRefresh, &QPushButton::clicked, this, &StatisticsDialog::refresh);
    filterLayout->addWidget(btnRefresh);

    layout->addWidget(filterGroup);

    // ── 汇总数据 ─────────────────────────────────────────────
    auto* summaryGroup = new QGroupBox("汇总", this);
    auto* summaryLayout = new QHBoxLayout(summaryGroup);

    auto makeStatLabel = [&](const QString& prefix) -> QLabel* {
        auto* lbl = new QLabel(prefix + ": -", this);
        lbl->setObjectName("statLabel");
        summaryLayout->addWidget(lbl);
        return lbl;
    };

    m_lblTotal = makeStatLabel("总计");
    m_lblPass  = makeStatLabel("通过");
    m_lblFail  = makeStatLabel("失败");
    m_lblRate  = makeStatLabel("良率");
    layout->addWidget(summaryGroup);

    // ── 明细表格 ─────────────────────────────────────────────
    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({"ID", "通道", "结果", "自定义数据", "时间"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    layout->addWidget(m_table);

    // 关闭按钮
    auto* btnClose = new QPushButton("关闭", this);
    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(btnClose, 0, Qt::AlignRight);

    refresh();
}

void StatisticsDialog::refresh()
{
    if (!m_db) return;

    QString chId = m_cmbChannel->currentData().toString();
    QDateTime from = m_dtFrom->dateTime();
    QDateTime to   = m_dtTo->dateTime();

    // 统计汇总
    auto stats = m_db->queryStats(chId, from, to);
    m_lblTotal->setText(QString("总计: %1").arg(stats.total));
    m_lblPass->setText(QString("通过: %1").arg(stats.passCount));
    m_lblFail->setText(QString("失败: %1").arg(stats.failCount));
    m_lblRate->setText(QString("良率: %1%").arg(stats.passRate, 0, 'f', 1));

    // 明细记录
    auto records = m_db->queryRecords(500, chId);
    m_table->setRowCount(records.size());

    for (int i = 0; i < records.size(); ++i) {
        const auto& r = records[i];
        m_table->setItem(i, 0, new QTableWidgetItem(QString::number(r.id)));
        m_table->setItem(i, 1, new QTableWidgetItem(r.channelId));
        auto* resultItem = new QTableWidgetItem(r.success ? "✓ 成功" : "✗ 失败");
        resultItem->setForeground(r.success ? QColor("#00cc00") : QColor("#ff4444"));
        m_table->setItem(i, 2, resultItem);
        m_table->setItem(i, 3, new QTableWidgetItem(r.customData));
        m_table->setItem(i, 4, new QTableWidgetItem(
            r.burnTime.toString("yyyy-MM-dd HH:mm:ss")));
    }
}
