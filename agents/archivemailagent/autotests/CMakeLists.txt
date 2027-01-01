include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

# Convenience macro to add unit tests.
macro(archivemail_agent _source)
    set(_test ${_source})
    get_filename_component(_name ${_source} NAME_WE)
    add_executable(
        ${_name}
        ${_test}
        ${_name}.h
    )
    add_test(NAME ${_name} COMMAND ${_name})
    ecm_mark_as_test(${_name})
    target_link_libraries(
        ${_name}
        archivemailagentwidgets
        Qt::Test
        Qt::Core
        KPim6::MailCommon
        KPim6::AkonadiCore
        KF6::KIOWidgets
        KF6::I18n
    )
endmacro()

archivemail_agent(archivemailinfotest.cpp)

add_akonadi_isolated_test(SOURCE archivemailwidgettest.cpp LINK_LIBRARIES
    archivemailagentwidgets
    Qt::Test
    Qt::Core
    KPim6::MailCommon
    KPim6::AkonadiCore
    KF6::KIOWidgets
    KF6::I18n
)
archivemail_agent(formatcomboboxtest.cpp)
archivemail_agent(unitcomboboxtest.cpp)
archivemail_agent(archivemailrangewidgettest.cpp)
archivemail_agent(archivemailagentutiltest.cpp)
