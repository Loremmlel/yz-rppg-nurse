#include "HomePage.h"
#include "../../util/StyleLoader.h"

#include <QHBoxLayout>
#include <QFrame>

HomePage::HomePage(QWidget *parent) : QWidget(parent) {
    initUI();
    StyleLoader::apply(this, QStringLiteral(":/styles/home.qss"));
}

void HomePage::initUI() {
    auto *pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(16, 16, 16, 16);
    pageLayout->setSpacing(12);

    // ——— 顶部工具栏 ———
    auto *toolBar = new QFrame(this);
    toolBar->setObjectName("homeToolBar");
    auto *toolLayout = new QHBoxLayout(toolBar);
    toolLayout->setContentsMargins(12, 8, 12, 8);

    auto *titleLabel = new QLabel(QStringLiteral("病区总览"), toolBar);
    titleLabel->setObjectName("homeTitle");
    toolLayout->addWidget(titleLabel);

    toolLayout->addStretch();

    m_wardSelector = new QComboBox(toolBar);
    m_wardSelector->setObjectName("wardSelector");
    m_wardSelector->setPlaceholderText(QStringLiteral("选择病区..."));
    toolLayout->addWidget(m_wardSelector);

    pageLayout->addWidget(toolBar);

    // ——— 滚动区域 ———
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setObjectName("homeScrollArea");
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_scrollContent = new QWidget();
    m_scrollContent->setObjectName("homeScrollContent");
    m_contentLayout = new QVBoxLayout(m_scrollContent);
    m_contentLayout->setContentsMargins(0, 0, 0, 0);
    m_contentLayout->setSpacing(16);

    // 空状态提示（默认显示）
    m_emptyHint = new QLabel(QStringLiteral("请选择病区，或等待数据加载…"), m_scrollContent);
    m_emptyHint->setObjectName("emptyHint");
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_contentLayout->addWidget(m_emptyHint);
    m_contentLayout->addStretch();

    m_scrollArea->setWidget(m_scrollContent);
    pageLayout->addWidget(m_scrollArea);

    // 病区切换信号
    connect(m_wardSelector, &QComboBox::currentTextChanged,
            this, [this](const QString &text) {
                if (!text.isEmpty()) {
                    emit wardChanged(text);
                }
            });
}

void HomePage::onWardListReady(const QStringList &wardCodes) {
    // 保留当前选中项（如果仍然存在于新列表中）
    const auto previousCode = m_wardSelector->currentText();

    m_wardSelector->blockSignals(true);
    m_wardSelector->clear();
    m_wardSelector->addItems(wardCodes);

    const int idx = m_wardSelector->findText(previousCode);
    if (idx >= 0) {
        m_wardSelector->setCurrentIndex(idx);
    } else if (!wardCodes.isEmpty()) {
        // 默认选第一个，并触发加载
        m_wardSelector->setCurrentIndex(0);
    }
    m_wardSelector->blockSignals(false);

    // 手动触发一次加载
    if (m_wardSelector->currentIndex() >= 0) {
        emit wardChanged(m_wardSelector->currentText());
    }
}

void HomePage::onRoomsReady(const QString &wardCode, const QVector<Room> &rooms) {
    // 仅更新当前选中病区的数据
    if (wardCode != m_wardSelector->currentText()) {
        return;
    }

    // 清除旧卡片
    for (auto *card : m_roomCards) {
        m_contentLayout->removeWidget(card);
        card->deleteLater();
    }
    m_roomCards.clear();

    // 清除空状态提示和弹簧
    if (m_emptyHint) {
        m_emptyHint->hide();
    }

    if (rooms.isEmpty() && m_emptyHint) {
        m_emptyHint->setText(QStringLiteral("当前病区暂无病房数据"));
        m_emptyHint->show();
        return;
    }

    // 重新移除底部弹簧（后面会重新添加）
    if (auto *stretchItem = m_contentLayout->itemAt(m_contentLayout->count() - 1);
        stretchItem && stretchItem->spacerItem()) {
        m_contentLayout->removeItem(stretchItem);
        delete stretchItem;
    }

    for (const auto &room : rooms) {
        auto *card = new RoomCard(m_scrollContent);
        card->setData(room);
        m_contentLayout->addWidget(card);
        m_roomCards.append(card);
    }

    m_contentLayout->addStretch();
}

void HomePage::onNetworkError(const QString &message) {
    // 清除旧卡片并显示错误信息
    for (auto *card : m_roomCards) {
        m_contentLayout->removeWidget(card);
        card->deleteLater();
    }
    m_roomCards.clear();

    if (m_emptyHint) {
        m_emptyHint->setText(QStringLiteral("网络错误：%1").arg(message));
        m_emptyHint->show();
    }
}

