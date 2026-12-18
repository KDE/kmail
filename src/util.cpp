/*
    SPDX-FileCopyrightText: 2005 Till Adam <adam@kde.org>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "util.h"

#include "job/handleclickedurljob.h"
#include "kmail_debug.h"
#include <Akonadi/AgentManager>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMime/Message>
#include <KMime/Util>
#include <KSharedConfig>
#include <TextAddonsWidgets/ExecutableUtils>

#include <KEmailAddress>
#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
#include <KWaylandExtras>
#endif
#include <KWindowSystem>
#include <QAction>
#include <QProcess>

using namespace MailCommon;
using namespace KMail;
using namespace Qt::Literals::StringLiterals;

bool KMail::Util::checkNoReplyEmails(const QString &email, QWidget *parent)
{
    QString tname;
    QString temail;
    KEmailAddress::extractEmailAddressAndName(email, temail, tname); // ignore return value
    if (temail.startsWith("noreply@"_L1)) {
        const int answer = KMessageBox::questionTwoActions(
            parent,
            i18nc("@info", "It appears that this email address from %1 is not being monitored. Do you wish to reply to this email?", email),
            i18nc("@title:window", "Email Address not Monitored"),
            KGuiItem(i18nc("@action:button", "Do Not Send")),
            KGuiItem(i18nc("@action:button", "Send EMail")));
        if (answer == KMessageBox::ButtonCode::PrimaryAction) {
            return true;
        }
    }
    return false;
}

QList<KMime::Types::Mailbox> KMail::Util::mailingListsFromMessage(const Akonadi::Item &item)
{
    QList<KMime::Types::Mailbox> addresses;
    // determine the mailing list posting address
    if (const Akonadi::Collection parentCollection = item.parentCollection(); parentCollection.isValid()) {
        if (const QSharedPointer<FolderSettings> fd = FolderSettings::forCollection(parentCollection, false);
            fd->isMailingListEnabled() && !fd->mailingListPostAddress().isEmpty()) {
            KMime::Types::Mailbox mailbox;
            mailbox.fromUnicodeString(fd->mailingListPostAddress());
            addresses << mailbox;
        }
    }

    return addresses;
}

Akonadi::Item::Id KMail::Util::putRepliesInSameFolder(const Akonadi::Item &item)
{
    if (const Akonadi::Collection parentCollection = item.parentCollection(); parentCollection.isValid()) {
        if (const QSharedPointer<FolderSettings> fd = FolderSettings::forCollection(parentCollection, false); fd->putRepliesInSameFolder()) {
            return parentCollection.id();
        }
    }
    return -1;
}

bool KMail::Util::handleClickedURL(const QUrl &url,
                                   const QSharedPointer<MailCommon::FolderSettings> &folder,
                                   const Akonadi::Collection &collection,
                                   QWidget *parentWidget)
{
    if (url.scheme() == "mailto"_L1) {
        auto job = new HandleClickedUrlJob;
        job->setUrl(url);
        job->setFolder(folder);
        job->setCurrentCollection(collection);
        job->start();
        return true;
    } else if (url.scheme() == "certificate"_L1) {
        QStringList lst;
        if (parentWidget) {
            lst << u"--parent-windowid"_s << QString::number(static_cast<qlonglong>(parentWidget->winId()));
        }
        lst << u"--query"_s << url.path();
        QString exec = TextAddonsWidgets::ExecutableUtils::findExecutable(u"kleopatra"_s);
        if (exec.isEmpty()) {
            qCWarning(KMAIL_LOG) << "Could not find kleopatra executable in PATH";
            return false;
        }
        QProcess::startDetached(exec, lst);
        return true;
    }
    qCWarning(KMAIL_LOG) << "Can't handle URL:" << url;
    return false;
}

bool KMail::Util::mailingListsHandleURL(const QList<QUrl> &lst, const QSharedPointer<MailCommon::FolderSettings> &folder, const Akonadi::Collection &collection)
{
    const QString handler = (folder->mailingList().handler() == MailingList::KMail) ? u"mailto"_s : u"https"_s;

    QUrl urlToHandle;
    QList<QUrl>::ConstIterator end(lst.constEnd());
    for (QList<QUrl>::ConstIterator itr = lst.constBegin(); itr != end; ++itr) {
        if (handler == (*itr).scheme()) {
            urlToHandle = *itr;
            break;
        }
    }
    if (urlToHandle.isEmpty() && !lst.empty()) {
        urlToHandle = lst.constFirst();
    }

    if (!urlToHandle.isEmpty()) {
        return Util::handleClickedURL(urlToHandle, folder, collection);
    } else {
        qCWarning(KMAIL_LOG) << "Can't handle url";
        return false;
    }
}

bool KMail::Util::mailingListPost(const QSharedPointer<MailCommon::FolderSettings> &fd, const Akonadi::Collection &col)
{
    if (fd) {
        return KMail::Util::mailingListsHandleURL(fd->mailingList().postUrls(), fd, col);
    }
    return false;
}

bool KMail::Util::mailingListSubscribe(const QSharedPointer<MailCommon::FolderSettings> &fd, const Akonadi::Collection &col)
{
    if (fd) {
        return KMail::Util::mailingListsHandleURL(fd->mailingList().subscribeUrls(), fd, col);
    }
    return false;
}

bool KMail::Util::mailingListUnsubscribe(const QSharedPointer<MailCommon::FolderSettings> &fd, const Akonadi::Collection &col)
{
    if (fd) {
        return KMail::Util::mailingListsHandleURL(fd->mailingList().unsubscribeUrls(), fd, col);
    }
    return false;
}

bool KMail::Util::mailingListArchives(const QSharedPointer<MailCommon::FolderSettings> &fd, const Akonadi::Collection &col)
{
    if (fd) {
        return KMail::Util::mailingListsHandleURL(fd->mailingList().archiveUrls(), fd, col);
    }
    return false;
}

bool KMail::Util::mailingListHelp(const QSharedPointer<MailCommon::FolderSettings> &fd, const Akonadi::Collection &col)
{
    if (fd) {
        return KMail::Util::mailingListsHandleURL(fd->mailingList().helpUrls(), fd, col);
    }
    return false;
}

void KMail::Util::lastEncryptAndSignState(bool &lastEncrypt, bool &lastSign, const std::shared_ptr<KMime::Message> &msg)
{
    lastSign = KMime::isSigned(msg.get());
    lastEncrypt = KMime::isEncrypted(msg.get());
}

void KMail::Util::addQActionHelpText(QAction *action, const QString &text)
{
    action->setStatusTip(text);
    action->setToolTip(text);
    if (action->whatsThis().isEmpty()) {
        action->setWhatsThis(text);
    }
}

void KMail::Util::setActionTrashOrDelete(QAction *action, bool isInTrashFolder)
{
    if (action) {
        action->setText(isInTrashFolder ? i18nc("@action Hard delete, bypassing trash", "&Delete") : i18n("&Move to Trash"));
        action->setIcon(isInTrashFolder ? QIcon::fromTheme(u"edit-delete-shred"_s) : QIcon::fromTheme(u"edit-delete"_s));
        // Use same text as in Text property. Change it in kf5
        action->setToolTip(isInTrashFolder ? i18nc("@action Hard delete, bypassing trash", "Delete") : i18n("Move to Trash"));
    }
}

void KMail::Util::executeAccountWizard(QWidget *parentWidget)
{
    if (const QString path = TextAddonsWidgets::ExecutableUtils::findExecutable(u"accountwizard"_s); path.isEmpty() || !QProcess::startDetached(path, {})) {
        KMessageBox::error(parentWidget,
                           i18n("Could not start the account wizard. "
                                "Please make sure you have AccountWizard properly installed."),
                           i18nc("@title:window", "Unable to start account wizard"));
    }
}

void KMail::Util::setWindowTag(QWidget *window, const QString &tag)
{
    if (!KWindowSystem::isPlatformWayland()) {
        return;
    }
    window->winId();
#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
    KWaylandExtras::setXdgToplevelTag(window->windowHandle(), tag);
#endif
}

bool KMail::Util::agentAvailable(const QString &identifier)
{
    if (!Akonadi::AgentManager::self()->instance(identifier).isValid()) {
        return false;
    }
    // Written by the agent process: reparse to see its latest state.
    const KSharedConfig::Ptr config = KSharedConfig::openConfig(identifier + u"rc"_s);
    config->reparseConfiguration();
    return config->group(u"General"_s).readEntry("enabled", true);
}
