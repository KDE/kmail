/*
   SPDX-FileCopyrightText: 2016-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "checkindexingmanager.h"

#include "checkindexingjob.h"
#include "kmail_debug.h"
#include <Akonadi/CachePolicy>
#include <Akonadi/EntityHiddenAttribute>
#include <Akonadi/EntityTreeModel>
#include <KConfigGroup>
#include <KSharedConfig>
#include <MailCommon/MailUtil>
#include <PIM/indexeditems.h>
#include <PimCommon/PimUtil>
#include <PimCommonAkonadi/MailUtil>
#include <QDBusInterface>
#include <QTimer>
#include <chrono>
#include <kconfig_version.h>

using namespace std::chrono_literals;
using namespace Qt::Literals::StringLiterals;

CheckIndexingManager::CheckIndexingManager(Akonadi::Search::PIM::IndexedItems *indexer, QObject *parent)
    : QObject(parent)
    , mIndexedItems(indexer)
    , mTimer(new QTimer(this))
{
    mTimer->setSingleShot(true);
    mTimer->setInterval(5s);
    connect(mTimer, &QTimer::timeout, this, &CheckIndexingManager::checkNextCollection);
}

CheckIndexingManager::~CheckIndexingManager()
{
    callToReindexCollection();
    const KSharedConfig::Ptr cfg = KSharedConfig::openConfig(u"kmailsearchindexingrc"_s);
    KConfigGroup grp = cfg->group(u"General"_s);
    grp.writeEntry(u"collectionsIndexed"_s, mCollectionsIndexed);
}

void CheckIndexingManager::start(QAbstractItemModel *collectionModel)
{
    if (mIsReady) {
        const KSharedConfig::Ptr cfg = KSharedConfig::openConfig(u"kmailsearchindexingrc"_s);
        KConfigGroup grp = cfg->group(u"General"_s);
        const QDateTime lastDateTime = grp.readEntry(u"lastCheck"_s, QDateTime());
        // Check each 7 days
        QDateTime today = QDateTime::currentDateTime();
        if (!lastDateTime.isValid() || today > lastDateTime.addDays(7)) {
            mIndex = 0;
            mListCollection.clear();
            mCollectionsIndexed = grp.readEntry(u"collectionsIndexed"_s, QList<qint64>());
            if (collectionModel) {
                initializeCollectionList(collectionModel);
                if (!mListCollection.isEmpty()) {
                    qCDebug(KMAIL_LOG) << "Number of collection to check " << mListCollection.count();
                    mIsReady = false;
                    mTimer->start();
                }
            }
        }
    }
}

void CheckIndexingManager::createJob()
{
    auto job = new CheckIndexingJob(mIndexedItems, this);
    job->setCollection(mListCollection.at(mIndex));
    connect(job, &CheckIndexingJob::finished, this, &CheckIndexingManager::indexingFinished);
    job->start();
}

void CheckIndexingManager::checkNextCollection()
{
    if (mIndex < mListCollection.count()) {
        createJob();
    }
}

void CheckIndexingManager::callToReindexCollection()
{
    if (!mCollectionsNeedToBeReIndexed.isEmpty()) {
        QDBusInterface interfaceAkonadiIndexer(PimCommon::MailUtil::indexerServiceName(), u"/"_s, u"org.freedesktop.Akonadi.Indexer"_s);
        if (interfaceAkonadiIndexer.isValid()) {
            qCDebug(KMAIL_LOG) << "Reindex collections :" << mCollectionsNeedToBeReIndexed;
            interfaceAkonadiIndexer.asyncCall(u"reindexCollections"_s, QVariant::fromValue(mCollectionsNeedToBeReIndexed));
        }
    }
}

void CheckIndexingManager::indexingFinished(qint64 col, bool reindexCollection)
{
    if (col != -1) {
        if (!mCollectionsIndexed.contains(col)) {
            mCollectionsIndexed.append(col);
        }
    }
    if (reindexCollection && col != -1) {
        if (!mCollectionsNeedToBeReIndexed.contains(col)) {
            mCollectionsNeedToBeReIndexed.append(col);
        }
        if (mCollectionsNeedToBeReIndexed.count() > 30) {
            callToReindexCollection();
            mCollectionsNeedToBeReIndexed.clear();
        }
    }
    mIndex++;
    if (mIndex < mListCollection.count()) {
        mTimer->start();
    } else {
        mIsReady = true;
        mIndex = 0;
        callToReindexCollection();
        mListCollection.clear();
        mCollectionsNeedToBeReIndexed.clear();

        const KSharedConfig::Ptr cfg = KSharedConfig::openConfig(u"kmailsearchindexingrc"_s);
        KConfigGroup grp = cfg->group(u"General"_s);
        grp.writeEntry(u"lastCheck"_s, QDateTime::currentDateTime());
        grp.deleteEntry(u"collectionsIndexed"_s);
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
        grp.syncNow();
#else
        grp.sync();
#endif
    }
}

void CheckIndexingManager::initializeCollectionList(QAbstractItemModel *model, const QModelIndex &parentIndex)
{
    const int rowCount = model->rowCount(parentIndex);
    for (int row = 0; row < rowCount; ++row) {
        const QModelIndex index = model->index(row, 0, parentIndex);
        const auto collection = model->data(index, Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();

        if (!collection.isValid() || MailCommon::Util::isVirtualCollection(collection)) {
            continue;
        }
        if (collection.hasAttribute<Akonadi::EntityHiddenAttribute>()) {
            continue;
        }
        if (PimCommon::Util::isImapResource(collection.resource()) && !collection.cachePolicy().localParts().contains("RFC822"_L1)) {
            continue;
        }
        if (!mCollectionsIndexed.contains(collection.id())) {
            mListCollection.append(collection);
        }
        if (model->rowCount(index) > 0) {
            initializeCollectionList(model, index);
        }
    }
}

#include "moc_checkindexingmanager.cpp"
