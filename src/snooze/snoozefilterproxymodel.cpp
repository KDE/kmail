/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "snoozefilterproxymodel.h"
#include <Akonadi/EntityTreeModel>
#include <Akonadi/Item>
#include <MailCommon/SnoozeAttribute>

SnoozeFilterProxyModel::SnoozeFilterProxyModel(QObject *parent)
    : QSortFilterProxyModel{parent}
{
    // dataChanged() only re-filters a row when the filter role changed.
    setFilterRole(Akonadi::EntityTreeModel::ItemRole);
}

SnoozeFilterProxyModel::~SnoozeFilterProxyModel() = default;

bool SnoozeFilterProxyModel::showSnoozed() const
{
    return mShowSnoozed;
}

void SnoozeFilterProxyModel::setShowSnoozed(bool newShowSnoozed)
{
    if (mShowSnoozed != newShowSnoozed) {
        beginFilterChange();
        mShowSnoozed = newShowSnoozed;
        endFilterChange(QSortFilterProxyModel::Direction::Rows);
    }
}

bool SnoozeFilterProxyModel::filterAcceptsRow(int row, const QModelIndex &parent) const
{
    if (mShowSnoozed) {
        return true;
    }
    const auto idx = sourceModel()->index(row, 0, parent);
    const auto item = idx.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
    const auto *attr = item.attribute<MailCommon::SnoozeAttribute>();
    return !attr || attr->wakeUpDateTime() <= QDateTime::currentDateTimeUtc();
}

#include "moc_snoozefilterproxymodel.cpp"
