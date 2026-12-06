/**
 * @file resultpage.cpp
 * @brief 结果页实现。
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
#include "resultpage.h"

#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QStringConverter>
#include <QTextStream>
#include <QVBoxLayout>

#include <algorithm>

namespace {

QString csvField(const QString &text) {
    QString escaped = text;
    escaped.replace(QStringLiteral("\""), QStringLiteral("\"\""));
    return QStringLiteral("\"%1\"").arg(escaped);
}

const char *const kBarStyle =
    "QProgressBar { background:#F3F3F3; border:1px solid #E1E1E1; "
    "border-radius:8px; height:16px; text-align:center; color:transparent; }"
    "QProgressBar::chunk { background:#9AA7B8; border-radius:8px; }";

const char *const kBarStyleWinner =
    "QProgressBar { background:#F3F3F3; border:1px solid #E1E1E1; "
    "border-radius:8px; height:16px; text-align:center; color:transparent; }"
    "QProgressBar::chunk { background:#0078D4; border-radius:8px; }";

QString percentText(int count, int total) {
    const double percent = total > 0 ? (100.0 * count / total) : 0.0;
    return QStringLiteral("%1%").arg(percent, 0, 'f', 1);
}

QString safeFileName(const QString &title) {
    QString name = title;
    for (const QChar &ch : QStringLiteral("\\/:*?\"<>|")) {
        name.replace(ch, QLatin1Char('_'));
    }
    name = name.trimmed();
    return name.isEmpty() ? QStringLiteral("投票结果") : name;
}

} // namespace

ResultPage::ResultPage(VoteStore *store, QWidget *parent)
    : QWidget(parent), m_store(store) {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(12);

    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(8);
    auto *topLabel = new QLabel(QStringLiteral("结果"), this);
    topLabel->setStyleSheet(QStringLiteral("font-size:18px;font-weight:600;"));
    m_pollCombo = new QComboBox(this);
    m_exportButton = new QPushButton(QStringLiteral("导出 CSV"), this);
    topRow->addWidget(topLabel);
    topRow->addWidget(m_pollCombo, 1);
    topRow->addWidget(m_exportButton);
    root->addLayout(topRow);

    auto *summaryBox = new QGroupBox(QStringLiteral("概览"), this);
    auto *summaryLayout = new QVBoxLayout(summaryBox);
    summaryLayout->setContentsMargins(16, 14, 16, 14);
    summaryLayout->setSpacing(6);

    auto *titleRow = new QHBoxLayout;
    titleRow->setSpacing(10);
    m_title = new QLabel(summaryBox);
    m_title->setWordWrap(true);
    m_title->setStyleSheet(
        QStringLiteral("font-size:20px;font-weight:600;color:palette(text);"));
    m_status = new QLabel(summaryBox);
    titleRow->addWidget(m_title, 1);
    titleRow->addWidget(m_status, 0, Qt::AlignTop);
    summaryLayout->addLayout(titleRow);

    m_summary = new QLabel(summaryBox);
    m_summary->setStyleSheet(QStringLiteral("color:#5A6472;"));
    m_summary->setWordWrap(true);
    summaryLayout->addWidget(m_summary);

    m_lead = new QLabel(summaryBox);
    m_lead->setWordWrap(true);
    m_lead->setStyleSheet(QStringLiteral("font-weight:bold;color:#0078D4;"));
    summaryLayout->addWidget(m_lead);
    root->addWidget(summaryBox);

    m_hint = new QLabel(this);
    m_hint->setWordWrap(true);
    m_hint->setStyleSheet(
        QStringLiteral("color:palette(dark);padding:12px;background:palette(base);"
                       "border:1px solid palette(mid);border-radius:8px;"));
    m_hint->hide();
    root->addWidget(m_hint);

    m_detailBox = new QGroupBox(QStringLiteral("明细"), this);
    auto *detailLayout = new QVBoxLayout(m_detailBox);
    detailLayout->setContentsMargins(16, 14, 16, 12);
    m_barsHost = new QWidget(m_detailBox);
    m_barsLayout = new QVBoxLayout(m_barsHost);
    m_barsLayout->setContentsMargins(0, 0, 0, 0);
    m_barsLayout->setSpacing(10);
    detailLayout->addWidget(m_barsHost);
    root->addWidget(m_detailBox, 1);

    connect(m_exportButton, &QPushButton::clicked, this, &ResultPage::exportCsv);
    connect(m_pollCombo, &QComboBox::currentIndexChanged, this,
            [this](int index) {
                if (index < 0)
                    return;
                const QString id = m_pollCombo->itemData(index).toString();
                if (id.isEmpty())
                    return;
                m_store->setCurrentPollId(id);
                refresh();
            });
    connect(m_store, &VoteStore::changed, this, &ResultPage::refresh);

    refresh();
}

void ResultPage::refresh() {
    refreshCombo();
    rebuildResults();
}

void ResultPage::refreshCombo() {
    const QString wanted = m_store->currentPollId();
    const QSignalBlocker blocker(m_pollCombo);
    m_pollCombo->clear();
    for (const VotePoll &poll : m_store->polls())
        m_pollCombo->addItem(poll.title, poll.id);

    int index = m_pollCombo->findData(wanted);
    if (index < 0 && m_pollCombo->count() > 0)
        index = 0;
    if (index >= 0)
        m_pollCombo->setCurrentIndex(index);
    m_pollCombo->setEnabled(m_pollCombo->count() > 1);
    if (index >= 0) {
        const QString id = m_pollCombo->itemData(index).toString();
        if (id != wanted)
            m_store->setCurrentPollId(id);
    }
}

void ResultPage::clearBars() {
    while (QLayoutItem *item = m_barsLayout->takeAt(0)) {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }
}

void ResultPage::rebuildResults() {
    clearBars();

    const VotePoll *poll = m_store->pollById(m_store->currentPollId());
    if (!poll) {
        m_title->setText(QStringLiteral("还没有投票"));
        m_status->hide();
        m_summary->setText(QStringLiteral("请先在「投票管理」中新建投票。"));
        m_lead->clear();
        m_lead->hide();
        m_hint->hide();
        m_detailBox->hide();
        m_exportButton->setEnabled(false);
        return;
    }

    m_title->setText(poll->title);
    m_status->show();
    m_status->setText(poll->statusText());
    m_status->setStyleSheet(
        poll->isOpen()
            ? QStringLiteral("background:#E7F5E9;color:#107C10;"
                             "border-radius:9px;padding:2px 8px;"
                             "font-weight:bold;")
            : QStringLiteral("background:#F0F0F0;color:#8A8A8A;"
                             "border-radius:9px;padding:2px 8px;"
                             "font-weight:bold;"));
    m_lead->show();
    m_exportButton->setEnabled(true);

    const bool hidden = !poll->liveResults && poll->isOpen();
    if (hidden) {
        m_summary->setText(QStringLiteral("投票进行中，结果暂不公开。"));
        m_lead->clear();
        m_lead->hide();
        m_detailBox->hide();
        m_hint->setText(
            QStringLiteral("该投票设置为「投票期间不公开结果」，"
                           "投票结束后即可查看完整结果。"));
        m_hint->show();
        return;
    }

    m_hint->hide();
    m_detailBox->show();

    const int ballots = poll->ballotCount();
    QString summary = QStringLiteral("共 %1 张选票").arg(ballots);
    if (!poll->anonymous)
        summary += QStringLiteral(" · %1 位选民").arg(poll->voterCount());
    else
        summary += QStringLiteral(" · 匿名投票");
    summary += QStringLiteral(" · %1 个选项").arg(poll->options.size());
    if (poll->multi && poll->maxChoices > 0)
        summary += QStringLiteral(" · 最多可选 %1 项").arg(poll->maxChoices);
    m_summary->setText(summary);

    const QList<int> counts = poll->counts();
    const int top =
        counts.isEmpty() ? 0 : *std::max_element(counts.cbegin(), counts.cend());
    QStringList leaders;
    if (top > 0) {
        for (int i = 0; i < counts.size(); ++i) {
            if (counts.at(i) == top)
                leaders.append(poll->options.at(i));
        }
        m_lead->setText(leaders.size() > 1
                            ? QStringLiteral("并列领先：%1")
                                  .arg(leaders.join(QStringLiteral("、")))
                            : QStringLiteral("当前领先：%1").arg(leaders.first()));
    } else {
        m_lead->setText(QStringLiteral("暂无选票"));
    }

    for (int i = 0; i < poll->options.size(); ++i) {
        const bool winner = top > 0 && counts.at(i) == top;
        auto *row = new QWidget(m_barsHost);
        auto *layout = new QVBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(4);

        auto *labelRow = new QHBoxLayout;
        labelRow->setSpacing(8);
        auto *nameLabel = new QLabel(poll->options.at(i), row);
        nameLabel->setStyleSheet(
            winner ? QStringLiteral("font-weight:bold;color:#0078D4;")
                   : QStringLiteral("color:#333333;"));
        auto *countLabel =
            new QLabel(QStringLiteral("%1 票 · %2")
                           .arg(counts.at(i))
                           .arg(percentText(counts.at(i), ballots)),
                       row);
        countLabel->setStyleSheet(QStringLiteral("color:#6A6A6A;"));
        countLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        labelRow->addWidget(nameLabel, 1);
        labelRow->addWidget(countLabel, 0, Qt::AlignRight);
        layout->addLayout(labelRow);

        auto *bar = new QProgressBar(row);
        bar->setRange(0, 100);
        bar->setValue(ballots > 0 ? (100 * counts.at(i) + ballots / 2) / ballots
                                  : 0);
        bar->setTextVisible(false);
        bar->setFixedHeight(16);
        bar->setStyleSheet(QString::fromLatin1(winner ? kBarStyleWinner
                                                      : kBarStyle));
        layout->addWidget(bar);

        m_barsLayout->addWidget(row);
    }
    m_barsLayout->addStretch(1);
}

void ResultPage::exportCsv() {
    const VotePoll *poll = m_store->pollById(m_store->currentPollId());
    if (!poll)
        return;

    const QString suggested =
        QDir(m_store->dataDir())
            .filePath(safeFileName(poll->title) + QStringLiteral(".csv"));
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("导出投票结果"), suggested,
        QStringLiteral("CSV 文件 (*.csv)"));
    if (path.isEmpty())
        return;

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, QStringLiteral("导出失败"),
                             QStringLiteral("无法写入文件：%1").arg(path));
        return;
    }
    file.write("\xEF\xBB\xBF");

    const QList<int> counts = poll->counts();
    const int ballots = poll->ballotCount();
    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream << csvField(QStringLiteral("投票")) << ','
           << csvField(QStringLiteral("选项")) << ','
           << csvField(QStringLiteral("票数")) << ','
           << csvField(QStringLiteral("占比")) << '\n';
    for (int i = 0; i < poll->options.size(); ++i) {
        stream << csvField(poll->title) << ','
               << csvField(poll->options.at(i)) << ','
               << counts.at(i) << ','
               << csvField(percentText(counts.at(i), ballots)) << '\n';
    }
    stream << csvField(QStringLiteral("合计")) << ",\"\","
           << ballots << ",\"\"\n";
    stream.flush();

    if (!file.commit()) {
        QMessageBox::warning(this, QStringLiteral("导出失败"),
                             QStringLiteral("保存文件失败：%1").arg(path));
        return;
    }
    QMessageBox::information(this, QStringLiteral("导出完成"),
                             QStringLiteral("投票结果已导出到：\n%1").arg(path));
}
