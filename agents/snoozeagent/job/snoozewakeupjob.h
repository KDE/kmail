/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "snoozeinfo.h"
#include <Akonadi/Item>
#include <QObject>

class KJob;

/**
 * Wakes one snoozed message up: unlink it from the virtual Snooze collection,
 * drop its SnoozeAttribute, mark it unread if the setting says so, and notify.
 *
 * Nothing here is needed for the message to become visible again -- the
 * message list proxy already shows it once the deadline has passed. This job
 * only performs the clean-up and the user-visible notification.
 */
class SnoozeWakeUpJob : public QObject
{
    Q_OBJECT
public:
    explicit SnoozeWakeUpJob(const Snooze::SnoozeInfo &info, QObject *parent = nullptr);
    ~SnoozeWakeUpJob() override;

    void start();

    [[nodiscard]] bool canStart() const;

    /** Cancel rather than wake up: no notification, the unread flag is left alone. */
    void setSilent(bool silent);

Q_SIGNALS:
    void wakeUpDone();
    void wakeUpFailed(const QString &error);

private:
    void slotOpenMail();
    void doStart();
    void slotItemFetchDone(KJob *job);
    void slotUnlinkDone(KJob *job);
    void slotItemModifyDone(KJob *job);
    void modifyItem();
    void failed(const QString &error);
    void notifyUser();

    const Snooze::SnoozeInfo mInfo;
    Akonadi::Item mItem;
    bool mSilent = false;
};
