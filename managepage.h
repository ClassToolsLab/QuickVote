/**
 * @file managepage.h
 * @brief 投票管理页：新建、编辑、复制、删除、开关、重置与导入导出。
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
#ifndef MANAGEPAGE_H
#define MANAGEPAGE_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;
class QSpacerItem;
class QTableWidget;
class VoteStore;

class ManagePage : public QWidget {
    Q_OBJECT
public:
    explicit ManagePage(VoteStore *store, QWidget *parent = nullptr);

    void refresh();

signals:
    /// 请求切换到投票页。
    void voteRequested();

private:
    QString selectedPollId() const;
    void selectPoll(const QString &id);
    void updateButtons();
    void applyFilter();
    void showMessage(const QString &text, bool error = false);

    void createPoll();
    void editPoll();
    void duplicatePoll();
    void deletePoll();
    void toggleOpen();
    void resetBallots();
    void importPoll();
    void exportPoll();
    void onSelectionChanged();

    VoteStore *m_store = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_emptyHint = nullptr;
    QSpacerItem *m_emptyTopSpacer = nullptr;
    QSpacerItem *m_emptyBottomSpacer = nullptr;
    QLabel *m_message = nullptr;
    QLineEdit *m_search = nullptr;
    QPushButton *m_addButton = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_duplicateButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QPushButton *m_toggleButton = nullptr;
    QPushButton *m_resetButton = nullptr;
    QPushButton *m_importButton = nullptr;
    QPushButton *m_exportButton = nullptr;
    QPushButton *m_voteButton = nullptr;
};

#endif // MANAGEPAGE_H
