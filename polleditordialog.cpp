/**
 * @file polleditordialog.cpp
 * @brief 新建 / 编辑投票对话框实现。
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
#include "polleditordialog.h"

#include <QCheckBox>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QVBoxLayout>

PollEditorDialog::PollEditorDialog(VoteStore *store, const VotePoll *existing,
                                   QWidget *parent)
    : QDialog(parent), m_store(store), m_editing(existing != nullptr) {
    if (existing)
        m_source = *existing;

    setWindowTitle(m_editing ? QStringLiteral("编辑投票")
                             : QStringLiteral("新建投票"));
    resize(560, 640);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 16);
    root->setSpacing(12);

    auto *basicBox = new QGroupBox(QStringLiteral("基本信息"), this);
    auto *basic = new QGridLayout(basicBox);
    basic->setContentsMargins(14, 14, 14, 12);
    basic->setHorizontalSpacing(10);
    basic->setVerticalSpacing(8);

    m_titleEdit = new QLineEdit(basicBox);
    m_titleEdit->setPlaceholderText(QStringLiteral("例如：周末活动投票"));
    m_descEdit = new QPlainTextEdit(basicBox);
    m_descEdit->setPlaceholderText(QStringLiteral("可选：补充说明投票目的"));
    m_descEdit->setFixedHeight(64);

    basic->addWidget(new QLabel(QStringLiteral("标题"), basicBox), 0, 0);
    basic->addWidget(m_titleEdit, 0, 1);
    basic->addWidget(new QLabel(QStringLiteral("说明"), basicBox), 1, 0,
                     Qt::AlignTop);
    basic->addWidget(m_descEdit, 1, 1);
    root->addWidget(basicBox);

    auto *optionsBox = new QGroupBox(QStringLiteral("选项"), this);
    auto *optionsLayout = new QVBoxLayout(optionsBox);
    optionsLayout->setContentsMargins(14, 14, 14, 12);
    optionsLayout->setSpacing(8);

    m_optionsList = new QListWidget(optionsBox);
    m_optionsList->setAlternatingRowColors(false);
    m_optionsList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_optionsList->setEditTriggers(QAbstractItemView::DoubleClicked |
                                   QAbstractItemView::EditKeyPressed);
    m_optionsList->setMinimumHeight(150);
    optionsLayout->addWidget(m_optionsList);

    auto *inputRow = new QHBoxLayout;
    inputRow->setSpacing(8);
    m_optionInput = new QLineEdit(optionsBox);
    m_optionInput->setPlaceholderText(QStringLiteral("输入选项后回车或点击「添加」"));
    auto *addButton = new QPushButton(QStringLiteral("添加"), optionsBox);
    inputRow->addWidget(m_optionInput, 1);
    inputRow->addWidget(addButton);
    optionsLayout->addLayout(inputRow);

    auto *optionButtons = new QHBoxLayout;
    optionButtons->setSpacing(8);
    auto *removeButton = new QPushButton(QStringLiteral("删除"), optionsBox);
    auto *upButton = new QPushButton(QStringLiteral("上移"), optionsBox);
    auto *downButton = new QPushButton(QStringLiteral("下移"), optionsBox);
    optionButtons->addWidget(removeButton);
    optionButtons->addWidget(upButton);
    optionButtons->addWidget(downButton);
    optionButtons->addStretch(1);
    optionsLayout->addLayout(optionButtons);
    root->addWidget(optionsBox, 1);

    auto *rulesBox = new QGroupBox(QStringLiteral("投票规则"), this);
    auto *rules = new QGridLayout(rulesBox);
    rules->setContentsMargins(14, 14, 14, 12);
    rules->setHorizontalSpacing(10);
    rules->setVerticalSpacing(8);

    m_multiBox = new QCheckBox(QStringLiteral("允许多选"), rulesBox);
    m_maxChoicesSpin = new QSpinBox(rulesBox);
    m_maxChoicesSpin->setRange(0, 99);
    m_maxChoicesSpin->setSpecialValueText(QStringLiteral("不限"));
    m_maxChoicesSpin->setSuffix(QStringLiteral(" 项"));
    m_anonymousBox = new QCheckBox(QStringLiteral("匿名投票"), rulesBox);
    m_changeBox = new QCheckBox(QStringLiteral("允许修改已投票"), rulesBox);
    m_liveBox = new QCheckBox(QStringLiteral("投票期间公开结果"), rulesBox);

    rules->addWidget(m_multiBox, 0, 0);
    rules->addWidget(new QLabel(QStringLiteral("最多可选"), rulesBox), 0, 1,
                     Qt::AlignRight);
    rules->addWidget(m_maxChoicesSpin, 0, 2);
    rules->addWidget(m_anonymousBox, 1, 0);
    rules->addWidget(m_changeBox, 1, 1, 1, 2);
    rules->addWidget(m_liveBox, 2, 0, 1, 3);

    m_deadlineBox = new QCheckBox(QStringLiteral("设置截止时间"), rulesBox);
    m_deadlineEdit = new QDateTimeEdit(rulesBox);
    m_deadlineEdit->setCalendarPopup(true);
    m_deadlineEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm"));
    rules->addWidget(m_deadlineBox, 3, 0);
    rules->addWidget(m_deadlineEdit, 3, 1, 1, 2);
    root->addWidget(rulesBox);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok |
                                         QDialogButtonBox::Cancel,
                                         this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    buttons->button(QDialogButtonBox::Ok)->setObjectName(
        QStringLiteral("primaryButton"));
    root->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this,
            &PollEditorDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this,
            &PollEditorDialog::reject);
    connect(addButton, &QPushButton::clicked, this,
            &PollEditorDialog::addOptionFromInput);
    connect(m_optionInput, &QLineEdit::returnPressed, this,
            &PollEditorDialog::addOptionFromInput);
    connect(removeButton, &QPushButton::clicked, this,
            &PollEditorDialog::removeSelectedOption);
    connect(upButton, &QPushButton::clicked, this,
            [this]() { moveSelectedOption(-1); });
    connect(downButton, &QPushButton::clicked, this,
            [this]() { moveSelectedOption(1); });
    connect(m_multiBox, &QCheckBox::toggled, this, [this](bool checked) {
        m_maxChoicesSpin->setEnabled(checked);
    });
    connect(m_anonymousBox, &QCheckBox::toggled, this,
            [this](bool checked) { m_changeBox->setEnabled(!checked); });
    connect(m_deadlineBox, &QCheckBox::toggled, this,
            [this](bool checked) { m_deadlineEdit->setEnabled(checked); });

    // 载入初值。
    if (m_editing) {
        m_titleEdit->setText(m_source.title);
        m_descEdit->setPlainText(m_source.description);
        for (const QString &option : m_source.options) {
            auto *item = new QListWidgetItem(option, m_optionsList);
            item->setFlags(item->flags() | Qt::ItemIsEditable);
        }
        m_multiBox->setChecked(m_source.multi);
        m_maxChoicesSpin->setValue(m_source.maxChoices);
        m_anonymousBox->setChecked(m_source.anonymous);
        m_changeBox->setChecked(m_source.allowChange);
        m_liveBox->setChecked(m_source.liveResults);
        m_deadlineBox->setChecked(m_source.deadline.isValid());
        m_deadlineEdit->setDateTime(
            m_source.deadline.isValid()
                ? m_source.deadline
                : QDateTime::currentDateTime().addDays(1));
    } else {
        const VoteSettings settings =
            m_store ? m_store->settings() : VoteSettings();
        m_multiBox->setChecked(settings.defaultMulti);
        m_maxChoicesSpin->setValue(settings.defaultMulti ? 2 : 0);
        m_anonymousBox->setChecked(settings.defaultAnonymous);
        m_changeBox->setChecked(true);
        m_liveBox->setChecked(settings.defaultLiveResults);
        m_deadlineBox->setChecked(false);
        m_deadlineEdit->setDateTime(
            QDateTime::currentDateTime().addDays(1));
    }

    m_maxChoicesSpin->setEnabled(m_multiBox->isChecked());
    m_changeBox->setEnabled(!m_anonymousBox->isChecked());
    m_deadlineEdit->setEnabled(m_deadlineBox->isChecked());
    m_titleEdit->setFocus();
}

void PollEditorDialog::addOptionFromInput() {
    const QString text = m_optionInput->text().trimmed();
    if (text.isEmpty())
        return;
    for (int i = 0; i < m_optionsList->count(); ++i) {
        if (m_optionsList->item(i)->text().compare(text, Qt::CaseInsensitive) ==
            0) {
            m_optionInput->selectAll();
            return;
        }
    }
    auto *item = new QListWidgetItem(text, m_optionsList);
    item->setFlags(item->flags() | Qt::ItemIsEditable);
    m_optionInput->clear();
    m_optionInput->setFocus();
}

void PollEditorDialog::removeSelectedOption() {
    const int row = m_optionsList->currentRow();
    if (row < 0)
        return;
    delete m_optionsList->takeItem(row);
}

void PollEditorDialog::moveSelectedOption(int offset) {
    const int row = m_optionsList->currentRow();
    const int target = row + offset;
    if (row < 0 || target < 0 || target >= m_optionsList->count())
        return;
    auto *item = m_optionsList->takeItem(row);
    m_optionsList->insertItem(target, item);
    m_optionsList->setCurrentRow(target);
}

QStringList PollEditorDialog::collectOptions() const {
    QStringList options;
    for (int i = 0; i < m_optionsList->count(); ++i) {
        const QString text = m_optionsList->item(i)->text().trimmed();
        if (!text.isEmpty())
            options.append(text);
    }
    return options;
}

QList<VoteBallot> PollEditorDialog::remapBallots(const QStringList &newOptions,
                                                 int *droppedBallots,
                                                 int *droppedChoices) const {
    QList<VoteBallot> result;
    if (droppedBallots)
        *droppedBallots = 0;
    if (droppedChoices)
        *droppedChoices = 0;
    if (!m_editing)
        return result;

    const bool multi = m_multiBox->isChecked();
    const int maxChoices = multi ? m_maxChoicesSpin->value() : 1;

    for (const VoteBallot &ballot : m_source.ballots) {
        QList<int> mapped;
        QSet<int> seen;
        for (int oldIndex : ballot.choices) {
            if (oldIndex < 0 || oldIndex >= m_source.options.size())
                continue;
            const QString text = m_source.options.value(oldIndex);
            const int newIndex = newOptions.indexOf(text);
            if (newIndex < 0 || seen.contains(newIndex))
                continue;
            seen.insert(newIndex);
            mapped.append(newIndex);
        }
        const int before = mapped.size();
        if (!multi && mapped.size() > 1)
            mapped = mapped.mid(0, 1);
        else if (multi && maxChoices > 0 && mapped.size() > maxChoices)
            mapped = mapped.mid(0, maxChoices);
        if (droppedChoices)
            *droppedChoices += before - mapped.size();

        if (mapped.isEmpty()) {
            if (droppedBallots)
                ++*droppedBallots;
            continue;
        }
        VoteBallot stored = ballot;
        stored.choices = mapped;
        result.append(stored);
    }
    return result;
}

void PollEditorDialog::accept() {
    const QString title = m_titleEdit->text().trimmed();
    if (title.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("无法保存"),
                             QStringLiteral("请填写投票标题。"));
        m_titleEdit->setFocus();
        return;
    }

    const QStringList options = collectOptions();
    if (options.size() < 2) {
        QMessageBox::warning(this, QStringLiteral("无法保存"),
                             QStringLiteral("至少需要两个选项。"));
        return;
    }

    QSet<QString> seenOptions;
    for (const QString &option : options) {
        const QString key = option.toLower();
        if (seenOptions.contains(key)) {
            QMessageBox::warning(
                this, QStringLiteral("无法保存"),
                QStringLiteral("选项「%1」重复了，请修改后再保存。").arg(option));
            return;
        }
        seenOptions.insert(key);
    }

    const bool multi = m_multiBox->isChecked();
    int maxChoices = multi ? m_maxChoicesSpin->value() : 1;
    if (maxChoices > options.size())
        maxChoices = options.size();

    int droppedBallots = 0;
    int droppedChoices = 0;
    const QList<VoteBallot> ballots =
        remapBallots(options, &droppedBallots, &droppedChoices);

    if (m_editing && (droppedBallots > 0 || droppedChoices > 0)) {
        const QString detail =
            QStringLiteral("修改选项或规则会使 %1 张选票失效、%2 个选择被丢弃。")
                .arg(droppedBallots)
                .arg(droppedChoices);
        const auto answer = QMessageBox::question(
            this, QStringLiteral("选项结构已改变"),
            detail + QStringLiteral("\n\n是否继续保存？"));
        if (answer != QMessageBox::Yes)
            return;
    }

    VotePoll poll;
    if (m_editing) {
        poll = m_source;
    } else {
        poll.id = QString();
        poll.createdAt = QDateTime::currentDateTime();
        poll.closed = false;
    }

    poll.title = title;
    poll.description = m_descEdit->toPlainText().trimmed();
    poll.options = options;
    poll.multi = multi;
    poll.maxChoices = multi ? maxChoices : 0;
    poll.anonymous = m_anonymousBox->isChecked();
    poll.allowChange = poll.anonymous ? false : m_changeBox->isChecked();
    poll.liveResults = m_liveBox->isChecked();
    poll.deadline = m_deadlineBox->isChecked() ? m_deadlineEdit->dateTime()
                                               : QDateTime();
    poll.ballots = ballots;

    m_result = poll;
    QDialog::accept();
}
