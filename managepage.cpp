/**
 * @file managepage.cpp
 * @brief 投票管理页实现。
 *
 * @author ClassToolsLab
 *
 * Copyright 2025-2026 ClassToolsLab
 *
 * This file is part of ClassSuite.
 *
 * ClassSuite is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * ClassSuite is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with ClassSuite. If not, see <https://www.gnu.org/licenses/>.
 */
#include "managepage.h"

#include "polleditordialog.h"

#include <QBrush>
#include <QColor>
#include <QDir>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpacerItem>
#include <QTableWidget>
#include <QUuid>
#include <QVBoxLayout>

namespace {

constexpr int kColTitle = 0;
constexpr int kColStatus = 1;
constexpr int kColBallots = 2;
constexpr int kColDeadline = 3;
constexpr int kColCreated = 4;

QString safeFileName(const QString &title) {
    QString name = title;
    for (const QChar &ch : QStringLiteral("\\/:*?\"<>|"))
        name.replace(ch, QLatin1Char('_'));
    name = name.trimmed();
    return name.isEmpty() ? QStringLiteral("投票") : name;
}

QString createdText(const QDateTime &time) {
    return time.isValid() ? time.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                          : QStringLiteral("—");
}

QString deadlineText(const VotePoll &poll) {
    return poll.deadline.isValid()
               ? poll.deadline.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
               : QStringLiteral("—");
}

} // namespace

ManagePage::ManagePage(VoteStore *store, QWidget *parent)
    : QWidget(parent), m_store(store) {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(12);

    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(8);
    auto *topLabel = new QLabel(QStringLiteral("投票管理"), this);
    topLabel->setStyleSheet(QStringLiteral("font-size:18px;font-weight:600;"));
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(QStringLiteral("搜索投票标题"));
    m_search->setMaximumWidth(260);
    m_voteButton = new QPushButton(QStringLiteral("去投票"), this);
    topRow->addWidget(topLabel);
    topRow->addStretch(1);
    topRow->addWidget(m_search);
    topRow->addWidget(m_voteButton);
    root->addLayout(topRow);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels(
        {QStringLiteral("投票"), QStringLiteral("状态"),
         QStringLiteral("选票"), QStringLiteral("截止时间"),
         QStringLiteral("创建时间")});
    m_table->horizontalHeader()->setSectionResizeMode(
        kColTitle, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(
        kColStatus, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(
        kColBallots, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(
        kColDeadline, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(
        kColCreated, QHeaderView::Fixed);
    m_table->setColumnWidth(kColStatus, 90);
    m_table->setColumnWidth(kColBallots, 130);
    m_table->setColumnWidth(kColDeadline, 150);
    m_table->setColumnWidth(kColCreated, 150);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->setWordWrap(false);
    root->addWidget(m_table, 1);

    m_emptyHint = new QLabel(
        QStringLiteral("还没有投票。点击「新建投票」创建第一个投票。"), this);
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setStyleSheet(QStringLiteral("color:#8A8A8A;padding:24px;"));
    // 空列表时用上下两个弹簧把提示语居中，避免提示语和按钮之间出现突兀的空白。
    m_emptyTopSpacer =
        new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
    m_emptyBottomSpacer =
        new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
    root->addSpacerItem(m_emptyTopSpacer);
    root->addWidget(m_emptyHint);
    root->addSpacerItem(m_emptyBottomSpacer);

    auto *buttonGrid = new QGridLayout;
    buttonGrid->setHorizontalSpacing(8);
    buttonGrid->setVerticalSpacing(8);
    m_addButton = new QPushButton(QStringLiteral("新建投票"), this);
    m_addButton->setObjectName(QStringLiteral("primaryButton"));
    m_editButton = new QPushButton(QStringLiteral("编辑"), this);
    m_duplicateButton = new QPushButton(QStringLiteral("复制"), this);
    m_deleteButton = new QPushButton(QStringLiteral("删除"), this);
    m_toggleButton = new QPushButton(QStringLiteral("结束投票"), this);
    m_resetButton = new QPushButton(QStringLiteral("重置选票"), this);
    m_importButton = new QPushButton(QStringLiteral("导入投票"), this);
    m_exportButton = new QPushButton(QStringLiteral("导出投票"), this);
    buttonGrid->addWidget(m_addButton, 0, 0);
    buttonGrid->addWidget(m_editButton, 0, 1);
    buttonGrid->addWidget(m_duplicateButton, 0, 2);
    buttonGrid->addWidget(m_deleteButton, 0, 3);
    buttonGrid->addWidget(m_toggleButton, 1, 0);
    buttonGrid->addWidget(m_resetButton, 1, 1);
    buttonGrid->addWidget(m_importButton, 1, 2);
    buttonGrid->addWidget(m_exportButton, 1, 3);
    root->addLayout(buttonGrid);

    m_message = new QLabel(this);
    m_message->setWordWrap(true);
    root->addWidget(m_message);

    connect(m_addButton, &QPushButton::clicked, this, &ManagePage::createPoll);
    connect(m_editButton, &QPushButton::clicked, this, &ManagePage::editPoll);
    connect(m_duplicateButton, &QPushButton::clicked, this,
            &ManagePage::duplicatePoll);
    connect(m_deleteButton, &QPushButton::clicked, this, &ManagePage::deletePoll);
    connect(m_toggleButton, &QPushButton::clicked, this, &ManagePage::toggleOpen);
    connect(m_resetButton, &QPushButton::clicked, this,
            &ManagePage::resetBallots);
    connect(m_importButton, &QPushButton::clicked, this, &ManagePage::importPoll);
    connect(m_exportButton, &QPushButton::clicked, this, &ManagePage::exportPoll);
    connect(m_voteButton, &QPushButton::clicked, this, &ManagePage::voteRequested);
    connect(m_search, &QLineEdit::textChanged, this,
            [this](const QString &) { applyFilter(); });
    connect(m_table, &QTableWidget::itemSelectionChanged, this,
            &ManagePage::onSelectionChanged);
    connect(m_table, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editPoll(); });
    connect(m_store, &VoteStore::changed, this, &ManagePage::refresh);

    refresh();
}

void ManagePage::refresh() {
    const QString wanted = selectedPollId();
    const QSignalBlocker blocker(m_table);

    m_table->setRowCount(0);
    const QList<VotePoll> &polls = m_store->polls();
    m_table->setRowCount(polls.size());
    for (int row = 0; row < polls.size(); ++row) {
        const VotePoll &poll = polls.at(row);

        auto *titleItem = new QTableWidgetItem(poll.title);
        titleItem->setData(Qt::UserRole, poll.id);
        titleItem->setToolTip(poll.title);
        m_table->setItem(row, kColTitle, titleItem);

        auto *statusItem = new QTableWidgetItem(poll.statusText());
        statusItem->setTextAlignment(Qt::AlignCenter);
        statusItem->setForeground(
            QBrush(poll.isOpen() ? QColor(0x10, 0x7C, 0x10)
                                 : QColor(0x8A, 0x8A, 0x8A)));
        m_table->setItem(row, kColStatus, statusItem);

        QString ballots = QStringLiteral("%1 张").arg(poll.ballotCount());
        if (!poll.anonymous)
            ballots += QStringLiteral(" / %1 人").arg(poll.voterCount());
        auto *ballotItem = new QTableWidgetItem(ballots);
        ballotItem->setTextAlignment(Qt::AlignCenter);
        m_table->setItem(row, kColBallots, ballotItem);

        auto *deadlineItem = new QTableWidgetItem(deadlineText(poll));
        deadlineItem->setTextAlignment(Qt::AlignCenter);
        m_table->setItem(row, kColDeadline, deadlineItem);

        auto *createdItem = new QTableWidgetItem(createdText(poll.createdAt));
        createdItem->setTextAlignment(Qt::AlignCenter);
        m_table->setItem(row, kColCreated, createdItem);
    }

    bool restored = false;
    if (!wanted.isEmpty()) {
        for (int row = 0; row < m_table->rowCount(); ++row) {
            if (m_table->item(row, kColTitle)->data(Qt::UserRole).toString() ==
                wanted) {
                m_table->selectRow(row);
                restored = true;
                break;
            }
        }
    }
    if (!restored && !polls.isEmpty())
        m_table->selectRow(0);

    const bool empty = polls.isEmpty();
    m_table->setVisible(!empty);
    m_emptyHint->setVisible(empty);
    const QSizePolicy::Policy spacerPolicy =
        empty ? QSizePolicy::Expanding : QSizePolicy::Fixed;
    m_emptyTopSpacer->changeSize(0, 0, QSizePolicy::Minimum, spacerPolicy);
    m_emptyBottomSpacer->changeSize(0, 0, QSizePolicy::Minimum, spacerPolicy);
    layout()->invalidate();
    applyFilter();
    updateButtons();
}

QString ManagePage::selectedPollId() const {
    const int row = m_table->currentRow();
    if (row < 0)
        return QString();
    auto *item = m_table->item(row, kColTitle);
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void ManagePage::selectPoll(const QString &id) {
    for (int row = 0; row < m_table->rowCount(); ++row) {
        auto *item = m_table->item(row, kColTitle);
        if (item && item->data(Qt::UserRole).toString() == id) {
            m_table->selectRow(row);
            m_table->scrollToItem(item);
            return;
        }
    }
}

void ManagePage::updateButtons() {
    const VotePoll *poll = m_store->pollById(selectedPollId());
    const bool has = poll != nullptr;
    m_editButton->setEnabled(has);
    m_duplicateButton->setEnabled(has);
    m_deleteButton->setEnabled(has);
    m_toggleButton->setEnabled(has);
    m_resetButton->setEnabled(has);
    m_exportButton->setEnabled(has);
    m_toggleButton->setText(poll && poll->closed
                                ? QStringLiteral("重新开放")
                                : QStringLiteral("结束投票"));
    m_voteButton->setEnabled(!m_store->polls().isEmpty());
}

void ManagePage::applyFilter() {
    const QString keyword = m_search->text().trimmed();
    for (int row = 0; row < m_table->rowCount(); ++row) {
        auto *item = m_table->item(row, kColTitle);
        const bool match =
            keyword.isEmpty() ||
            (item && item->text().contains(keyword, Qt::CaseInsensitive));
        m_table->setRowHidden(row, !match);
        if (!match && row == m_table->currentRow())
            m_table->clearSelection();
    }
}

void ManagePage::showMessage(const QString &text, bool error) {
    m_message->setStyleSheet(
        error ? QStringLiteral("color:#C42B1C;")
              : QStringLiteral("color:#107C10;"));
    m_message->setText(text);
}

void ManagePage::onSelectionChanged() {
    const VotePoll *poll = m_store->pollById(selectedPollId());
    if (poll)
        m_store->setCurrentPollId(poll->id);
    updateButtons();
}

void ManagePage::createPoll() {
    PollEditorDialog dialog(m_store, nullptr, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const QString id = m_store->addPoll(dialog.poll());
    if (id.isEmpty()) {
        showMessage(QStringLiteral("新建投票失败，请检查标题与选项。"), true);
        return;
    }
    selectPoll(id);
    showMessage(QStringLiteral("已创建投票「%1」。").arg(dialog.poll().title));
}

void ManagePage::editPoll() {
    const VotePoll *poll = m_store->pollById(selectedPollId());
    if (!poll) {
        showMessage(QStringLiteral("请先选择要编辑的投票。"), true);
        return;
    }
    const VotePoll snapshot = *poll;
    PollEditorDialog dialog(m_store, &snapshot, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    if (!m_store->updatePoll(dialog.poll())) {
        showMessage(QStringLiteral("保存投票失败。"), true);
        return;
    }
    selectPoll(dialog.poll().id);
    showMessage(QStringLiteral("已保存投票「%1」。").arg(dialog.poll().title));
}

void ManagePage::duplicatePoll() {
    const QString id = selectedPollId();
    const VotePoll *poll = m_store->pollById(id);
    if (!poll) {
        showMessage(QStringLiteral("请先选择要复制的投票。"), true);
        return;
    }
    const QString title = poll->title;
    const QString newPollId = m_store->duplicatePoll(id);
    if (newPollId.isEmpty()) {
        showMessage(QStringLiteral("复制投票失败。"), true);
        return;
    }
    selectPoll(newPollId);
    showMessage(QStringLiteral("已复制为「%1（副本）」，选票已清空。").arg(title));
}

void ManagePage::deletePoll() {
    const VotePoll *poll = m_store->pollById(selectedPollId());
    if (!poll) {
        showMessage(QStringLiteral("请先选择要删除的投票。"), true);
        return;
    }
    const auto answer = QMessageBox::question(
        this, QStringLiteral("删除投票"),
        QStringLiteral("确定删除「%1」及其 %2 张选票吗？此操作不可恢复。")
            .arg(poll->title)
            .arg(poll->ballotCount()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    const QString title = poll->title;
    m_store->removePoll(poll->id);
    showMessage(QStringLiteral("已删除投票「%1」。").arg(title));
}

void ManagePage::toggleOpen() {
    const VotePoll *poll = m_store->pollById(selectedPollId());
    if (!poll) {
        showMessage(QStringLiteral("请先选择投票。"), true);
        return;
    }
    const QString title = poll->title;
    const bool close = !poll->closed;
    if (close) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("结束投票"),
            QStringLiteral("结束「%1」后将不再接受新选票，是否继续？")
                .arg(title),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
        if (answer != QMessageBox::Yes)
            return;
    }
    m_store->setClosed(poll->id, close);
    showMessage(close ? QStringLiteral("已结束「%1」。").arg(title)
                      : QStringLiteral("已重新开放「%1」。").arg(title));
}

void ManagePage::resetBallots() {
    const VotePoll *poll = m_store->pollById(selectedPollId());
    if (!poll) {
        showMessage(QStringLiteral("请先选择投票。"), true);
        return;
    }
    if (poll->ballotCount() == 0) {
        showMessage(QStringLiteral("该投票还没有选票，无需重置。"));
        return;
    }
    const auto answer = QMessageBox::question(
        this, QStringLiteral("重置选票"),
        QStringLiteral("将删除「%1」的全部 %2 张选票，且不可恢复。\n"
                       "是否继续？")
            .arg(poll->title)
            .arg(poll->ballotCount()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    const QString title = poll->title;
    m_store->resetBallots(poll->id);
    showMessage(QStringLiteral("已清空「%1」的全部选票。").arg(title));
}

void ManagePage::importPoll() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入投票"), m_store->dataDir(),
        QStringLiteral("投票 JSON (*.json)"));
    if (path.isEmpty())
        return;

    VotePoll poll;
    QString error;
    if (!VoteStore::readPollFile(path, &poll, &error)) {
        QMessageBox::warning(this, QStringLiteral("导入失败"), error);
        return;
    }
    poll.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    poll.createdAt = QDateTime::currentDateTime();
    const QString id = m_store->addPoll(poll);
    if (id.isEmpty()) {
        showMessage(QStringLiteral("导入投票失败。"), true);
        return;
    }
    selectPoll(id);
    showMessage(QStringLiteral("已导入投票「%1」（%2 个选项，%3 张选票）。")
                    .arg(poll.title)
                    .arg(poll.options.size())
                    .arg(poll.ballotCount()));
}

void ManagePage::exportPoll() {
    const VotePoll *poll = m_store->pollById(selectedPollId());
    if (!poll) {
        showMessage(QStringLiteral("请先选择要导出的投票。"), true);
        return;
    }
    const QString suggested =
        QDir(m_store->dataDir())
            .filePath(safeFileName(poll->title) + QStringLiteral(".json"));
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出投票"), suggested,
        QStringLiteral("投票 JSON (*.json)"));
    if (path.isEmpty())
        return;
    QString error;
    if (!VoteStore::writePollFile(path, *poll, &error)) {
        QMessageBox::warning(this, QStringLiteral("导出失败"), error);
        return;
    }
    showMessage(QStringLiteral("已导出投票「%1」到 %2。")
                    .arg(poll->title, path));
}
