#include "ChannelWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QStyle>

ChannelWidget::ChannelWidget(const QString& channelId, QWidget* parent)
    : QWidget(parent)
    , m_channelId(channelId)
{
    setObjectName("ChannelWidget");
    setMinimumSize(160, 220);

    // ── 外框 ─────────────────────────────────────────────────
    auto* frame = new QFrame(this);
    frame->setObjectName("channelFrame");
    frame->setFrameShape(QFrame::StyledPanel);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(frame);

    auto* layout = new QVBoxLayout(frame);
    layout->setSpacing(6);
    layout->setContentsMargins(10, 10, 10, 10);

    // 通道ID标题
    m_labelId = new QLabel(QString("通道 %1").arg(channelId), frame);
    m_labelId->setObjectName("channelTitle");
    m_labelId->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_labelId);

    // 状态标签
    m_labelState = new QLabel("空闲", frame);
    m_labelState->setObjectName("channelState");
    m_labelState->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_labelState);

    // 进度条（烧录中显示动画）
    m_progress = new QProgressBar(frame);
    m_progress->setRange(0, 0);   // 不确定进度模式
    m_progress->setVisible(false);
    m_progress->setFixedHeight(8);
    m_progress->setTextVisible(false);
    layout->addWidget(m_progress);

    // 计数显示
    m_labelCount = new QLabel("通过: 0  失败: 0", frame);
    m_labelCount->setObjectName("channelCount");
    m_labelCount->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_labelCount);

    // 自定义数据
    m_labelData = new QLabel("", frame);
    m_labelData->setObjectName("channelData");
    m_labelData->setAlignment(Qt::AlignCenter);
    m_labelData->setWordWrap(true);
    layout->addWidget(m_labelData);

    layout->addStretch();

    // 按钮行
    auto* btnLayout = new QHBoxLayout;
    m_btnBurn  = new QPushButton("开始", frame);
    m_btnReset = new QPushButton("复位", frame);
    m_btnBurn->setObjectName("btnBurn");
    m_btnReset->setObjectName("btnReset");
    btnLayout->addWidget(m_btnBurn);
    btnLayout->addWidget(m_btnReset);
    layout->addLayout(btnLayout);

    connect(m_btnBurn,  &QPushButton::clicked,
            this, [this]() { emit burnRequested(m_channelId); });
    connect(m_btnReset, &QPushButton::clicked,
            this, [this]() { emit resetRequested(m_channelId); });

    applyStateStyle(BurnerController::State::Idle);
}

void ChannelWidget::setState(BurnerController::State state)
{
    m_state = state;
    applyStateStyle(state);

    bool burning = (state == BurnerController::State::Burning ||
                    state == BurnerController::State::Triggering);
    m_progress->setVisible(burning);
    m_btnBurn->setEnabled(state == BurnerController::State::Idle);
}

void ChannelWidget::setPassCount(int pass, int fail)
{
    m_labelCount->setText(QString("通过: %1  失败: %2").arg(pass).arg(fail));
}

void ChannelWidget::setCustomData(const QString& data)
{
    m_labelData->setText(data.left(24));  // 最多显示24字符
}

void ChannelWidget::applyStateStyle(BurnerController::State state)
{
    QString stateText;
    QString stateClass;

    switch (state) {
    case BurnerController::State::Idle:
        stateText  = "空闲";
        stateClass = "idle";
        break;
    case BurnerController::State::Triggering:
        stateText  = "触发中...";
        stateClass = "burning";
        break;
    case BurnerController::State::Burning:
        stateText  = "烧录中...";
        stateClass = "burning";
        break;
    case BurnerController::State::ResultCheck:
        stateText  = "检查结果";
        stateClass = "burning";
        break;
    case BurnerController::State::Pass:
        stateText  = "✓ 成功";
        stateClass = "pass";
        break;
    case BurnerController::State::Fail:
        stateText  = "✗ 失败";
        stateClass = "fail";
        break;
    case BurnerController::State::Error:
        stateText  = "⚠ 错误";
        stateClass = "error";
        break;
    }

    m_labelState->setText(stateText);
    m_labelState->setProperty("stateClass", stateClass);

    // 强制刷新样式
    m_labelState->style()->unpolish(m_labelState);
    m_labelState->style()->polish(m_labelState);

    // 更新卡片边框颜色
    QFrame* frame = findChild<QFrame*>("channelFrame");
    if (frame) {
        frame->setProperty("stateClass", stateClass);
        frame->style()->unpolish(frame);
        frame->style()->polish(frame);
    }
}
