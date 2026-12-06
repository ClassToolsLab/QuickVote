/**
 * @file resultpage.h
 * @brief 结果页：按选项展示票数、占比条形图并导出 CSV。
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
#ifndef RESULTPAGE_H
#define RESULTPAGE_H

#include <QWidget>

#include "votestore.h"

class QComboBox;
class QLabel;
class QPushButton;
class QVBoxLayout;

class ResultPage : public QWidget {
    Q_OBJECT
public:
    explicit ResultPage(VoteStore *store, QWidget *parent = nullptr);

    void refresh();

private:
    void refreshCombo();
    void rebuildResults();
    void clearBars();
    void exportCsv();

    VoteStore *m_store = nullptr;
    QComboBox *m_pollCombo = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_summary = nullptr;
    QLabel *m_lead = nullptr;
    QLabel *m_hint = nullptr;
    QWidget *m_detailBox = nullptr;
    QWidget *m_barsHost = nullptr;
    QVBoxLayout *m_barsLayout = nullptr;
    QPushButton *m_exportButton = nullptr;
};

#endif // RESULTPAGE_H
