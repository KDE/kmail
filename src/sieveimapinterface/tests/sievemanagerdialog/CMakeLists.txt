# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
add_executable(sievemanagerdialog sievemanagerdialog.cpp)

target_link_libraries(
    sievemanagerdialog
    KPim6::KSieveUi
    kmailprivate
    qt6keychain
)
