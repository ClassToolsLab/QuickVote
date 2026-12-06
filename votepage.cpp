/**
 * @file votepage.cpp
 * @brief 投票器页面宿主实现。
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
#include "votepage.h"

#include "ballotpage.h"
#include "managepage.h"
#include "resultpage.h"
#include "votestore.h"

#include "WECore/config/WConfig.h"
#include "WECore/config/WConfigWidget.h"
#include "WECore/config/WCoreSettings.h"
#include "WECore/def/wedef.h"
#include "WECore/plugin/wplugin.h"
#include "WECore/plugin/wplugindata.h"
#include "WECore/utils/navsidebar.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {

constexpr int kIndexBallot = 0;
constexpr int kIndexManage = 1;
constexpr int kIndexResult = 2;

// 「关于」页内容：由设置模板中的容器型 display 项承载。
QWidget *buildAboutPanel(QWidget *parent) {
    auto *panel = new QWidget(parent);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    QString name = QStringLiteral("投票器");
    QString desc = QStringLiteral("课堂投票工具");
    QString version;
    QString author;
    QString homepage;
    if (PPlugin) {
        if (!PPlugin->name().isEmpty())
            name = PPlugin->name();
        if (!PPlugin->desc().isEmpty())
            desc = PPlugin->desc();
        version = PPlugin->version();
        author = PPlugin->author();
        homepage = PPlugin->getMetaData(
                       QString::fromLatin1(we::Consts::Plugin::Homepage))
                       .toString();
    }

    auto *title = new QLabel(name, panel);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 4);
    titleFont.setBold(true);
    title->setFont(titleFont);

    auto *descLabel = new QLabel(desc, panel);
    descLabel->setWordWrap(true);
    descLabel->setVisible(!desc.isEmpty());

    QString meta = QStringLiteral("版本：%1")
                       .arg(version.isEmpty() ? QStringLiteral("-") : version);
    if (!author.isEmpty())
        meta += QStringLiteral("<br/>作者：%1").arg(author);
    if (!homepage.isEmpty())
        meta += QStringLiteral("<br/>主页：<a href=\"%1\">%1</a>").arg(homepage);
    auto *metaLabel = new QLabel(meta, panel);
    metaLabel->setWordWrap(true);
    metaLabel->setOpenExternalLinks(true);
    metaLabel->setTextInteractionFlags(Qt::TextBrowserInteraction);

    auto *license = new QLabel(
        QStringLiteral("本程序使用 GNU Lesser General Public License v3.0 发布。"),
        panel);
    license->setWordWrap(true);
    QFont licenseFont = license->font();
    licenseFont.setPointSize(licenseFont.pointSize() - 1);
    license->setFont(licenseFont);

    layout->addWidget(title);
    layout->addWidget(descLabel);
    layout->addWidget(metaLabel);
    layout->addWidget(license);
    layout->addStretch();
    return panel;
}

} // namespace

VotePage::VotePage(const QString &dataDir, const QString &configDir,
                   QWidget *parent)
    : QWidget(parent) {
    m_store = new VoteStore(dataDir, configDir, this);

    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_sidebar = new NavSideBar(this);
    m_sidebar->setExpandable(true);
    m_sidebar->setLogoText(QStringLiteral("投"));

    m_stack = new QStackedWidget(this);
    m_ballotPage = new BallotPage(m_store, m_stack);
    m_managePage = new ManagePage(m_store, m_stack);
    m_resultPage = new ResultPage(m_store, m_stack);
    m_stack->addWidget(m_ballotPage);
    m_stack->addWidget(m_managePage);
    m_stack->addWidget(m_resultPage);
    m_stack->addWidget(buildSettingsPage());

    m_sidebar->addNavItem(QStringLiteral(":/vote/icons/vote.svg"),
                          QStringLiteral("投票"));
    m_sidebar->addNavItem(QStringLiteral(":/vote/icons/manage.svg"),
                          QStringLiteral("管理"));
    m_sidebar->addNavItem(QStringLiteral(":/vote/icons/results.svg"),
                          QStringLiteral("结果"));
    m_sidebar->addFooterItem(QStringLiteral(":/vote/icons/settings.svg"),
                             QStringLiteral("设置"));
    m_sidebar->connectStack(m_stack);

    root->addWidget(m_sidebar);
    root->addWidget(m_stack, 1);

    connect(m_ballotPage, &BallotPage::resultsRequested, this,
            [this]() { m_sidebar->setCurrentIndex(kIndexResult); });
    connect(m_ballotPage, &BallotPage::manageRequested, this,
            [this]() { m_sidebar->setCurrentIndex(kIndexManage); });
    connect(m_managePage, &ManagePage::voteRequested, this,
            [this]() { m_sidebar->setCurrentIndex(kIndexBallot); });

    // 切换页面时刷新一次，保证截止时间、选票统计等状态是最新的。
    connect(m_sidebar, &NavSideBar::itemActivated, this, [this](int index) {
        if (index == kIndexBallot)
            m_ballotPage->refresh();
        else if (index == kIndexManage)
            m_managePage->refresh();
        else if (index == kIndexResult)
            m_resultPage->refresh();
    });

    // 定期刷新停留中的页面，让截止时间与投票结束后公开的结果自动生效。
    auto *refreshTimer = new QTimer(this);
    refreshTimer->setInterval(30000);
    connect(refreshTimer, &QTimer::timeout, this, [this]() {
        if (m_stack->currentIndex() == kIndexManage)
            m_managePage->refresh();
        else if (m_stack->currentIndex() == kIndexResult)
            m_resultPage->refresh();
    });
    refreshTimer->start();
}

QWidget *VotePage::buildSettingsPage() {
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // 设置项统一由 WECore 的 WConfig 管理，这里只嵌入设置控件。
    auto *configWidget =
        new we::config::WConfigWidget(m_store->settingsConfig(), page);
    configWidget->setWindowFlags(Qt::Widget);
    configWidget->setItemAdjuster(
        QStringLiteral("About"), QStringLiteral("Content"),
        [](we::config::WConfigItemWidget *item) {
            QWidget *host = item ? item->editorWidget() : nullptr;
            if (!host || !host->layout() || host->layout()->count() > 0)
                return;
            host->layout()->addWidget(buildAboutPanel(host));
        });
    layout->addWidget(configWidget);

    // 保存成功：独立运行时设置页包含基础设置与样式，同步回宿主配置。
    connect(configWidget, &QDialog::accepted, this, [this]() {
        if (PPlugin && PPlugin->isActiveMainWidget())
            we::config::WCoreSettings::syncToHost(m_store->settingsConfig());
    });
    // 取消：内嵌模式下 WConfigWidget 会 close() 隐藏自身，这里重新显示以保持页面可见。
    connect(configWidget, &QDialog::rejected, configWidget,
            [configWidget]() { configWidget->show(); });

    return page;
}
