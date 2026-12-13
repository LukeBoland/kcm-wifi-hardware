cmake_minimum_required(VERSION 3.22)
project(kcm-wifi-hardware VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ECM 6.0.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(FeatureSummary)

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml)
find_package(KF6 REQUIRED COMPONENTS CoreAddons I18n KCMUtils Auth)

kcmutils_add_qml_kcm(kcm_wifi_hardware
    SOURCES
        src/wifihardwarekcm.cpp
        src/wifihardwarekcm.h
    QML_FILES
        src/ui/main.qml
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
    src/helper/wifihardwarehelper.cpp
    src/helper/wifihardwarehelper.h
)

target_link_libraries(kcm_wifi_hardware_helper
    PRIVATE
        Qt6::Core
        KF6::AuthCore
)

install(TARGETS kcm_wifi_hardware_helper DESTINATION ${KAUTH_HELPER_INSTALL_DIR})
kauth_install_helper_files(kcm_wifi_hardware_helper org.kde.kcm.wifihardware.helper root)
kauth_install_actions(org.kde.kcm.wifihardware.helper src/helper/org.kde.kcm.wifihardware.helper.actions)

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
