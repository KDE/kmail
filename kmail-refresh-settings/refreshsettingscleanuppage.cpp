/*
   SPDX-FileCopyrightText: 2019-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "refreshsettingscleanuppage.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <QHBoxLayout>
#include <QPushButton>
#include <QRegularExpression>
#include <kconfig_version.h>

using namespace Qt::Literals::StringLiterals;
RefreshSettingsCleanupPage::RefreshSettingsCleanupPage(QWidget *parent)
    : QWidget(parent)
{
    auto mainLayout = new QHBoxLayout(this);
    mainLayout->setObjectName("mainLayout"_L1);
    mainLayout->setContentsMargins({});
    auto button = new QPushButton(i18nc("@action:button", "Clean"), this);
    button->setObjectName("button"_L1);
    mainLayout->addWidget(button);
    connect(button, &QPushButton::clicked, this, &RefreshSettingsCleanupPage::cleanSettings);
}

RefreshSettingsCleanupPage::~RefreshSettingsCleanupPage() = default;

void RefreshSettingsCleanupPage::cleanSettings()
{
    const QStringList configNameFiles{u"kmail2rc"_s, u"kontactrc"_s};
    for (const QString &configName : configNameFiles) {
        initCleanupFolderSettings(configName);
        initCleanupFiltersSettings(configName);
        initCleanDialogSettings(configName);
        initCleanupDialogSettings(configName);
        removeTipOfDay(configName);
    }
    Q_EMIT cleanUpDone();
}

void RefreshSettingsCleanupPage::removeTipOfDay(const QString &configName)
{
    KSharedConfigPtr settingsrc = KSharedConfig::openConfig(configName);

    if (const QString tipOfDayStr = u"TipOfDay"_s; settingsrc->hasGroup(tipOfDayStr)) {
        settingsrc->deleteGroup(tipOfDayStr);
    }
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    settingsrc->syncNow();
#else
    settingsrc->sync();
#endif
    Q_EMIT cleanDoneInfo(i18n("Remove obsolete \"TipOfDay\" settings: Done"));
}

void RefreshSettingsCleanupPage::initCleanDialogSettings(const QString &configName)
{
    KSharedConfigPtr settingsrc = KSharedConfig::openConfig(configName);

    const QStringList dialogList = settingsrc->groupList().filter(QRegularExpression(u".*Dialog$"_s));
    for (const QString &str : dialogList) {
        settingsrc->deleteGroup(str);
    }
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    settingsrc->syncNow();
#else
    settingsrc->sync();
#endif
    Q_EMIT cleanDoneInfo(i18n("Delete Dialog settings in file `%1`: Done", configName));
}

void RefreshSettingsCleanupPage::initCleanupFiltersSettings(const QString &configName)
{
    KSharedConfigPtr settingsrc = KSharedConfig::openConfig(configName);

    const QStringList filterList = settingsrc->groupList().filter(QRegularExpression(u"Filter #\\d+"_s));
    for (const QString &str : filterList) {
        settingsrc->deleteGroup(str);
    }
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    settingsrc->syncNow();
#else
    settingsrc->sync();
#endif
    Q_EMIT cleanDoneInfo(i18n("Delete Filters settings in file `%1`: Done", configName));
}

void RefreshSettingsCleanupPage::initCleanupFolderSettings(const QString &configName)
{
    KSharedConfigPtr settingsrc = KSharedConfig::openConfig(configName);

    const QStringList folderList = settingsrc->groupList().filter(QRegularExpression(u"Folder-\\d+"_s));
    for (const QString &str : folderList) {
        KConfigGroup oldGroup = settingsrc->group(str);
        cleanupFolderSettings(oldGroup);
        if (oldGroup.keyList().isEmpty()) {
            oldGroup.deleteGroup();
        }
    }
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    settingsrc->syncNow();
#else
    settingsrc->sync();
#endif
    Q_EMIT cleanDoneInfo(i18n("Clean Folder Settings in setting file `%1`: Done", configName));
}

void RefreshSettingsCleanupPage::cleanupFolderSettings(KConfigGroup &oldGroup)
{
    if (const bool mailingListEnabled = oldGroup.readEntry("MailingListEnabled", false); !mailingListEnabled) {
        oldGroup.deleteEntry("MailingListEnabled");
    }
    if (const int mailingListFeatures = oldGroup.readEntry("MailingListFeatures", 0); mailingListFeatures == 0) {
        oldGroup.deleteEntry("MailingListFeatures");
    }
    if (const int mailingListHandler = oldGroup.readEntry("MailingListHandler", 0); mailingListHandler == 0) {
        oldGroup.deleteEntry("MailingListHandler");
    }
    if (const QString mailingListId = oldGroup.readEntry("MailingListId"); mailingListId.isEmpty()) {
        oldGroup.deleteEntry("MailingListId");
    }

    if (const bool putRepliesInSameFolder = oldGroup.readEntry("PutRepliesInSameFolder", false); !putRepliesInSameFolder) {
        oldGroup.deleteEntry("PutRepliesInSameFolder");
    }

    if (const bool folderHtmlLoadExtPreference = oldGroup.readEntry("htmlLoadExternalOverride", false); !folderHtmlLoadExtPreference) {
        oldGroup.deleteEntry("htmlLoadExternalOverride");
    }
    if (const bool useDefaultIdentity = oldGroup.readEntry("UseDefaultIdentity", false)) {
        oldGroup.deleteEntry("UseDefaultIdentity");
    }
}

void RefreshSettingsCleanupPage::initCleanupDialogSettings(const QString &configName)
{
    KSharedConfigPtr settingsrc = KSharedConfig::openConfig(configName);

    const QStringList dialogListName{u"AddHostDialog"_s,
                                     u"AuditLogViewer"_s,
                                     u"CollectionPropertiesDialog"_s,
                                     u"MailSourceWebEngineViewer"_s,
                                     u"SelectAddressBookDialog"_s,
                                     u"VCardViewer"_s,
                                     u"MailSourceWebEngineViewer"_s,
                                     u"ConfigurePluginsWidget"_s,
                                     u"ConfigureAgentsWidget"_s,
                                     u"AuditLogViewer"_s};
    for (const QString &str : dialogListName) {
        KConfigGroup oldGroup = settingsrc->group(str);
        cleanupFolderSettings(oldGroup);
    }
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    settingsrc->syncNow();
#else
    settingsrc->sync();
#endif
    Q_EMIT cleanDoneInfo(i18n("Clean Dialog Size in setting file `%1`: Done", configName));
}

#include "moc_refreshsettingscleanuppage.cpp"
