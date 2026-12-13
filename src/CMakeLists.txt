kcmutils_add_qml_kcm(kcm_wifi_hardware
    SOURCES
        wifihardwarekcm.cpp
        wifihardwarekcm.h
    QML_FILES
        ui/main.qml
)

target_link_libraries(kcm_wifi_hardware
    PRIVATE
        Qt6::Core
        Qt6::Quick
        KF6::CoreAddons
        KF6::I18n
        KF6::KCMUtilsQuick
        KF6::AuthCore
)

add_executable(kcm_wifi_hardware_helper
    helper/wifihardwarehelper.cpp
    helper/wifihardwarehelper.h
)

target_link_libraries(kcm_wifi_hardware_helper
    PRIVATE
        Qt6::Core
        KF6::AuthCore
)

install(TARGETS kcm_wifi_hardware_helper DESTINATION ${KAUTH_HELPER_INSTALL_DIR})
kauth_install_helper_files(kcm_wifi_hardware_helper org.kde.kcm.wifihardware.helper root)
kauth_install_actions(org.kde.kcm.wifihardware.helper helper/org.kde.kcm.wifihardware.helper.actions)
