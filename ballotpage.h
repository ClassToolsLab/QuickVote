/**
 * @file ballotpage.h
 * @brief 投票页：选择投票、勾选选项、填写选民、提交选票。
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
#ifndef BALLOTPAGE_H
#define BALLOTPAGE_H

#include <QWidget>

#include "RosterCore/RosterDomain.h"

#include "votestore.h"

class QButtonGroup;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QTimer;
class FlowLayout;

class BallotPage : public QWidget {
    Q_OBJECT
public:
    explicit BallotPage(VoteStore *store, QWidget *parent = nullptr);

    /// 重新读取投票列表与当前投票内容。
    void refresh();

signals:
    void resultsRequested();
    void manageRequested();

private:
    void refreshCombo();
    void refreshRosterChoices();
    void rebuildMemberCombo(const QString &rosterId);
    void rebuildPoll();
    void clearOptions();
    void updateDeadlineText();
    void updateStatusBadge();
    void submitVote();
    void retractVote();
    void onTick();

    const VotePoll *currentPoll() const;
    int checkedCount() const;

    VoteStore *m_store = nullptr;
    QComboBox *m_pollCombo = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_desc = nullptr;
    QLabel *m_deadline = nullptr;
    QLabel *m_message = nullptr;
    QWidget *m_currentBox = nullptr;
    QWidget *m_optionsBox = nullptr;
    QScrollArea *m_optionsScroll = nullptr;
    QWidget *m_optionsHost = nullptr;
    FlowLayout *m_optionsLayout = nullptr;
    QButtonGroup *m_singleGroup = nullptr;
    QWidget *m_voterRow = nullptr;
    QLabel *m_rosterLabel = nullptr;
    QComboBox *m_rosterCombo = nullptr;
    QComboBox *m_memberCombo = nullptr;
    QLineEdit *m_voterEdit = nullptr;
    QList<rt::Roster> m_rosters;
    QPushButton *m_resultsButton = nullptr;
    QPushButton *m_undoButton = nullptr;
    QPushButton *m_submitButton = nullptr;
    QPushButton *m_manageButton = nullptr;
    QTimer *m_tick = nullptr;
    bool m_lastOpen = false;
};

#endif // BALLOTPAGE_H
