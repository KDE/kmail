/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "kmail_private_export.h"
#include <KActionMenu>
#include <QDateTime>
class QAction;

class KMAILTESTS_TESTS_EXPORT SnoozeMenu : public KActionMenu
{
    Q_OBJECT
public:
    enum class SnoozeType : uint8_t {
        Unknown = 0,
        OneHourLater,
        EightHoursLater,
        Tomorrow,
        NextWeek,
        Custom,
    };
    Q_ENUM(SnoozeType)

    explicit SnoozeMenu(QObject *parent = nullptr);
    ~SnoozeMenu() override;

    /** Local wake-up date computed from @p now; invalid for Custom/Unknown. */
    [[nodiscard]] static QDateTime wakeUpDateTime(SnoozeType type, const QDateTime &now);

Q_SIGNALS:
    void snoozeRequested(SnoozeMenu::SnoozeType type);

private:
    KMAIL_NO_EXPORT void slotSnoozeRequested(QAction *act);
};
