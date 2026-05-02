#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QTableWidget>
#include "core/MachineConfig.h"

/**
 * @brief 机台参数配置对话框
 *
 * 支持编辑 machine_config.json 中的所有参数：
 *  - 通道启用/GPIO引脚分配
 *  - GPIO信号模式
 *  - 串口机台模式
 *  - 自定义数据格式
 *  - MES接口
 */
class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SettingsDialog(const MachineConfig& config, QWidget* parent = nullptr);

    /**
     * @brief 获取用户编辑后的配置（仅在 Accepted 后有效）
     */
    MachineConfig result() const { return m_config; }

signals:
    void configSaved(const MachineConfig& config);

private slots:
    void onAccept();

private:
    void buildChannelTable();
    void loadFromConfig();
    MachineConfig readFromUI() const;

    MachineConfig m_config;

    // GPIO 模式
    QComboBox* m_cmbGpioMode{nullptr};

    // 通道表格 (行=通道, 列=enabled/ctrl/s1/s2/s3)
    QTableWidget* m_tblChannels{nullptr};

    // 串口模式
    QCheckBox* m_chkSerialEnabled{nullptr};
    QLineEdit* m_edtPort{nullptr};
    QSpinBox*  m_spnBaud{nullptr};

    // 自定义数据
    QCheckBox* m_chkCustomEnabled{nullptr};
    QLineEdit* m_edtFormat{nullptr};
    QSpinBox*  m_spnStartSeq{nullptr};

    // MES
    QCheckBox* m_chkMesEnabled{nullptr};
    QLineEdit* m_edtMesUrl{nullptr};
    QSpinBox*  m_spnMesTimeout{nullptr};
};
