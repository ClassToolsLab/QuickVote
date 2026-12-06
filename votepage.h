/**
 * @file votepage.h
 * @brief 投票器页面宿主：左侧边栏 + 投票/管理/结果/设置页堆栈。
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
#ifndef VOTEPAGE_H
#define VOTEPAGE_H

#include <QWidget>

class BallotPage;
class ManagePage;
class NavSideBar;
class QStackedWidget;
class ResultPage;
class VoteStore;

class VotePage : public QWidget {
    Q_OBJECT
public:
    VotePage(const QString &dataDir, const QString &configDir,
             QWidget *parent = nullptr);

private:
    QWidget *buildSettingsPage();

    VoteStore *m_store = nullptr;
    NavSideBar *m_sidebar = nullptr;
    QStackedWidget *m_stack = nullptr;
    BallotPage *m_ballotPage = nullptr;
    ManagePage *m_managePage = nullptr;
    ResultPage *m_resultPage = nullptr;
};

#endif // VOTEPAGE_H
