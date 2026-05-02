#pragma once
#include <QWidget>
#include <QTextEdit>
#include <QPushButton>
#include <QCheckBox>

/**
 * @brief 实时操作日志面板
 */
class LogPanel : public QWidget
{
    Q_OBJECT
public:
    explicit LogPanel(QWidget* parent = nullptr);

public slots:
    void appendLog(const QString& channelId, const QString& msg);
    void clearLog();

private:
    QTextEdit*   m_textEdit{nullptr};
    QPushButton* m_btnClear{nullptr};
    QCheckBox*   m_chkAutoScroll{nullptr};
    int          m_lineCount{0};
    static constexpr int kMaxLines = 2000;
};
