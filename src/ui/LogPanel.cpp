#include "LogPanel.h"
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDateTime>
#include <QScrollBar>

LogPanel::LogPanel(QWidget* parent)
    : QWidget(parent)
{
    setObjectName("LogPanel");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    // 工具栏
    auto* toolBar = new QHBoxLayout;
    auto* labelTitle = new QLabel("操作日志", this);
    labelTitle->setObjectName("logTitle");
    m_chkAutoScroll = new QCheckBox("自动滚动", this);
    m_chkAutoScroll->setChecked(true);
    m_btnClear = new QPushButton("清除", this);
    m_btnClear->setFixedWidth(60);

    toolBar->addWidget(labelTitle);
    toolBar->addStretch();
    toolBar->addWidget(m_chkAutoScroll);
    toolBar->addWidget(m_btnClear);
    layout->addLayout(toolBar);

    // 日志文本框
    m_textEdit = new QTextEdit(this);
    m_textEdit->setObjectName("logTextEdit");
    m_textEdit->setReadOnly(true);
    m_textEdit->setFont(QFont("Monospace", 9));
    layout->addWidget(m_textEdit);

    connect(m_btnClear, &QPushButton::clicked, this, &LogPanel::clearLog);
}

void LogPanel::appendLog(const QString& channelId, const QString& msg)
{
    // 超出行数限制则截断旧行
    if (m_lineCount >= kMaxLines) {
        QTextCursor cur = m_textEdit->textCursor();
        cur.movePosition(QTextCursor::Start);
        cur.movePosition(QTextCursor::Down, QTextCursor::KeepAnchor, 200);
        cur.removeSelectedText();
        m_lineCount -= 200;
    }

    QString timestamp = QDateTime::currentDateTime().toString("MM-dd HH:mm:ss");
    QString colorTag  = (channelId == "SYS") ? "#888888" : "#00ccff";
    QString line = QString("<span style='color:%1;'>[%2][%3]</span> %4")
        .arg(colorTag)
        .arg(timestamp)
        .arg(channelId)
        .arg(msg.toHtmlEscaped());

    m_textEdit->append(line);
    m_lineCount++;

    if (m_chkAutoScroll->isChecked())
        m_textEdit->verticalScrollBar()->setValue(
            m_textEdit->verticalScrollBar()->maximum());
}

void LogPanel::clearLog()
{
    m_textEdit->clear();
    m_lineCount = 0;
}
