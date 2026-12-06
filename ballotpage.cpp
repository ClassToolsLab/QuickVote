/**
 * @file ballotpage.cpp
 * @brief 投票页实现。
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
#include "ballotpage.h"

#include "RosterCore/RosterStore.h"

#include "WECore/utils/flowlayout.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFont>
#include <QFontDatabase>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTimer>
#include <QVBoxLayout>
#include <QtMath>

namespace {

QString deadlineText(const VotePoll &poll) {
    if (!poll.deadline.isValid())
        return QStringLiteral("无截止时间");
    QString text = QStringLiteral("截止时间：%1")
                       .arg(poll.deadline.toString(
                           QStringLiteral("yyyy-MM-dd HH:mm")));
    if (poll.isOpen()) {
        const qint64 seconds =
            QDateTime::currentDateTime().secsTo(poll.deadline);
        if (seconds > 0) {
            const qint64 days = seconds / 86400;
            const qint64 hours = (seconds % 86400) / 3600;
            const qint64 minutes = (seconds % 3600) / 60;
            QString remain;
            if (days > 0)
                remain = QStringLiteral("%1 天 %2 小时").arg(days).arg(hours);
            else if (hours > 0)
                remain = QStringLiteral("%1 小时 %2 分").arg(hours).arg(minutes);
            else
                remain = QStringLiteral("%1 分钟").arg(qMax<qint64>(1, minutes));
            text += QStringLiteral("（剩余 %1）").arg(remain);
        }
    }
    return text;
}

QString optionStyle() {
    return QStringLiteral(
        "QWidget#optionCard { background:palette(base); border:1px solid "
        "palette(mid); border-radius:8px; }"
        "QWidget#optionCard:hover { background:palette(alternate-base); }");
}

QString optionControlStyle() {
    return QStringLiteral(
        "QRadioButton, QCheckBox { background:transparent; border:none; "
        "padding:0; spacing:10px; }");
}

// 注册并返回「正记体」字体族名（仅含计数字符，约 2KB）。
QString tallyFontFamily() {
    static const QString family = []() {
        int id = QFontDatabase::addApplicationFont(
            QStringLiteral(":/fonts/JhengJiSong-Regular.otf"));
        if (id < 0) {
            id = QFontDatabase::addApplicationFont(
                QStringLiteral(":/fonts/fonts/JhengJiSong-Regular.otf"));
        }
        const QStringList families = QFontDatabase::applicationFontFamilies(id);
        return families.isEmpty() ? QString() : families.first();
    }();
    return family;
}

// 选项文字使用系统字体，票数标签单独使用正记体，避免中文字形被替换成方框。
// 整张卡片可点击：点击空白区域等同点击选项本身。
class OptionCard : public QWidget {
public:
    OptionCard(QAbstractButton *control, QWidget *parent)
        : QWidget(parent), m_control(control) {}

protected:
    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton && m_control)
            m_control->click();
        QWidget::mouseReleaseEvent(event);
    }

private:
    QAbstractButton *m_control = nullptr;
};

// tallyBelow：方形网格下把票数放到选项下方，横排时放在右侧。
QWidget *makeOptionCard(QAbstractButton *control, const QString &tally,
                        bool tallyBelow, QWidget *parent) {
    auto *card = new OptionCard(control, parent);
    card->setObjectName(QStringLiteral("optionCard"));
    card->setStyleSheet(optionStyle());
    card->setCursor(Qt::PointingHandCursor);

    control->setParent(card);
    control->setStyleSheet(optionControlStyle());

    QLabel *tallyLabel = nullptr;
    if (!tally.isEmpty()) {
        tallyLabel = new QLabel(tally, card);
        const QString family = tallyFontFamily();
        if (!family.isEmpty()) {
            QFont font = tallyLabel->font();
            font.setFamily(family);
            font.setPointSizeF(font.pointSizeF() + 1.5);
            tallyLabel->setFont(font);
        }
        tallyLabel->setStyleSheet(
            QStringLiteral("background:transparent;"));
        // 让点击穿透到卡片，避免点票数文字没有反应。
        tallyLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    }

    if (tallyBelow) {
        // 方形网格下卡片更大，票数放在选项下方。
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(16, 14, 16, 14);
        layout->setSpacing(8);
        card->setFixedWidth(220);
        QFont font = control->font();
        font.setPointSizeF(font.pointSizeF() + 1.0);
        control->setFont(font);
        layout->addWidget(control);
        if (tallyLabel)
            layout->addWidget(tallyLabel, 0, Qt::AlignRight);
    } else {
        auto *layout = new QHBoxLayout(card);
        layout->setContentsMargins(12, 10, 12, 10);
        layout->setSpacing(8);
        layout->addWidget(control, 1);
        if (tallyLabel)
            layout->addWidget(tallyLabel, 0, Qt::AlignVCenter);
    }
    return card;
}

// 正记体把数字 1–5 映射为正字笔画：5=完整正字，1–4=对应笔画数。
// 这样即使字体未加载也会退化为数字，不会出现方框。
QString tallyText(int count) {
    QString text = QStringLiteral("5").repeated(count / 5);
    const int rest = count % 5;
    if (rest > 0)
        text += QChar(QLatin1Char('0' + rest));
    return text;
}

QString optionLabel(const VotePoll *poll, int index,
                    const QList<int> &counts,
                    VoteSettings::CountDisplay display, bool showCount) {
    QString label = poll->options.at(index);
    if (!showCount)
        return label;
    const int count = counts.value(index);
    if (display == VoteSettings::CountNumber) {
        label += QStringLiteral("　（%1 票）").arg(count);
    }
    return label;
}

} // namespace

BallotPage::BallotPage(VoteStore *store, QWidget *parent)
    : QWidget(parent), m_store(store) {
    tallyFontFamily();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(12);

    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(8);
    auto *topLabel = new QLabel(QStringLiteral("投票"), this);
    topLabel->setStyleSheet(QStringLiteral("font-size:18px;font-weight:600;"));
    m_pollCombo = new QComboBox(this);
    m_manageButton = new QPushButton(QStringLiteral("管理投票"), this);
    topRow->addWidget(topLabel);
    topRow->addWidget(m_pollCombo, 1);
    topRow->addWidget(m_manageButton);
    root->addLayout(topRow);

    m_currentBox = new QGroupBox(QStringLiteral("当前投票"), this);
    auto *currentLayout = new QVBoxLayout(m_currentBox);
    currentLayout->setContentsMargins(16, 14, 16, 14);
    currentLayout->setSpacing(8);

    auto *titleRow = new QHBoxLayout;
    titleRow->setSpacing(10);
    m_title = new QLabel(m_currentBox);
    m_title->setStyleSheet(
        QStringLiteral("font-size:20px;font-weight:600;color:palette(text);"));
    m_title->setWordWrap(true);
    m_status = new QLabel(m_currentBox);
    titleRow->addWidget(m_title, 1);
    titleRow->addWidget(m_status, 0, Qt::AlignTop);
    currentLayout->addLayout(titleRow);

    m_desc = new QLabel(m_currentBox);
    m_desc->setWordWrap(true);
    m_desc->setStyleSheet(QStringLiteral("color:#5A6472;"));
    currentLayout->addWidget(m_desc);

    m_deadline = new QLabel(m_currentBox);
    m_deadline->setStyleSheet(QStringLiteral("color:#6A6A6A;"));
    currentLayout->addWidget(m_deadline);
    root->addWidget(m_currentBox);

    m_optionsBox = new QGroupBox(QStringLiteral("选项"), this);
    auto *optionsOuter = new QVBoxLayout(m_optionsBox);
    optionsOuter->setContentsMargins(14, 14, 14, 12);
    m_optionsScroll = new QScrollArea(m_optionsBox);
    m_optionsScroll->setWidgetResizable(true);
    m_optionsScroll->setFrameShape(QFrame::NoFrame);
    m_optionsHost = new QWidget(m_optionsScroll);
    m_optionsLayout = new FlowLayout(m_optionsHost, 0, 8, 8);
    QSizePolicy optionsPolicy = m_optionsHost->sizePolicy();
    optionsPolicy.setHeightForWidth(true);
    m_optionsHost->setSizePolicy(optionsPolicy);
    m_optionsScroll->setWidget(m_optionsHost);
    optionsOuter->addWidget(m_optionsScroll);
    root->addWidget(m_optionsBox, 1);

    m_voterRow = new QWidget(this);
    auto *voterLayout = new QHBoxLayout(m_voterRow);
    voterLayout->setContentsMargins(0, 0, 0, 0);
    voterLayout->setSpacing(8);
    m_rosterLabel = new QLabel(QStringLiteral("名单"), m_voterRow);
    m_rosterCombo = new QComboBox(m_voterRow);
    m_memberCombo = new QComboBox(m_voterRow);
    voterLayout->addWidget(m_rosterLabel);
    voterLayout->addWidget(m_rosterCombo);
    voterLayout->addWidget(new QLabel(QStringLiteral("投票人"), m_voterRow));
    voterLayout->addWidget(m_memberCombo);
    m_voterEdit = new QLineEdit(m_voterRow);
    m_voterEdit->setPlaceholderText(QStringLiteral("请输入你的姓名"));
    m_voterEdit->setMaximumWidth(260);
    voterLayout->addWidget(m_voterEdit);
    voterLayout->addStretch(1);
    root->addWidget(m_voterRow);

    connect(m_rosterCombo, &QComboBox::currentIndexChanged, this,
            [this](int index) {
                rebuildMemberCombo(index >= 0
                                       ? m_rosterCombo->itemData(index).toString()
                                       : QString());
            });
    connect(m_memberCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index <= 0)
            return;
        const QString name = m_memberCombo->itemData(index).toString();
        if (!name.isEmpty())
            m_voterEdit->setText(name);
    });

    auto *bottomRow = new QHBoxLayout;
    bottomRow->setSpacing(10);
    m_message = new QLabel(this);
    m_message->setWordWrap(true);
    m_message->setStyleSheet(QStringLiteral("color:#5A6472;"));
    m_resultsButton = new QPushButton(QStringLiteral("查看结果"), this);
    m_undoButton = new QPushButton(QStringLiteral("撤销投票"), this);
    m_undoButton->setToolTip(
        QStringLiteral("撤销本人在当前投票中的选票（匿名投票撤销最近一张）"));
    m_submitButton = new QPushButton(QStringLiteral("提交投票"), this);
    m_submitButton->setObjectName(QStringLiteral("primaryButton"));
    m_submitButton->setMinimumWidth(120);
    bottomRow->addWidget(m_message, 1);
    bottomRow->addWidget(m_undoButton);
    bottomRow->addWidget(m_resultsButton);
    bottomRow->addWidget(m_submitButton);
    root->addLayout(bottomRow);

    connect(m_submitButton, &QPushButton::clicked, this,
            &BallotPage::submitVote);

    m_tick = new QTimer(this);
    m_tick->setInterval(1000);
    connect(m_tick, &QTimer::timeout, this, &BallotPage::onTick);
    m_tick->start();

    connect(m_manageButton, &QPushButton::clicked, this,
            &BallotPage::manageRequested);
    connect(m_resultsButton, &QPushButton::clicked, this,
            &BallotPage::resultsRequested);
    connect(m_undoButton, &QPushButton::clicked, this,
            &BallotPage::retractVote);
    connect(m_pollCombo, &QComboBox::currentIndexChanged, this,
            [this](int index) {
                if (index < 0)
                    return;
                const QString id = m_pollCombo->itemData(index).toString();
                if (id.isEmpty())
                    return;
                m_store->setCurrentPollId(id);
                m_message->clear();
                refresh();
            });
    connect(m_store, &VoteStore::changed, this, &BallotPage::refresh);

    refreshRosterChoices();
    refresh();
}

void BallotPage::refresh() {
    refreshCombo();

    const VotePoll *poll = currentPoll();
    if (!poll) {
        m_title->setText(QStringLiteral("还没有投票"));
        m_desc->setText(
            QStringLiteral("点击右上角「管理投票」创建第一个投票。"));
        m_desc->show();
        m_deadline->hide();
        m_status->hide();
        m_currentBox->show();
        m_optionsBox->hide();
        m_voterRow->hide();
        m_undoButton->hide();
        m_resultsButton->hide();
        m_submitButton->hide();
        m_message->clear();
        m_lastOpen = false;
        return;
    }

    m_currentBox->show();
    m_optionsBox->show();
    m_status->show();
    m_deadline->show();
    m_title->setText(poll->title);
    m_desc->setText(poll->description);
    m_desc->setVisible(!poll->description.isEmpty());
    rebuildPoll();
}

void BallotPage::refreshCombo() {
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
    if (index >= 0) {
        const QString id = m_pollCombo->itemData(index).toString();
        if (id != wanted)
            m_store->setCurrentPollId(id);
    }
    m_pollCombo->setEnabled(m_pollCombo->count() > 1);
}

const VotePoll *BallotPage::currentPoll() const {
    return m_store->pollById(m_store->currentPollId());
}

void BallotPage::refreshRosterChoices() {
    const QString keepRoster = m_rosterCombo->currentData().toString();
    m_rosters.clear();
    rt::RosterStore::loadAll(m_rosters);

    {
        const QSignalBlocker blocker(m_rosterCombo);
        m_rosterCombo->clear();
        for (const rt::Roster &roster : m_rosters)
            m_rosterCombo->addItem(roster.name, roster.id);

        int index = m_rosterCombo->findData(keepRoster);
        if (index < 0 && m_rosterCombo->count() > 0)
            index = 0;
        m_rosterCombo->setCurrentIndex(index);
    }

    // 没有统一名单时退回纯手工输入，不显示名单相关控件。
    const bool hasRoster = m_rosterCombo->count() > 0;
    m_rosterLabel->setVisible(hasRoster);
    m_rosterCombo->setVisible(hasRoster);
    m_memberCombo->setVisible(hasRoster);

    rebuildMemberCombo(hasRoster ? m_rosterCombo->currentData().toString()
                                 : QString());
}

void BallotPage::rebuildMemberCombo(const QString &rosterId) {
    const QSignalBlocker blocker(m_memberCombo);
    m_memberCombo->clear();

    const rt::Roster *roster = rt::findRosterById(m_rosters, rosterId);
    if (!roster && !m_rosters.isEmpty())
        roster = &m_rosters.first();
    if (!roster)
        return;

    m_memberCombo->addItem(QStringLiteral("从名单选择…"), QString());
    for (const rt::RosterMember &member : roster->members) {
        const QString name = rt::memberDisplayName(member);
        if (!name.isEmpty())
            m_memberCombo->addItem(name, name);
    }
    m_memberCombo->setCurrentIndex(0);
}

void BallotPage::rebuildPoll() {
    const VotePoll *poll = currentPoll();
    if (!poll)
        return;

    clearOptions();

    m_lastOpen = poll->isOpen();
    updateStatusBadge();
    m_deadline->setText(deadlineText(*poll));

    const bool open = poll->isOpen();
    m_undoButton->show();
    m_undoButton->setEnabled(poll->ballotCount() > 0);
    m_resultsButton->show();
    // 单选点击选项即提交；多选需要勾选后点「提交投票」。
    m_submitButton->setVisible(open && poll->multi);

    const VoteSettings settings = m_store->settings();
    // 投票进行中且未开启实时公开时，题目与选项都不显示票数。
    const bool showCounts = poll->liveResults || !poll->isOpen();
    const QList<int> counts = showCounts ? poll->counts() : QList<int>();

    if (poll->multi) {
        for (int i = 0; i < poll->options.size(); ++i) {
            auto *box = new QCheckBox(
                optionLabel(poll, i, counts, settings.countDisplay, showCounts),
                m_optionsHost);
            const QString tally =
                showCounts && settings.countDisplay == VoteSettings::CountTally
                    ? tallyText(counts.value(i))
                    : QString();
            QWidget *card = makeOptionCard(
                box, tally, settings.optionLayout == VoteSettings::LayoutGrid,
                m_optionsHost);
            m_optionsLayout->addWidget(card);
            connect(box, &QCheckBox::toggled, this, [this, poll, box](
                                                          bool checked) {
                if (!checked)
                    return;
                const int limit = poll->maxChoices;
                if (limit <= 0 || checkedCount() <= limit)
                    return;
                QSignalBlocker blocker(box);
                box->setChecked(false);
                m_message->setStyleSheet(
                    QStringLiteral("color:#C42B1C;"));
                m_message->setText(
                    QStringLiteral("最多只能选择 %1 项。").arg(limit));
            });
            // 多选：勾选后由底部「提交投票」统一提交。
        }
    } else {
        m_singleGroup = new QButtonGroup(m_optionsHost);
        m_singleGroup->setExclusive(true);
        for (int i = 0; i < poll->options.size(); ++i) {
            auto *button = new QRadioButton(
                optionLabel(poll, i, counts, settings.countDisplay, showCounts),
                m_optionsHost);
            const QString tally =
                showCounts && settings.countDisplay == VoteSettings::CountTally
                    ? tallyText(counts.value(i))
                    : QString();
            QWidget *card = makeOptionCard(
                button, tally,
                settings.optionLayout == VoteSettings::LayoutGrid,
                m_optionsHost);
            m_singleGroup->addButton(button, i);
            m_optionsLayout->addWidget(card);
            // 点击选项即提交（仍弹确认框提醒）。
            connect(button, &QRadioButton::clicked, this,
                    &BallotPage::submitVote);
        }
    }
    const bool named = !poll->anonymous;
    m_voterRow->setVisible(named);
    if (named) {
        // 每次重建投票内容时重新读取统一名单，名单页的修改无需重启即可生效。
        refreshRosterChoices();
        const VoteSettings &settings = m_store->settings();
        if (settings.rememberVoter && !settings.lastVoter.isEmpty() &&
            m_voterEdit->text().isEmpty()) {
            m_voterEdit->setText(settings.lastVoter);
        }
        m_voterEdit->setEnabled(open);
    }

    if (!open) {
        m_message->setStyleSheet(QStringLiteral("color:#8A8A8A;"));
        m_message->setText(QStringLiteral("该投票已结束，仅可查看结果。"));
    }
}

void BallotPage::clearOptions() {
    if (m_singleGroup) {
        delete m_singleGroup;
        m_singleGroup = nullptr;
    }
    if (!m_optionsLayout)
        return;
    while (QLayoutItem *item = m_optionsLayout->takeAt(0)) {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }
}

int BallotPage::checkedCount() const {
    int count = 0;
    const auto boxes = m_optionsHost->findChildren<QCheckBox *>();
    for (QCheckBox *box : boxes) {
        if (box->isChecked())
            ++count;
    }
    return count;
}

void BallotPage::updateStatusBadge() {
    const VotePoll *poll = currentPoll();
    if (!poll)
        return;
    const QString status = poll->statusText();
    QString sheet;
    if (poll->isOpen())
        sheet = QStringLiteral(
            "background:#E7F5E9;color:#107C10;border-radius:9px;"
            "padding:2px 8px;font-weight:bold;");
    else
        sheet = QStringLiteral(
            "background:#F0F0F0;color:#8A8A8A;border-radius:9px;"
            "padding:2px 8px;font-weight:bold;");
    m_status->setStyleSheet(sheet);
    m_status->setText(status);
}

void BallotPage::updateDeadlineText() {
    const VotePoll *poll = currentPoll();
    if (!poll)
        return;
    m_deadline->setText(deadlineText(*poll));
}

void BallotPage::onTick() {
    const VotePoll *poll = currentPoll();
    if (!poll)
        return;
    updateDeadlineText();
    updateStatusBadge();
    if (m_lastOpen != poll->isOpen()) {
        m_lastOpen = poll->isOpen();
        const bool open = m_lastOpen;
        m_voterEdit->setEnabled(open);
        m_submitButton->setVisible(open && poll->multi);
        m_submitButton->setVisible(open && poll->multi);
        if (!open) {
            m_message->setStyleSheet(QStringLiteral("color:#8A8A8A;"));
            m_message->setText(QStringLiteral("该投票已结束，仅可查看结果。"));
        }
    }
}

void BallotPage::submitVote() {
    const VotePoll *poll = currentPoll();
    if (!poll)
        return;

    VoteBallot ballot;
    if (poll->multi) {
        const auto boxes = m_optionsHost->findChildren<QCheckBox *>();
        for (int i = 0; i < boxes.size(); ++i) {
            // 控件按创建顺序排列，与选项下标一一对应。
            if (boxes.at(i)->isChecked())
                ballot.choices.append(i);
        }
    } else if (m_singleGroup && m_singleGroup->checkedId() >= 0) {
        ballot.choices.append(m_singleGroup->checkedId());
    }
    if (!poll->anonymous)
        ballot.voter = m_voterEdit->text().trimmed();

    if (ballot.choices.isEmpty()) {
        m_message->setStyleSheet(QStringLiteral("color:#C42B1C;"));
        m_message->setText(QStringLiteral("请至少选择一项后再提交。"));
        return;
    }

    if (!m_store->settings().instantVote) {
        QString summary;
        if (poll->multi) {
            summary = QStringLiteral("已选择 %1 项").arg(ballot.choices.size());
        } else {
            summary = QStringLiteral("已选择「%1」")
                          .arg(poll->options.value(ballot.choices.first()));
        }
        const QString voterHint =
            poll->anonymous
                ? QStringLiteral("匿名投票")
                : QStringLiteral("投票人：%1").arg(ballot.voter);
        const auto answer = QMessageBox::question(
            this, QStringLiteral("确认提交"),
            QStringLiteral("向「%1」提交选票？\n%2\n%3")
                .arg(poll->title, summary, voterHint),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
        if (answer != QMessageBox::Yes)
            return;
    }

    QString error;
    if (!m_store->castBallot(poll->id, ballot, &error)) {
        m_message->setStyleSheet(QStringLiteral("color:#C42B1C;"));
        m_message->setText(error);
        return;
    }

    if (!poll->anonymous && m_store->settings().rememberVoter)
        m_store->rememberVoter(ballot.voter);

    m_message->setStyleSheet(
        QStringLiteral("color:#107C10;font-weight:bold;"));

    QStringList chosen;
    for (int index : ballot.choices) {
        if (index >= 0 && index < poll->options.size())
            chosen.append(poll->options.at(index));
    }
    const QString stamp =
        QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    m_message->setText(QStringLiteral("%1 已提交：%2")
                           .arg(stamp, chosen.join(QStringLiteral("、"))));
    m_undoButton->setEnabled(true);
}

void BallotPage::retractVote() {
    const VotePoll *poll = currentPoll();
    if (!poll)
        return;
    if (poll->ballots.isEmpty()) {
        m_message->setStyleSheet(QStringLiteral("color:#8A8A8A;"));
        m_message->setText(QStringLiteral("当前投票还没有可撤销的选票。"));
        return;
    }

    const QString voter =
        poll->anonymous ? QString() : m_voterEdit->text().trimmed();
    if (!poll->anonymous && voter.isEmpty()) {
        m_message->setStyleSheet(QStringLiteral("color:#C42B1C;"));
        m_message->setText(
            QStringLiteral("请先填写投票人姓名，再撤销选票。"));
        return;
    }

    // 找到将被撤销的选票，向用户展示其选项与提交时间。
    const VoteBallot *target = nullptr;
    if (poll->anonymous) {
        target = &poll->ballots.last();
    } else {
        for (int i = poll->ballots.size() - 1; i >= 0; --i) {
            if (poll->ballots.at(i).voter == voter) {
                target = &poll->ballots.at(i);
                break;
            }
        }
        if (!target) {
            m_message->setStyleSheet(QStringLiteral("color:#C42B1C;"));
            m_message->setText(
                QStringLiteral("没有找到「%1」的选票。").arg(voter));
            return;
        }
    }

    QStringList chosen;
    for (int index : target->choices) {
        if (index >= 0 && index < poll->options.size())
            chosen.append(poll->options.at(index));
    }
    const QString chosenText =
        chosen.isEmpty() ? QStringLiteral("（无）")
                         : chosen.join(QStringLiteral("、"));
    const QString stamp =
        target->at.isValid()
            ? target->at.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
            : QStringLiteral("未知时间");
    const QString title = poll->title;

    const auto answer = QMessageBox::question(
        this, QStringLiteral("撤销投票"),
        QStringLiteral("撤销「%1」的这次投票？\n提交时间：%2\n已选：%3")
            .arg(title, stamp, chosenText),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error;
    if (!m_store->retractBallot(poll->id, voter, &error)) {
        m_message->setStyleSheet(QStringLiteral("color:#C42B1C;"));
        m_message->setText(error);
        return;
    }

    m_message->setStyleSheet(
        QStringLiteral("color:#107C10;font-weight:bold;"));
    m_message->setText(QStringLiteral("已撤销：%1（提交于 %2）")
                           .arg(chosenText, stamp));
}
