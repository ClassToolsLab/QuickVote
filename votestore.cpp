/**
 * @file votestore.cpp
 * @brief 投票数据层实现。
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
#include "votestore.h"

#include "WECore/config/WConfig.h"
#include "WECore/config/WConfigItemInfo.h"
#include "WECore/config/WConfigTemplate.h"
#include "WECore/config/WCoreSettings.h"
#include "WECore/def/wedef.h"
#include "WECore/plugin/wplugin.h"
#include "WECore/plugin/wplugindata.h"
#include "WECore/style/wstyle.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <QUuid>

namespace {

constexpr auto kFileName = "votes.json";
constexpr auto kSettingsFileName = "settings.json";
constexpr auto kCurrentPollId = "CurrentPollId";
constexpr auto kSettings = "Settings";
constexpr auto kPolls = "Polls";

constexpr auto kId = "Id";
constexpr auto kTitle = "Title";
constexpr auto kDesc = "Desc";
constexpr auto kOptions = "Options";
constexpr auto kMulti = "Multi";
constexpr auto kMaxChoices = "MaxChoices";
constexpr auto kAnonymous = "Anonymous";
constexpr auto kAllowChange = "AllowChange";
constexpr auto kLiveResults = "LiveResults";
constexpr auto kClosed = "Closed";
constexpr auto kCreatedAt = "CreatedAt";
constexpr auto kDeadline = "Deadline";
constexpr auto kBallots = "Ballots";

constexpr auto kBallotVoter = "Voter";
constexpr auto kBallotChoices = "Choices";
constexpr auto kBallotAt = "At";

constexpr auto kLastVoter = "LastVoter";

// 旧版 votes.json 中的设置字段，仅用于迁移到 WConfig。
namespace legacy {
constexpr auto kDefaultAnonymous = "DefaultAnonymous";
constexpr auto kDefaultMulti = "DefaultMulti";
constexpr auto kDefaultLiveResults = "DefaultLiveResults";
constexpr auto kRememberVoter = "RememberVoter";
constexpr auto kInstantVote = "InstantVote";
constexpr auto kCountDisplay = "CountDisplay";
constexpr auto kOptionLayout = "OptionLayout";
} // namespace legacy

// WConfig 模板的键与选项文本。
constexpr auto kKeyDefaultAnonymous = "defaultAnonymous";
constexpr auto kKeyDefaultMulti = "defaultMulti";
constexpr auto kKeyDefaultLiveResults = "defaultLiveResults";
constexpr auto kKeyRememberVoter = "rememberVoter";
constexpr auto kKeyInstantVote = "instantVote";
constexpr auto kKeyCountDisplay = "countDisplay";
constexpr auto kKeyOptionLayout = "optionLayout";

const QString kCountHiddenText = QStringLiteral("不显示票数");
const QString kCountNumberText = QStringLiteral("数字票数");
const QString kCountTallyText = QStringLiteral("正字计票");
const QString kLayoutRowsText = QStringLiteral("横排");
const QString kLayoutGridText = QStringLiteral("方形网格");

QString countDisplayText(VoteSettings::CountDisplay value) {
    switch (value) {
    case VoteSettings::CountNumber:
        return kCountNumberText;
    case VoteSettings::CountTally:
        return kCountTallyText;
    case VoteSettings::CountHidden:
    default:
        return kCountHiddenText;
    }
}

VoteSettings::CountDisplay countDisplayFromText(const QString &text) {
    if (text == kCountNumberText)
        return VoteSettings::CountNumber;
    if (text == kCountTallyText)
        return VoteSettings::CountTally;
    return VoteSettings::CountHidden;
}

QString optionLayoutText(VoteSettings::OptionLayout value) {
    return value == VoteSettings::LayoutGrid ? kLayoutGridText : kLayoutRowsText;
}

VoteSettings::OptionLayout optionLayoutFromText(const QString &text) {
    return text == kLayoutGridText ? VoteSettings::LayoutGrid
                                   : VoteSettings::LayoutRows;
}

QString newId() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString isoTime(const QDateTime &time) {
    return time.isValid() ? time.toString(Qt::ISODate) : QString();
}

QDateTime parseTime(const QJsonValue &value) {
    const QString text = value.toString();
    if (text.isEmpty())
        return QDateTime();
    const QDateTime time = QDateTime::fromString(text, Qt::ISODate);
    return time.isValid() ? time : QDateTime();
}

QJsonObject ballotToJson(const VoteBallot &ballot) {
    QJsonArray choices;
    for (int index : ballot.choices)
        choices.append(index);

    QJsonObject object;
    object.insert(QString::fromLatin1(kBallotVoter), ballot.voter);
    object.insert(QString::fromLatin1(kBallotChoices), choices);
    object.insert(QString::fromLatin1(kBallotAt), isoTime(ballot.at));
    return object;
}

VoteBallot ballotFromJson(const QJsonObject &object) {
    VoteBallot ballot;
    ballot.voter = object.value(QString::fromLatin1(kBallotVoter)).toString();
    const QJsonArray choices =
        object.value(QString::fromLatin1(kBallotChoices)).toArray();
    for (const QJsonValue &value : choices)
        ballot.choices.append(value.toInt());
    ballot.at = parseTime(object.value(QString::fromLatin1(kBallotAt)));
    return ballot;
}

QJsonObject pollToJson(const VotePoll &poll) {
    QJsonArray options;
    for (const QString &option : poll.options)
        options.append(option);

    QJsonArray ballots;
    for (const VoteBallot &ballot : poll.ballots)
        ballots.append(ballotToJson(ballot));

    QJsonObject object;
    object.insert(QString::fromLatin1(kId), poll.id);
    object.insert(QString::fromLatin1(kTitle), poll.title);
    object.insert(QString::fromLatin1(kDesc), poll.description);
    object.insert(QString::fromLatin1(kOptions), options);
    object.insert(QString::fromLatin1(kMulti), poll.multi);
    object.insert(QString::fromLatin1(kMaxChoices), poll.maxChoices);
    object.insert(QString::fromLatin1(kAnonymous), poll.anonymous);
    object.insert(QString::fromLatin1(kAllowChange), poll.allowChange);
    object.insert(QString::fromLatin1(kLiveResults), poll.liveResults);
    object.insert(QString::fromLatin1(kClosed), poll.closed);
    object.insert(QString::fromLatin1(kCreatedAt), isoTime(poll.createdAt));
    object.insert(QString::fromLatin1(kDeadline), isoTime(poll.deadline));
    object.insert(QString::fromLatin1(kBallots), ballots);
    return object;
}

VotePoll pollFromJson(const QJsonObject &object) {
    VotePoll poll;
    poll.id = object.value(QString::fromLatin1(kId)).toString();
    if (poll.id.isEmpty())
        poll.id = newId();
    poll.title = object.value(QString::fromLatin1(kTitle)).toString();
    poll.description = object.value(QString::fromLatin1(kDesc)).toString();
    const QJsonArray options =
        object.value(QString::fromLatin1(kOptions)).toArray();
    for (const QJsonValue &value : options) {
        const QString option = value.toString().trimmed();
        if (!option.isEmpty())
            poll.options.append(option);
    }
    poll.multi = object.value(QString::fromLatin1(kMulti)).toBool(false);
    poll.maxChoices =
        object.value(QString::fromLatin1(kMaxChoices)).toInt(0);
    poll.anonymous =
        object.value(QString::fromLatin1(kAnonymous)).toBool(true);
    poll.allowChange =
        object.value(QString::fromLatin1(kAllowChange)).toBool(true);
    poll.liveResults =
        object.value(QString::fromLatin1(kLiveResults)).toBool(true);
    poll.closed = object.value(QString::fromLatin1(kClosed)).toBool(false);
    poll.createdAt = parseTime(object.value(QString::fromLatin1(kCreatedAt)));
    if (!poll.createdAt.isValid())
        poll.createdAt = QDateTime::currentDateTime();
    poll.deadline = parseTime(object.value(QString::fromLatin1(kDeadline)));

    const QJsonArray ballots =
        object.value(QString::fromLatin1(kBallots)).toArray();
    for (const QJsonValue &value : ballots) {
        VoteBallot ballot = ballotFromJson(value.toObject());
        // 只保留仍然合法的选项下标，并去重。
        QList<int> valid;
        QSet<int> seen;
        for (int index : ballot.choices) {
            if (index < 0 || index >= poll.options.size() || seen.contains(index))
                continue;
            seen.insert(index);
            valid.append(index);
        }
        ballot.choices = valid;
        if (!ballot.choices.isEmpty())
            poll.ballots.append(ballot);
    }
    return poll;
}

} // namespace

bool VotePoll::isOpen() const {
    if (closed)
        return false;
    if (deadline.isValid() && QDateTime::currentDateTime() >= deadline)
        return false;
    return true;
}

QString VotePoll::statusText() const {
    if (closed)
        return QStringLiteral("已结束");
    if (deadline.isValid() && QDateTime::currentDateTime() >= deadline)
        return QStringLiteral("已截止");
    return QStringLiteral("进行中");
}

QList<int> VotePoll::counts() const {
    QList<int> result(options.size(), 0);
    for (const VoteBallot &ballot : ballots) {
        for (int index : ballot.choices) {
            if (index >= 0 && index < result.size())
                ++result[index];
        }
    }
    return result;
}

int VotePoll::voterCount() const {
    QSet<QString> voters;
    for (const VoteBallot &ballot : ballots) {
        const QString name = ballot.voter.trimmed();
        if (!name.isEmpty())
            voters.insert(name);
    }
    return voters.size();
}

VoteStore::VoteStore(const QString &dataDir, const QString &configDir,
                     QObject *parent)
    : QObject(parent), m_dataDir(dataDir), m_configDir(configDir) {
    // 配置目录为空时退回数据目录，保证独立运行时也能保存设置。
    if (m_configDir.isEmpty())
        m_configDir = m_dataDir;
    QDir().mkpath(m_dataDir);
    QDir().mkpath(m_configDir);
    buildSettings();
    load();
}

VoteStore::~VoteStore() {
    // 先销毁配置再删除模板（配置已把模板结构复制进文档树）。
    delete m_settingsConfig;
    m_settingsConfig = nullptr;
    delete m_settingsTemplate;
    m_settingsTemplate = nullptr;
}

QString VoteStore::filePath() const {
    return QDir(m_dataDir).filePath(QString::fromLatin1(kFileName));
}

QString VoteStore::settingsFilePath() const {
    return QDir(m_configDir).filePath(QString::fromLatin1(kSettingsFileName));
}

void VoteStore::buildSettings() {
    using namespace we::config;

    m_settingsTemplate = new WConfigTemplate;
    m_settingsTemplate->addBool(
        QString(), QString::fromLatin1(kKeyDefaultAnonymous),
        WConfigItemInfo().defaultValue(true).displayName(
            QStringLiteral("默认匿名投票")));
    m_settingsTemplate->addBool(
        QString(), QString::fromLatin1(kKeyDefaultMulti),
        WConfigItemInfo().defaultValue(false).displayName(
            QStringLiteral("默认允许多选")));
    m_settingsTemplate->addBool(
        QString(), QString::fromLatin1(kKeyDefaultLiveResults),
        WConfigItemInfo().defaultValue(true).displayName(
            QStringLiteral("默认在投票期间公开结果")));
    m_settingsTemplate->addBool(
        QString(), QString::fromLatin1(kKeyRememberVoter),
        WConfigItemInfo().defaultValue(true).displayName(
            QStringLiteral("记住上次填写的投票人姓名")));
    m_settingsTemplate->addBool(
        QString(), QString::fromLatin1(kKeyInstantVote),
        WConfigItemInfo()
            .defaultValue(false)
            .displayName(QStringLiteral("点击选项则直接提交（不弹确认框）"))
            .description(QStringLiteral("开启后点击选项立即计票，请谨慎使用")));
    m_settingsTemplate->addSelect(
        QString(), QString::fromLatin1(kKeyCountDisplay),
        WConfigItemInfo()
            .defaultValue(kCountHiddenText)
            .displayName(QStringLiteral("选项票数"))
            .options(QStringList() << kCountHiddenText << kCountNumberText
                                   << kCountTallyText));
    m_settingsTemplate->addSelect(
        QString(), QString::fromLatin1(kKeyOptionLayout),
        WConfigItemInfo()
            .defaultValue(kLayoutRowsText)
            .displayName(QStringLiteral("选项布局"))
            .options(QStringList() << kLayoutRowsText << kLayoutGridText));
    m_settingsTemplate->setViewerMeta(QString(), QStringLiteral("投票器"),
                                      QStringLiteral("投票器设置"));
    // 「关于」页：容器型 display 项，具体内容由设置控件填装。
    m_settingsTemplate->addCustom("About", "Content",
                                  QStringLiteral("display"));
    m_settingsTemplate->setViewerMeta("About", QStringLiteral("关于"),
                                      QStringLiteral("版本、作者与项目主页"));

    // 作为 Active main widget（独立应用）时，把 WECore 基础设置与样式模板一并
    // 构建进本插件模板，设置页因此同时显示三者；在 ClassSuite 中只显示本插件设置。
    if (PPlugin &&
        (PPlugin->isActiveMainWidget() ||
         PPlugin->initArg() == QStringLiteral("start"))) {
        WCoreSettings::buildTemplate(*m_settingsTemplate);
        we::style::WStyle::buildTemplate(
            *m_settingsTemplate,
            QString::fromLatin1(we::Consts::Config::Style));
    }

    m_settingsConfig = new WConfig(this);
    m_settingsConfig->initialize(settingsFilePath(), m_settingsTemplate);
    // 首次运行尚无 settings.json：按模板默认值落盘一次，避免每次启动都读失败。
    if (!QFileInfo::exists(settingsFilePath()))
        m_settingsConfig->save();
    connect(m_settingsConfig, &WConfig::configChanged, this,
            [this](WConfigDataBase *) { applySettingsFromConfig(); });
}

void VoteStore::applySettingsFromConfig() {
    if (!m_settingsConfig || m_writingSettings)
        return;
    m_settings.defaultAnonymous = m_settingsConfig->valueAs<bool>(
        QString::fromLatin1(kKeyDefaultAnonymous), true);
    m_settings.defaultMulti = m_settingsConfig->valueAs<bool>(
        QString::fromLatin1(kKeyDefaultMulti), false);
    m_settings.defaultLiveResults = m_settingsConfig->valueAs<bool>(
        QString::fromLatin1(kKeyDefaultLiveResults), true);
    m_settings.rememberVoter = m_settingsConfig->valueAs<bool>(
        QString::fromLatin1(kKeyRememberVoter), true);
    m_settings.instantVote = m_settingsConfig->valueAs<bool>(
        QString::fromLatin1(kKeyInstantVote), false);
    m_settings.countDisplay = countDisplayFromText(
        m_settingsConfig->value(QString::fromLatin1(kKeyCountDisplay))
            .toString());
    m_settings.optionLayout = optionLayoutFromText(
        m_settingsConfig->value(QString::fromLatin1(kKeyOptionLayout))
            .toString());
}

void VoteStore::writeSettingsToConfig() {
    if (!m_settingsConfig)
        return;
    const VoteSettings settings = m_settings;
    m_settingsConfig->setValue(QString::fromLatin1(kKeyDefaultAnonymous),
                               settings.defaultAnonymous);
    m_settingsConfig->setValue(QString::fromLatin1(kKeyDefaultMulti),
                               settings.defaultMulti);
    m_settingsConfig->setValue(QString::fromLatin1(kKeyDefaultLiveResults),
                               settings.defaultLiveResults);
    m_settingsConfig->setValue(QString::fromLatin1(kKeyRememberVoter),
                               settings.rememberVoter);
    m_settingsConfig->setValue(QString::fromLatin1(kKeyInstantVote),
                               settings.instantVote);
    m_settingsConfig->setValue(QString::fromLatin1(kKeyCountDisplay),
                               countDisplayText(settings.countDisplay));
    m_settingsConfig->setValue(QString::fromLatin1(kKeyOptionLayout),
                               optionLayoutText(settings.optionLayout));
}

void VoteStore::migrateLegacySettings(const QJsonObject &legacy) {
    if (!m_settingsConfig)
        return;
    m_settingsConfig->setValue(
        QString::fromLatin1(kKeyDefaultAnonymous),
        legacy.value(QString::fromLatin1(legacy::kDefaultAnonymous))
            .toBool(true));
    m_settingsConfig->setValue(
        QString::fromLatin1(kKeyDefaultMulti),
        legacy.value(QString::fromLatin1(legacy::kDefaultMulti))
            .toBool(false));
    m_settingsConfig->setValue(
        QString::fromLatin1(kKeyDefaultLiveResults),
        legacy.value(QString::fromLatin1(legacy::kDefaultLiveResults))
            .toBool(true));
    m_settingsConfig->setValue(
        QString::fromLatin1(kKeyRememberVoter),
        legacy.value(QString::fromLatin1(legacy::kRememberVoter))
            .toBool(true));
    m_settingsConfig->setValue(
        QString::fromLatin1(kKeyInstantVote),
        legacy.value(QString::fromLatin1(legacy::kInstantVote))
            .toBool(false));
    const int display =
        legacy.value(QString::fromLatin1(legacy::kCountDisplay)).toInt(0);
    m_settingsConfig->setValue(
        QString::fromLatin1(kKeyCountDisplay),
        countDisplayText(static_cast<VoteSettings::CountDisplay>(display)));
    const int layout =
        legacy.value(QString::fromLatin1(legacy::kOptionLayout)).toInt(0);
    m_settingsConfig->setValue(
        QString::fromLatin1(kKeyOptionLayout),
        optionLayoutText(static_cast<VoteSettings::OptionLayout>(layout)));
    m_settingsConfig->save();
}

const VotePoll *VoteStore::pollById(const QString &id) const {
    for (const VotePoll &poll : m_polls) {
        if (poll.id == id)
            return &poll;
    }
    return nullptr;
}

VotePoll *VoteStore::pollById(const QString &id) {
    for (VotePoll &poll : m_polls) {
        if (poll.id == id)
            return &poll;
    }
    return nullptr;
}

void VoteStore::setCurrentPollId(const QString &id) {
    if (m_currentPollId == id)
        return;
    m_currentPollId = id;
    save();
}

QString VoteStore::addPoll(const VotePoll &poll) {
    VotePoll stored = poll;
    if (stored.title.trimmed().isEmpty() || stored.options.size() < 2)
        return QString();
    if (stored.id.isEmpty())
        stored.id = newId();
    if (!stored.createdAt.isValid())
        stored.createdAt = QDateTime::currentDateTime();
    m_polls.append(stored);
    m_currentPollId = stored.id;
    save();
    emit changed();
    return stored.id;
}

bool VoteStore::updatePoll(const VotePoll &poll) {
    for (int i = 0; i < m_polls.size(); ++i) {
        if (m_polls[i].id != poll.id)
            continue;
        if (poll.title.trimmed().isEmpty() || poll.options.size() < 2)
            return false;
        m_polls[i] = poll;
        save();
        emit changed();
        return true;
    }
    return false;
}

bool VoteStore::removePoll(const QString &id) {
    for (int i = 0; i < m_polls.size(); ++i) {
        if (m_polls[i].id != id)
            continue;
        m_polls.removeAt(i);
        if (m_currentPollId == id)
            m_currentPollId = m_polls.isEmpty() ? QString() : m_polls.first().id;
        save();
        emit changed();
        return true;
    }
    return false;
}

QString VoteStore::duplicatePoll(const QString &id) {
    const VotePoll *source = pollById(id);
    if (!source)
        return QString();

    VotePoll copy = *source;
    copy.id = newId();
    copy.title = copy.title + QStringLiteral("（副本）");
    copy.createdAt = QDateTime::currentDateTime();
    copy.closed = false;
    copy.deadline = QDateTime();
    copy.ballots.clear();
    m_polls.append(copy);
    m_currentPollId = copy.id;
    save();
    emit changed();
    return copy.id;
}

bool VoteStore::setClosed(const QString &id, bool closed) {
    VotePoll *poll = pollById(id);
    if (!poll)
        return false;
    poll->closed = closed;
    save();
    emit changed();
    return true;
}

bool VoteStore::resetBallots(const QString &id) {
    VotePoll *poll = pollById(id);
    if (!poll)
        return false;
    poll->ballots.clear();
    save();
    emit changed();
    return true;
}

bool VoteStore::castBallot(const QString &pollId, const VoteBallot &ballot,
                           QString *error) {
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    VotePoll *poll = pollById(pollId);
    if (!poll)
        return fail(QStringLiteral("投票不存在。"));
    if (!poll->isOpen())
        return fail(QStringLiteral("该投票已经结束，无法继续投票。"));

    QList<int> choices;
    QSet<int> seen;
    for (int index : ballot.choices) {
        if (index < 0 || index >= poll->options.size()) {
            return fail(QStringLiteral("选项中包含无效的选项。"));
        }
        if (seen.contains(index))
            continue;
        seen.insert(index);
        choices.append(index);
    }

    if (choices.isEmpty())
        return fail(QStringLiteral("请至少选择一项。"));
    if (!poll->multi && choices.size() != 1)
        return fail(QStringLiteral("该投票为单选，只能选择一项。"));
    if (poll->multi && poll->maxChoices > 0 &&
        choices.size() > poll->maxChoices) {
        return fail(QStringLiteral("最多只能选择 %1 项。").arg(poll->maxChoices));
    }

    VoteBallot stored = ballot;
    stored.choices = choices;
    stored.at = QDateTime::currentDateTime();

    if (poll->anonymous) {
        stored.voter.clear();
        poll->ballots.append(stored);
    } else {
        stored.voter = ballot.voter.trimmed();
        if (stored.voter.isEmpty())
            return fail(QStringLiteral("请填写投票人姓名。"));
        int existing = -1;
        for (int i = 0; i < poll->ballots.size(); ++i) {
            if (poll->ballots[i].voter == stored.voter) {
                existing = i;
                break;
            }
        }
        if (existing >= 0) {
            if (!poll->allowChange)
                return fail(QStringLiteral("「%1」已经投过票了。")
                                .arg(stored.voter));
            poll->ballots[existing] = stored;
        } else {
            poll->ballots.append(stored);
        }
    }

    save();
    emit changed();
    return true;
}

bool VoteStore::retractBallot(const QString &pollId, const QString &voter,
                              QString *error) {
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    VotePoll *poll = pollById(pollId);
    if (!poll)
        return fail(QStringLiteral("投票不存在。"));
    if (poll->ballots.isEmpty())
        return fail(QStringLiteral("还没有可撤销的选票。"));

    int index = -1;
    if (!poll->anonymous) {
        const QString name = voter.trimmed();
        if (name.isEmpty())
            return fail(QStringLiteral("请先填写投票人姓名。"));
        for (int i = poll->ballots.size() - 1; i >= 0; --i) {
            if (poll->ballots.at(i).voter == name) {
                index = i;
                break;
            }
        }
        if (index < 0)
            return fail(QStringLiteral("没有找到「%1」的选票。").arg(name));
    } else {
        index = poll->ballots.size() - 1;
    }

    poll->ballots.removeAt(index);
    save();
    emit changed();
    return true;
}

void VoteStore::setSettings(const VoteSettings &settings) {
    m_settings = settings;
    m_writingSettings = true;
    writeSettingsToConfig();
    if (m_settingsConfig)
        m_settingsConfig->save();
    m_writingSettings = false;
    emit changed();
}

void VoteStore::rememberVoter(const QString &name) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || m_settings.lastVoter == trimmed)
        return;
    m_settings.lastVoter = trimmed;
    save();
}

void VoteStore::clearAll() {
    m_polls.clear();
    m_currentPollId.clear();
    m_settings = VoteSettings();
    m_writingSettings = true;
    writeSettingsToConfig();
    if (m_settingsConfig)
        m_settingsConfig->save();
    m_writingSettings = false;
    save();
    emit changed();
}

bool VoteStore::load() {
    m_polls.clear();
    m_currentPollId.clear();
    m_settings = VoteSettings();

    bool loaded = false;
    QJsonObject legacySettings;
    QFile file(filePath());
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if (doc.isObject()) {
            const QJsonObject root = doc.object();

            const QJsonArray polls =
                root.value(QString::fromLatin1(kPolls)).toArray();
            for (const QJsonValue &value : polls) {
                const QJsonObject object = value.toObject();
                if (!object.isEmpty())
                    m_polls.append(pollFromJson(object));
            }

            // votes.json 只保留上次填写的投票人姓名；其余设置交给 WConfig。
            const QJsonObject storedSettings =
                root.value(QString::fromLatin1(kSettings)).toObject();
            m_settings.lastVoter =
                storedSettings.value(QString::fromLatin1(kLastVoter)).toString();
            legacySettings = storedSettings;

            m_currentPollId =
                root.value(QString::fromLatin1(kCurrentPollId)).toString();
            loaded = true;
        }
    }

    // settings.json 尚未生成时，把旧版 Settings 中的设置一次性迁移过来。
    if (!QFileInfo::exists(settingsFilePath()) && !legacySettings.isEmpty())
        migrateLegacySettings(legacySettings);

    applySettingsFromConfig();

    if (!pollById(m_currentPollId))
        m_currentPollId = m_polls.isEmpty() ? QString() : m_polls.first().id;
    return loaded;
}

bool VoteStore::save() {
    QDir().mkpath(m_dataDir);

    QJsonArray polls;
    for (const VotePoll &poll : m_polls)
        polls.append(pollToJson(poll));

    QJsonObject settings;
    settings.insert(QString::fromLatin1(kLastVoter), m_settings.lastVoter);

    QJsonObject root;
    root.insert(QString::fromLatin1(kCurrentPollId), m_currentPollId);
    root.insert(QString::fromLatin1(kSettings), settings);
    root.insert(QString::fromLatin1(kPolls), polls);

    QSaveFile file(filePath());
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return file.commit();
}

bool VoteStore::readPollFile(const QString &filePath, VotePoll *poll,
                             QString *error) {
    if (!poll) {
        if (error)
            *error = QStringLiteral("无效的输出参数。");
        return false;
    }
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("无法打开文件：%1").arg(filePath);
        return false;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        if (error)
            *error = QStringLiteral("文件内容不是有效的投票 JSON。");
        return false;
    }
    *poll = pollFromJson(doc.object());
    if (poll->title.isEmpty() || poll->options.size() < 2) {
        if (error)
            *error = QStringLiteral("投票缺少标题或选项。");
        return false;
    }
    return true;
}

bool VoteStore::writePollFile(const QString &filePath, const VotePoll &poll,
                              QString *error) {
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = QStringLiteral("无法写入文件：%1").arg(filePath);
        return false;
    }
    file.write(QJsonDocument(pollToJson(poll)).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (error)
            *error = QStringLiteral("保存文件失败：%1").arg(filePath);
        return false;
    }
    return true;
}
