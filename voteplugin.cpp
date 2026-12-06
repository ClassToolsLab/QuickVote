/**
 * @file voteplugin.cpp
 * @brief Vote 插件入口：解析数据目录并向 Suite 外壳注册「投票器」页面。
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
#include "voteplugin.h"

#include "votepage.h"

#include "WECore/def/wedef.h"
#include "WECore/metadata/WEvent.h"
#include "WECore/plugin/wplugin.h"
#include "WECore/plugin/wplugindata.h"
#include "WECore/plugin/wpluginmessage.h"
#include "WECore/service/wserviceregistry.h"
#include "WECore/service/wuipageservice.h"
#include "WECore/utils/wpath.h"
#include "WECore/we/webase.h"
#include "WECore/we/weclass.h"
#include "WECore/widget/wwidgetmanager.h"

#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QMainWindow>
#include <QUuid>
#include <QVariantMap>

using namespace we;
using namespace we::Consts;

namespace {
// 无本地实例 UUID 时使用的页面服务标识（与插件 UUID 一致，全局唯一）。
constexpr auto kFallbackPageId = "9e2a6b41-7c53-4d18-8f6a-2b9d4e7c1a30";
} // namespace

VotePlugin::VotePlugin() = default;

VotePlugin::~VotePlugin() = default;

bool VotePlugin::init(WMessage &msg) {
    if (m_inited)
        return false;
    m_inited = true;

    // 统一上下文：后续界面代码依赖 PClass，必须最先设置。
    auto *weBase = qvariant_cast<WEBase *>(msg.map.value(Data::WEBase));
    auto *self = qvariant_cast<WPlugin *>(msg.map.value(Data::Plugin));
    PluginData::setData(weBase);
    PluginData::setPlugin(self);
    PluginData::setWidget(msg.object);

    // 本插件数据目录：WECore 统一存储根 data/<local-uuid>/ 下的 data 子目录。
    if (self)
        m_dataDir = self->dataDir().absolutePath();
    if (m_dataDir.isEmpty()) {
        const QString root = we::WPath(weBase).ensureDataFolder(
            self ? self->localUuid() : QUuid());
        if (!root.isEmpty())
            m_dataDir = QDir(root).filePath(we::Consts::Package::DirData);
    }
    QDir().mkpath(m_dataDir);

    // Standalone mode: the leaf config sets "Init": "start", so the plugin owns
    // the application window instead of waiting for a host page collection.
    if (self && self->initArg() == QStringLiteral("start"))
        showStandaloneWindow();

    WWidgetManager *widgetManager =
        weBase ? weBase->getWEClass()->widgetManager() : nullptr;
    WServiceRegistry *serviceRegistry =
        weBase ? weBase->getWEClass()->serviceRegistry() : nullptr;
    if (widgetManager && serviceRegistry) {
        const QString serviceName =
            QString::fromLatin1(uipages::kServiceNamePrefix) +
            (self ? self->localUuid().toString()
                  : QString::fromLatin1(kFallbackPageId));
        const QString topic =
            QString::fromLatin1(uipages::kTopicPrefix) + serviceName;

        // 插件只负责提供 README.md 路径，介绍页由外壳渲染。
        const QString readmePath =
            self ? QFileInfo(self->path()).dir().filePath("README.md")
                 : QString();

        widgetManager->subscribe(
            QString::fromLatin1(uipages::kTopicCollect), this,
            SubscribeFunc([this, serviceRegistry, serviceName, topic,
                           readmePath](const WEvent &) {
                if (m_page)
                    return;
                // 设置保存在插件配置目录；未分配时退回数据目录。
                const QDir configDir = PPlugin ? PPlugin->configDir() : QDir();
                const QString configPath = configDir.path().isEmpty()
                                               ? m_dataDir
                                               : configDir.absolutePath();
                m_page = new VotePage(m_dataDir, configPath);
                QVariantMap metadata;
                metadata.insert(QString::fromLatin1(uipages::kMetaTitle),
                                QStringLiteral("投票器"));
                QIcon appIcon;
                appIcon.addFile(QStringLiteral(":/vote/icons/app_24.png"),
                                QSize(24, 24));
                appIcon.addFile(QStringLiteral(":/vote/icons/app_48.png"),
                                QSize(48, 48));
                appIcon.addFile(QStringLiteral(":/vote/icons/app_96.png"),
                                QSize(96, 96));
                appIcon.addFile(QStringLiteral(":/vote/icons/app_512.png"),
                                QSize(512, 512));
                appIcon.addFile(QStringLiteral(":/vote/icons/app.png"),
                                QSize(1024, 1024));
                metadata.insert(QString::fromLatin1(uipages::kMetaIcon), appIcon);
                metadata.insert(QString::fromLatin1(uipages::kMetaDesc),
                                QStringLiteral("创建投票、收集选票与统计结果"));
                metadata.insert(QString::fromLatin1(uipages::kMetaReadme),
                                readmePath);
                serviceRegistry->registerService(
                    serviceName, topic, m_page, QStringLiteral("1.0"),
                    QString::fromLatin1(uipages::kIfaceId), metadata);
            }));
    }

    return true;
}

void VotePlugin::showStandaloneWindow() {
    if (m_window)
        return;
    if (!m_page) {
        // 设置保存在插件配置目录；未分配时退回数据目录。
        const QDir configDir = PPlugin ? PPlugin->configDir() : QDir();
        const QString configPath =
            configDir.path().isEmpty() ? m_dataDir : configDir.absolutePath();
        m_page = new VotePage(m_dataDir, configPath);
    }

    m_window = new QMainWindow;
    m_window->setWindowTitle(QStringLiteral("QuickVote"));
    m_window->resize(1180, 760);
    m_window->setCentralWidget(m_page);
    m_window->show();
}

void VotePlugin::recMsg(WMessage &msg) { Q_UNUSED(msg); }

bool VotePlugin::deinit(WMessage &msg) {
    Q_UNUSED(msg);
    // 页面服务随 provider 销毁自动注销，无需再手动从注册表移除。
    if (m_window) {
        delete m_window;
        m_window = nullptr;
        m_page = nullptr;
    } else if (m_page) {
        delete m_page;
        m_page = nullptr;
    }
    return true;
}
