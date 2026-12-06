/**
 * @file voteplugin.h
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
#ifndef VOTEPLUGIN_H
#define VOTEPLUGIN_H

#include "WECore/plugin/wplugininterface.h"

#include <QObject>
#include <QString>
#include <QtPlugin>

class VotePage;
class QMainWindow;

// 「投票器」轻量插件。订阅框架的页面收集主题后，把 VotePage 注册为页面服务
// （uipages::kIfaceId），由外壳挂成一个工具磁贴/标签页（惰性创建）。
class VotePlugin : public QObject, public WPluginInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID WPluginInterface_iid FILE "metadata.json")
    Q_INTERFACES(WPluginInterface)

public:
    VotePlugin();
    ~VotePlugin() override;

    bool init(we::WMessage &msg) override;
    void recMsg(we::WMessage &msg) override;
    bool deinit(we::WMessage &msg) override;

private:
    /// Creates the page on demand and shows it inside a standalone window that
    /// also offers the shared WECore settings (used when "Init" is "start").
    void showStandaloneWindow();

    VotePage *m_page = nullptr;
    QMainWindow *m_window = nullptr;
    QString m_dataDir;
    bool m_inited = false;
};

#endif // VOTEPLUGIN_H
