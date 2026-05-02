#include "SettingsDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QTabWidget>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>

SettingsDialog::SettingsDialog(const MachineConfig& config, QWidget* parent)
    : QDialog(parent)
    , m_config(config)
{
    setWindowTitle("机台参数配置");
    setMinimumSize(580, 540);

    auto* mainLayout = new QVBoxLayout(this);
    auto* tabs = new QTabWidget(this);

    // ════════════════════════════════════════════════
    // Tab 1：通道与GPIO配置
    // ════════════════════════════════════════════════
    auto* tabGpio = new QWidget;
    auto* gpioLayout = new QVBoxLayout(tabGpio);

    // GPIO信号模式
    auto* modeLayout = new QHBoxLayout;
    modeLayout->addWidget(new QLabel("GPIO信号模式:", tabGpio));
    m_cmbGpioMode = new QComboBox(tabGpio);
    m_cmbGpioMode->addItem("模式1（默认：STAT3=1空闲）", 1);
    m_cmbGpioMode->addItem("模式2（STAT1=1空闲）",       2);
    m_cmbGpioMode->addItem("模式3（全0空闲）",            3);
    m_cmbGpioMode->addItem("模式4（全0空闲，STAT3忙碌）",4);
    modeLayout->addWidget(m_cmbGpioMode);
    modeLayout->addStretch();
    gpioLayout->addLayout(modeLayout);

    // 通道引脚表
    gpioLayout->addWidget(new QLabel("通道GPIO引脚配置（BCM编号）:", tabGpio));
    m_tblChannels = new QTableWidget(4, 6, tabGpio);
    m_tblChannels->setHorizontalHeaderLabels(
        {"通道", "启用", "CTRL引脚", "STAT1引脚", "STAT2引脚", "STAT3引脚"});
    m_tblChannels->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_tblChannels->setEditTriggers(QAbstractItemView::AllEditTriggers);
    m_tblChannels->verticalHeader()->setVisible(false);
    buildChannelTable();
    gpioLayout->addWidget(m_tblChannels);

    tabs->addTab(tabGpio, "通道/GPIO");

    // ════════════════════════════════════════════════
    // Tab 2：串口机台模式
    // ════════════════════════════════════════════════
    auto* tabSerial = new QWidget;
    auto* serialLayout = new QFormLayout(tabSerial);

    m_chkSerialEnabled = new QCheckBox("启用串口机台模式", tabSerial);
    serialLayout->addRow(m_chkSerialEnabled);

    m_edtPort = new QLineEdit(tabSerial);
    m_edtPort->setPlaceholderText("/dev/ttyUSB0");
    serialLayout->addRow("串口设备:", m_edtPort);

    m_spnBaud = new QSpinBox(tabSerial);
    m_spnBaud->setRange(1200, 921600);
    m_spnBaud->setSingleStep(9600);
    serialLayout->addRow("波特率:", m_spnBaud);

    tabs->addTab(tabSerial, "串口模式");

    // ════════════════════════════════════════════════
    // Tab 3：自定义数据
    // ════════════════════════════════════════════════
    auto* tabData = new QWidget;
    auto* dataLayout = new QFormLayout(tabData);

    m_chkCustomEnabled = new QCheckBox("启用自定义数据写入", tabData);
    dataLayout->addRow(m_chkCustomEnabled);

    m_edtFormat = new QLineEdit(tabData);
    m_edtFormat->setPlaceholderText("SN{YYYYMMDD}{seq:06d}");
    dataLayout->addRow("格式模板:", m_edtFormat);

    auto* hintLabel = new QLabel(
        "占位符：{YYYYMMDD} 日期  {HHMMSS} 时间  {seq:Nd} N位序号", tabData);
    hintLabel->setObjectName("hintLabel");
    hintLabel->setWordWrap(true);
    dataLayout->addRow(hintLabel);

    m_spnStartSeq = new QSpinBox(tabData);
    m_spnStartSeq->setRange(1, 9999999);
    dataLayout->addRow("起始序号:", m_spnStartSeq);

    tabs->addTab(tabData, "自定义数据");

    // ════════════════════════════════════════════════
    // Tab 4：MES集成
    // ════════════════════════════════════════════════
    auto* tabMes = new QWidget;
    auto* mesLayout = new QFormLayout(tabMes);

    m_chkMesEnabled = new QCheckBox("启用MES上报", tabMes);
    mesLayout->addRow(m_chkMesEnabled);

    m_edtMesUrl = new QLineEdit(tabMes);
    m_edtMesUrl->setPlaceholderText("http://mes-server/api/burn");
    mesLayout->addRow("MES接口URL:", m_edtMesUrl);

    m_spnMesTimeout = new QSpinBox(tabMes);
    m_spnMesTimeout->setRange(500, 30000);
    m_spnMesTimeout->setSuffix(" ms");
    mesLayout->addRow("超时:", m_spnMesTimeout);

    tabs->addTab(tabMes, "MES集成");

    // ════════════════════════════════════════════════
    mainLayout->addWidget(tabs);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttons);

    loadFromConfig();
}

// ── 初始化通道表格行 ──────────────────────────────────────────
void SettingsDialog::buildChannelTable()
{
    const char ids[] = {'A', 'B', 'C', 'D'};
    for (int row = 0; row < 4; ++row) {
        // 列0：通道ID（不可编辑）
        auto* idItem = new QTableWidgetItem(QString(QChar(ids[row])));
        idItem->setFlags(idItem->flags() & ~Qt::ItemIsEditable);
        m_tblChannels->setItem(row, 0, idItem);

        // 列1：启用复选框
        auto* chk = new QCheckBox;
        auto* container = new QWidget;
        auto* l = new QHBoxLayout(container);
        l->addWidget(chk);
        l->setAlignment(Qt::AlignCenter);
        l->setContentsMargins(0,0,0,0);
        m_tblChannels->setCellWidget(row, 1, container);

        // 列2~5：引脚编号
        for (int col = 2; col <= 5; ++col)
            m_tblChannels->setItem(row, col, new QTableWidgetItem("-1"));
    }
}

// ── 从配置加载到UI ────────────────────────────────────────────
void SettingsDialog::loadFromConfig()
{
    // GPIO模式
    for (int i = 0; i < m_cmbGpioMode->count(); ++i) {
        if (m_cmbGpioMode->itemData(i).toInt() == m_config.gpioSignalMode) {
            m_cmbGpioMode->setCurrentIndex(i);
            break;
        }
    }

    // 通道
    for (int row = 0; row < 4 && row < (int)m_config.channels.size(); ++row) {
        const auto& ch = m_config.channels[row];
        // 启用复选框
        auto* container = qobject_cast<QWidget*>(m_tblChannels->cellWidget(row, 1));
        if (container) {
            auto* chk = container->findChild<QCheckBox*>();
            if (chk) chk->setChecked(ch.enabled);
        }
        auto setPin = [&](int col, int val) {
            if (auto* item = m_tblChannels->item(row, col))
                item->setText(QString::number(val));
        };
        setPin(2, ch.gpio_ctrl);
        setPin(3, ch.gpio_stat1);
        setPin(4, ch.gpio_stat2);
        setPin(5, ch.gpio_stat3);
    }

    // 串口
    m_chkSerialEnabled->setChecked(m_config.serialMode.enabled);
    m_edtPort->setText(QString::fromStdString(m_config.serialMode.port));
    m_spnBaud->setValue(m_config.serialMode.baud);

    // 自定义数据
    m_chkCustomEnabled->setChecked(m_config.customData.enabled);
    m_edtFormat->setText(QString::fromStdString(m_config.customData.format));
    m_spnStartSeq->setValue(m_config.customData.startSeq);

    // MES
    m_chkMesEnabled->setChecked(m_config.mes.enabled);
    m_edtMesUrl->setText(QString::fromStdString(m_config.mes.url));
    m_spnMesTimeout->setValue(m_config.mes.timeoutMs);
}

// ── 从UI读取配置 ──────────────────────────────────────────────
MachineConfig SettingsDialog::readFromUI() const
{
    MachineConfig cfg = m_config;

    cfg.gpioSignalMode = m_cmbGpioMode->currentData().toInt();

    const char ids[] = {'A', 'B', 'C', 'D'};
    cfg.channels.resize(4);
    for (int row = 0; row < 4; ++row) {
        auto& ch = cfg.channels[row];
        ch.id = std::string(1, ids[row]);

        auto* container = qobject_cast<QWidget*>(m_tblChannels->cellWidget(row, 1));
        if (container) {
            auto* chk = container->findChild<QCheckBox*>();
            ch.enabled = chk ? chk->isChecked() : false;
        }
        auto getPin = [&](int col) -> int {
            auto* item = m_tblChannels->item(row, col);
            return item ? item->text().toInt() : -1;
        };
        ch.gpio_ctrl  = getPin(2);
        ch.gpio_stat1 = getPin(3);
        ch.gpio_stat2 = getPin(4);
        ch.gpio_stat3 = getPin(5);
    }

    cfg.serialMode.enabled = m_chkSerialEnabled->isChecked();
    cfg.serialMode.port    = m_edtPort->text().toStdString();
    cfg.serialMode.baud    = m_spnBaud->value();

    cfg.customData.enabled  = m_chkCustomEnabled->isChecked();
    cfg.customData.format   = m_edtFormat->text().toStdString();
    cfg.customData.startSeq = m_spnStartSeq->value();

    cfg.mes.enabled   = m_chkMesEnabled->isChecked();
    cfg.mes.url       = m_edtMesUrl->text().toStdString();
    cfg.mes.timeoutMs = m_spnMesTimeout->value();

    return cfg;
}

void SettingsDialog::onAccept()
{
    m_config = readFromUI();
    emit configSaved(m_config);
    accept();
}
