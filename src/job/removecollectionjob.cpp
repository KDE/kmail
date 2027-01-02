/*
   SPDX-FileCopyrightText: 2014-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "removecollectionjob.h"

#include "kmkernel.h"
#include "kmmainwidget.h"
#include <Akonadi/CollectionDeleteJob>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <KDialogJobUiDelegate>
#include <KGuiItem>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMime/Message>
#include <MailCommon/MailKernel>
#include <MailCommon/MailUtil>

using namespace Qt::Literals::StringLiterals;
RemoveCollectionJob::RemoveCollectionJob(QObject *parent)
    : QObject(parent)
{
}

RemoveCollectionJob::~RemoveCollectionJob() = default;

void RemoveCollectionJob::setMainWidget(KMMainWidget *mainWidget)
{
    mMainWidget = mainWidget;
}

void RemoveCollectionJob::setCurrentFolder(const Akonadi::Collection &currentFolder)
{
    mCurrentCollection = currentFolder;
}

void RemoveCollectionJob::start()
{
    auto job = new Akonadi::CollectionFetchJob(mCurrentCollection, Akonadi::CollectionFetchJob::FirstLevel, this);
    // MailCommon displays the error through the delegate in the result handler.
    job->setUiDelegate(new KDialogJobUiDelegate(KJobUiDelegate::AutoHandlingDisabled, mMainWidget));
    job->fetchScope().setContentMimeTypes(QStringList() << KMime::Message::mimeType());
    connect(job, &KJob::result, this, &RemoveCollectionJob::slotDelayedRemoveFolder);
}

void RemoveCollectionJob::slotDelayedRemoveFolder(KJob *job)
{
    const auto *fetchJob = qobject_cast<Akonadi::CollectionFetchJob *>(job);
    if (!fetchJob || fetchJob->error()) {
        if (fetchJob) {
            MailCommon::Util::showJobErrorMessage(job);
        }
        deleteLater();
        return;
    }

    const auto col = CommonKernel->collectionFromId(mCurrentCollection.id());
    if (!mMainWidget->canRemoveFolder(col)) {
        deleteLater();
        return;
    }

    auto listOfCollection = fetchJob->collections();
    const bool hasNotSubDirectory = listOfCollection.isEmpty();
    QString str;
    QString title;
    QString buttonLabel;
    const QString colNameHtmlEscaped{col.name().toHtmlEscaped()};
    if (col.resource() == "akonadi_search_resource"_L1) {
        title = i18nc("@title:window", "Delete Search");
        str = i18n(
            "<qt>Are you sure you want to delete the search <b>%1</b>?<br />"
            "Any messages it shows will still be available in their original folder.</qt>",
            colNameHtmlEscaped);
        buttonLabel = i18nc("@action:button Delete search", "&Delete");
    } else {
        title = i18nc("@title:window", "Delete Folder");

        if (col.statistics().count() == 0) {
            if (hasNotSubDirectory) {
                str = i18n(
                    "<qt>Are you sure you want to delete the empty folder "
                    "<b>%1</b>?</qt>",
                    colNameHtmlEscaped);
            } else {
                str = i18n(
                    "<qt>Are you sure you want to delete the empty folder "
                    "<resource>%1</resource> and all its subfolders? Those subfolders might "
                    "not be empty and their contents will be discarded as well. "
                    "<p><b>Beware</b> that discarded messages are not saved "
                    "into your Trash folder and are permanently deleted.</p></qt>",
                    colNameHtmlEscaped);
            }
        } else {
            if (hasNotSubDirectory) {
                str = i18n(
                    "<qt>Are you sure you want to delete the folder "
                    "<resource>%1</resource>, discarding its contents? "
                    "<p><b>Beware</b> that discarded messages are not saved "
                    "into your Trash folder and are permanently deleted.</p></qt>",
                    colNameHtmlEscaped);
            } else {
                str = i18n(
                    "<qt>Are you sure you want to delete the folder <resource>%1</resource> "
                    "and all its subfolders, discarding their contents? "
                    "<p><b>Beware</b> that discarded messages are not saved "
                    "into your Trash folder and are permanently deleted.</p></qt>",
                    colNameHtmlEscaped);
            }
        }
        buttonLabel = i18nc("@action:button Delete folder", "&Delete");
    }

    if (KMessageBox::warningContinueCancel(mMainWidget,
                                           str,
                                           title,
                                           KGuiItem(buttonLabel, u"edit-delete"_s),
                                           KStandardGuiItem::cancel(),
                                           QString(),
                                           KMessageBox::Notify | KMessageBox::Dangerous)
        == KMessageBox::Continue) {
        // The confirmation dialog runs a nested event loop. Recheck the original target.
        const auto current = CommonKernel->collectionFromId(col.id());
        if (!mMainWidget->canRemoveFolder(current) || current.parentCollection() != col.parentCollection() || current.name() != col.name()) {
            deleteLater();
            return;
        }

        kmkernel->checkFolderFromResources(listOfCollection << current);
        Q_EMIT clearCurrentFolder();

        auto collectionDeletejob = new Akonadi::CollectionDeleteJob(current);
        connect(collectionDeletejob, &KJob::result, this, &RemoveCollectionJob::slotDeletionCollectionResult);
    } else {
        deleteLater();
    }
}

void RemoveCollectionJob::slotDeletionCollectionResult(KJob *job)
{
    if (job) {
        if (!MailCommon::Util::showJobErrorMessage(job)) {
            // TODO
        }
    }
    deleteLater();
}

#include "moc_removecollectionjob.cpp"
