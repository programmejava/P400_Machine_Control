#pragma once
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QString>
#include "core/BurnerController.h"

/**
 * @brief 单通道状态卡片控件
 *
 * 显示通道ID、状态（颜色指示）、进度条、计数，以及单通道控制按钮。
 */
class ChannelWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ChannelWidget(const QString& channelId, QWidget* parent = nullptr);

    void setState(BurnerController::State state);
    void setPassCount(int pass, int fail);
    void setCustomData(const QString& data);

    QString channelId() const { return m_channelId; }

signals:
    void burnRequested(const QString& channelId);
    void resetRequested(const QString& channelId);

private:
    void applyStateStyle(BurnerController::State state);

    QString       m_channelId;
    QLabel*       m_labelId{nullptr};
    QLabel*       m_labelState{nullptr};
    QLabel*       m_labelCount{nullptr};
    QLabel*       m_labelData{nullptr};
    QProgressBar* m_progress{nullptr};
    QPushButton*  m_btnBurn{nullptr};
    QPushButton*  m_btnReset{nullptr};

    BurnerController::State m_state{BurnerController::State::Idle};
};
