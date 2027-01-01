# SPDX-FileCopyrightText: 2012-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause
add_definitions(-DTRANSLATION_DOMAIN=\"akonadi_archivemail_agent\")

add_library(archivemailagent STATIC)

# precompiled headers support
if(ENABLE_PCH)
    target_precompile_headers(
        archivemailagent
        PRIVATE
            <QObject>
            <QString>
            <QStringList>
            <QList>
            <QTimer>
            <QWidget>
            <QVBoxLayout>
            <QDialogButtonBox>
            <KLocalizedString>
            <KConfigGroup>
            <KSharedConfig>
            <memory>
    )
endif()
set_property(
    TARGET
        archivemailagent
    PROPERTY
        POSITION_INDEPENDENT_CODE
            ON
)
target_sources(
    archivemailagent
    PRIVATE
        archivemailkernel.cpp
        archivemailmanager.cpp
        archivemailinfo.cpp
        job/archivejob.cpp
        archivemailagentutil.cpp
        archivemailkernel.h
        archivemailmanager.h
        archivemailinfo.h
        job/archivejob.h
        archivemailagentutil.h
)

kconfig_add_kcfg_files(archivemailagent
    settings/archivemailagentsettings.kcfgc
)

qt_add_dbus_adaptor(libarchivemailagent_SRCS org.freedesktop.Akonadi.ArchiveMailAgent.xml archivemailagent.h ArchiveMailAgent)
target_sources(archivemailagent PRIVATE ${libarchivemailagent_SRCS})

ecm_qt_declare_logging_category(archivemailagent HEADER archivemailagent_debug.h IDENTIFIER ARCHIVEMAILAGENT_LOG CATEGORY_NAME org.kde.pim.archivemailagent
        DESCRIPTION "kmail (archivemailagent)"
        OLD_CATEGORY_NAMES log_archivemailagent
        EXPORT KMAIL
)

ki18n_wrap_ui(archivemailagent ui/archivemailwidget.ui)

#if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
#    set_target_properties(archivemailagent PROPERTIES UNITY_BUILD ON)
#endif()
target_link_libraries(
    archivemailagent
    KPim6::MailCommon
    KPim6::AkonadiAgentWidgetBase
    KF6::I18n
    KF6::Notifications
    KF6::KIOWidgets
)

########################### Agent executable ################################

add_executable(
    akonadi_archivemail_agent
    archivemailagent.cpp
    archivemailagent.h
)

target_link_libraries(
    akonadi_archivemail_agent
    archivemailagent
    KPim6::AkonadiCore
    KPim6::IdentityManagementCore
    KPim6::AkonadiAgentWidgetBase
    KF6::KIOWidgets
    KF6::Notifications
    KPim6::MailCommon
    KF6::I18n
)

if(APPLE)
    embed_info_plist(
        akonadi_archivemail_agent
        "org.kde.Akonadi.archivemail"
        "KDE Akonadi Email Archiver"
    )
endif()

install(
    TARGETS
        akonadi_archivemail_agent
        ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
)

install(FILES archivemailagent.desktop DESTINATION "${KDE_INSTALL_DATAROOTDIR}/akonadi/agents")
install(FILES akonadi_archivemail_agent.notifyrc DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})

########## Widgets, shared by the configuration plugin and the tests ##########

add_library(archivemailagentwidgets STATIC)
set_target_properties(
    archivemailagentwidgets
    PROPERTIES
        POSITION_INDEPENDENT_CODE
            ON
)
target_sources(
    archivemailagentwidgets
    PRIVATE
        addarchivemaildialog.cpp
        addarchivemaildialog.h
        addarchivemailwidget.h
        addarchivemailwidget.cpp
        archivemailrangewidget.h
        archivemailrangewidget.cpp
        widgets/hourcombobox.h
        widgets/hourcombobox.cpp
        archivemailwidget.cpp
        archivemailwidget.h
        widgets/formatcombobox.cpp
        widgets/formatcombobox.h
        widgets/unitcombobox.cpp
        widgets/unitcombobox.h
)
target_link_libraries(
    archivemailagentwidgets
    PUBLIC
        archivemailagent
        KPim6::AkonadiCore
        KF6::I18n
)
if(ENABLE_PCH)
    target_precompile_headers(archivemailagentwidgets REUSE_FROM archivemailagent)
endif()

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()

########## Configuration ##############

kcoreaddons_add_plugin(archivemailagentconfig
    INSTALL_NAMESPACE pim6/akonadi/config
)
target_sources(archivemailagentconfig PRIVATE archivemailagentconfig.cpp)
target_link_libraries(
    archivemailagentconfig
    archivemailagentwidgets
    archivemailagent
    KPim6::AkonadiCore
    KF6::I18n
)
#if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
#    set_target_properties(archivemailagentconfig PROPERTIES UNITY_BUILD ON)
#endif()

install(FILES settings/archivemailagentsettings.kcfg DESTINATION ${KDE_INSTALL_KCFGDIR})
