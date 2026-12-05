/*
  This file is part of Kontact.

  SPDX-FileCopyrightText: 2004 Tobias Koenig <tokoe@kde.org>
  SPDX-FileCopyrightText: 2013-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later WITH LicenseRef-Qt-Commercial-exception-1.0
*/

#include "kcmkmailsummary.h"

#include <Akonadi/ETMViewStateSaver>
#include <KMime/Message>
#include <PimCommonAkonadi/CheckedCollectionWidget>
#include <kconfig_version.h>

#include <KAcceleratorManager>
#include <KConfig>
#include <KLocalizedString>
#include <KPluginFactory>
#include <KSharedConfig>

#include <QCheckBox>
#include <QTreeView>
#include <QVBoxLayout>
using namespace Qt::Literals::StringLiterals;

K_PLUGIN_CLASS_WITH_JSON(KCMKMailSummary, "kcmkmailsummary.json")
KCMKMailSummary::KCMKMailSummary(QObject *parent, const KPluginMetaData &data)
    : KCModule(parent, data)
    , mCheckedCollectionWidget(new PimCommon::CheckedCollectionWidget(KMime::Message::mimeType()))
    , mFullPath(new QCheckBox(i18nc("@option:check", "Show full path for folders"), widget()))
{
    initGUI();

    connect(mCheckedCollectionWidget->folderTreeView(), &QAbstractItemView::clicked, this, &KCMKMailSummary::modified);
    connect(mFullPath, &QCheckBox::toggled, this, &KCMKMailSummary::modified);
    KAcceleratorManager::manage(widget());

    load();
}

void KCMKMailSummary::modified()
{
    markAsChanged();
}

void KCMKMailSummary::initGUI()
{
    auto layout = new QVBoxLayout(widget());
    layout->setContentsMargins({});

    mFullPath->setToolTip(i18nc("@info:tooltip", "Show full path for each folder"));
    mFullPath->setWhatsThis(i18nc("@info:whatsthis",
                                  "Enable this option if you want to see the full path "
                                  "for each folder listed in the summary. If this option is "
                                  "not enabled, then only the base folder path will be shown."));
    layout->addWidget(mCheckedCollectionWidget);
    layout->addWidget(mFullPath);
}

void KCMKMailSummary::initFolders()
{
    KSharedConfigPtr _config = KSharedConfig::openConfig(u"kcmkmailsummaryrc"_s);

    mModelState = new KViewStateMaintainer<Akonadi::ETMViewStateSaver>(_config->group(u"CheckState"_s), this);
    mModelState->setSelectionModel(mCheckedCollectionWidget->selectionModel());
}

void KCMKMailSummary::loadFolders()
{
    const KConfig _config(u"kcmkmailsummaryrc"_s);
    const KConfigGroup config(&_config, u"General"_s);
    mModelState->restoreState();
    const bool showFolderPaths = config.readEntry("showFolderPaths", false);
    mFullPath->setChecked(showFolderPaths);
}

void KCMKMailSummary::storeFolders()
{
    KConfig _config(u"kcmkmailsummaryrc"_s);
    KConfigGroup config(&_config, u"General"_s);
    mModelState->saveState();
    config.writeEntry("showFolderPaths", mFullPath->isChecked());
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    config.syncNow();
#else
    config.sync();
#endif
}

void KCMKMailSummary::load()
{
    initFolders();
    loadFolders();

    setNeedsSave(false);
}

void KCMKMailSummary::save()
{
    storeFolders();

    setNeedsSave(false);
}

void KCMKMailSummary::defaults()
{
    mFullPath->setChecked(false);
    setNeedsSave(true);
}
#include "kcmkmailsummary.moc"

#include "moc_kcmkmailsummary.cpp"
