#pragma once
#include <QMainWindow>
#include <QLabel>
#include <QHBoxLayout>
#include <QVector>
#include "core/ChannelManager.h"

class ChannelWidget;
class LogPanel;

/**
 * @brief 主窗口
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onBurnAll();
    void onResetAll();
    void onOpenSettings();
    void onShowStats();
    void onChannelStateChanged(const QString& chId, BurnerController::State state);
    void onBurnFinished(const QString& chId, bool success,
                        const QString& customData, const QDateTime& time);
    void onLogMessage(const QString& chId, const QString& msg);
    void onErrorOccurred(const QString& chId, const QString& detail);
    void onInitCompleted(bool success, const QString& detail);
    void updateStatusBar();

private:
    void buildUI();
    void buildToolBar();
    void buildChannelArea();
    void buildStatusBar();
    void connectManager();
    void loadStyleSheet();

    ChannelManager*      m_manager{nullptr};
    QVector<ChannelWidget*> m_channelWidgets;
    LogPanel*            m_logPanel{nullptr};

    // 状态栏标签
    QLabel* m_lblStatus{nullptr};
    QLabel* m_lblGpioBackend{nullptr};
    QLabel* m_lblTotalStats{nullptr};

    // 总计统计
    int m_totalPass{0};
    int m_totalFail{0};

    QString m_configPath;
};
