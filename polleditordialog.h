/**
 * @file polleditordialog.h
 * @brief 新建 / 编辑投票的对话框。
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
#ifndef POLLEDITORDIALOG_H
#define POLLEDITORDIALOG_H

#include <QDialog>

#include "votestore.h"

class QCheckBox;
class QDateTimeEdit;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QSpinBox;

class PollEditorDialog : public QDialog {
    Q_OBJECT
public:
    /**
     * @param store    读取新建投票的默认值。
     * @param existing 编辑的投票；为 nullptr 时新建。
     */
    explicit PollEditorDialog(VoteStore *store, const VotePoll *existing,
                              QWidget *parent = nullptr);

    /// 编辑后的结果，仅在 accept() 之后有效。
    VotePoll poll() const { return m_result; }

protected:
    void accept() override;

private:
    void addOptionFromInput();
    void removeSelectedOption();
    void moveSelectedOption(int offset);
    QStringList collectOptions() const;
    QList<VoteBallot> remapBallots(const QStringList &newOptions,
                                   int *droppedBallots, int *droppedChoices) const;

    VoteStore *m_store = nullptr;
    bool m_editing = false;
    VotePoll m_source;
    VotePoll m_result;

    QLineEdit *m_titleEdit = nullptr;
    QPlainTextEdit *m_descEdit = nullptr;
    QListWidget *m_optionsList = nullptr;
    QLineEdit *m_optionInput = nullptr;
    QCheckBox *m_multiBox = nullptr;
    QSpinBox *m_maxChoicesSpin = nullptr;
    QCheckBox *m_anonymousBox = nullptr;
    QCheckBox *m_changeBox = nullptr;
    QCheckBox *m_liveBox = nullptr;
    QCheckBox *m_deadlineBox = nullptr;
    QDateTimeEdit *m_deadlineEdit = nullptr;
};

#endif // POLLEDITORDIALOG_H
