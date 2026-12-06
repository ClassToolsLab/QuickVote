/**
 * @file votestore.h
 * @brief 投票数据层：投票、选项、选票与设置的 JSON 持久化。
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
#ifndef VOTESTORE_H
#define VOTESTORE_H

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

class QJsonObject;

namespace we::config {
class WConfig;
class WConfigTemplate;
} // namespace we::config

/// 一张选票。匿名投票时 voter 为空。
struct VoteBallot {
    QString voter;
    QList<int> choices;
    QDateTime at;
};

/// 一个投票。选项以文本为准，选票只保存选项下标。
struct VotePoll {
    QString id;
    QString title;
    QString description;
    QStringList options;
    bool multi = false;
    /// 多选时的最多可选数；0 表示不限。
    int maxChoices = 0;
    bool anonymous = true;
    bool allowChange = true;
    bool liveResults = true;
    bool closed = false;
    QDateTime createdAt;
    QDateTime deadline;
    QList<VoteBallot> ballots;

    /// 是否仍在接受投票（未手动结束且未超过截止时间）。
    bool isOpen() const;
    /// 进行中 / 已截止 / 已结束。
    QString statusText() const;
    /// 每个选项获得的票数。
    QList<int> counts() const;
    int ballotCount() const { return static_cast<int>(ballots.size()); }
    /// 实名的不同选民数；匿名投票返回 0。
    int voterCount() const;
};

/// 新建投票时使用的默认值。
struct VoteSettings {
    /// 选项票数显示方式。
    enum CountDisplay { CountHidden = 0, CountNumber = 1, CountTally = 2 };
    /// 选项排列方式。
    enum OptionLayout { LayoutRows = 0, LayoutGrid = 1 };

    bool defaultAnonymous = true;
    bool defaultMulti = false;
    bool defaultLiveResults = true;
    bool rememberVoter = true;
    /// 点击选项后直接提交，不弹确认框。
    bool instantVote = false;
    CountDisplay countDisplay = CountHidden;
    OptionLayout optionLayout = LayoutRows;
    QString lastVoter;
};

class VoteStore : public QObject {
    Q_OBJECT
public:
    VoteStore(const QString &dataDir, const QString &configDir,
              QObject *parent = nullptr);
    ~VoteStore() override;

    /// 用户设置由 WECore 的 WConfig 管理，保存在插件配置目录的 settings.json。
    we::config::WConfig *settingsConfig() const { return m_settingsConfig; }

    QString dataDir() const { return m_dataDir; }
    QString filePath() const;

    const QList<VotePoll> &polls() const { return m_polls; }
    const VotePoll *pollById(const QString &id) const;
    VotePoll *pollById(const QString &id);

    QString currentPollId() const { return m_currentPollId; }
    void setCurrentPollId(const QString &id);

    /// 新建投票；返回新投票 id，标题为空时返回空串。
    QString addPoll(const VotePoll &poll);
    bool updatePoll(const VotePoll &poll);
    bool removePoll(const QString &id);
    /// 复制投票（清空选票）；返回新投票 id。
    QString duplicatePoll(const QString &id);
    bool setClosed(const QString &id, bool closed);
    bool resetBallots(const QString &id);

    /// 提交一张选票；失败时通过 error 返回原因。
    bool castBallot(const QString &pollId, const VoteBallot &ballot,
                    QString *error = nullptr);
    /// 撤销一张选票：实名投票按投票人撤销其选票，匿名投票撤销最近一张。
    bool retractBallot(const QString &pollId, const QString &voter,
                       QString *error = nullptr);

    const VoteSettings &settings() const { return m_settings; }
    void setSettings(const VoteSettings &settings);
    void rememberVoter(const QString &name);

    /// 清空所有投票与设置，回到初始状态。
    void clearAll();

    /// 读取 / 写入单个投票定义（含选票）的 JSON 文件。
    static bool readPollFile(const QString &filePath, VotePoll *poll,
                             QString *error = nullptr);
    static bool writePollFile(const QString &filePath, const VotePoll &poll,
                              QString *error = nullptr);

signals:
    /// 投票集合或选票发生变化。
    void changed();

private:
    /// 构建设置模板并初始化 WConfig。
    void buildSettings();
    /// 从 WConfig 读取设置填充 m_settings。
    void applySettingsFromConfig();
    /// 把 m_settings 的字段写回 WConfig（不负责 save）。
    void writeSettingsToConfig();
    /// 旧版 votes.json 的 Settings 一次性迁移到 WConfig。
    void migrateLegacySettings(const QJsonObject &legacy);
    QString settingsFilePath() const;
    bool load();
    bool save();

    QString m_dataDir;
    QString m_configDir;
    we::config::WConfigTemplate *m_settingsTemplate = nullptr;
    we::config::WConfig *m_settingsConfig = nullptr;
    /// 写回设置期间忽略 configChanged，避免中途覆盖 m_settings。
    bool m_writingSettings = false;
    QList<VotePoll> m_polls;
    VoteSettings m_settings;
    QString m_currentPollId;
};

#endif // VOTESTORE_H
