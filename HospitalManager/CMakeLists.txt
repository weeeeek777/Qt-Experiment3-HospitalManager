cmake_minimum_required(VERSION 3.19)

project(HospitalManager VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Sql)

# ---------------------------------------------------------------------------
# 业务核心库：数据库访问层 / Model 层 / 视图层
# 主程序、自测程序、截图程序共用同一份代码，保证“被测代码 == 运行代码”
# ---------------------------------------------------------------------------
set(HOSPITAL_CORE_SOURCES
    src/AppInfo.h
    src/db/DatabaseManager.h
    src/db/DatabaseManager.cpp
    src/model/PatientTableModel.h
    src/model/PatientTableModel.cpp
    src/model/DoctorTableModel.h
    src/model/DoctorTableModel.cpp
    src/model/DepartmentTableModel.h
    src/model/DepartmentTableModel.cpp
    src/model/HistoryTableModel.h
    src/model/HistoryTableModel.cpp
    src/delegate/ItemDelegates.h
    src/delegate/ItemDelegates.cpp
    src/ui/UiBootstrap.h
    src/ui/UiBootstrap.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/LoginWidget.h
    src/ui/LoginWidget.cpp
    src/ui/RegisterDialog.h
    src/ui/RegisterDialog.cpp
    src/ui/WelcomeWidget.h
    src/ui/WelcomeWidget.cpp
    src/ui/PatientWidget.h
    src/ui/PatientWidget.cpp
    src/ui/PatientEditDialog.h
    src/ui/PatientEditDialog.cpp
    src/ui/DoctorWidget.h
    src/ui/DoctorWidget.cpp
    src/ui/DoctorEditDialog.h
    src/ui/DoctorEditDialog.cpp
    src/ui/DepartmentWidget.h
    src/ui/DepartmentWidget.cpp
    src/ui/DepartmentEditDialog.h
    src/ui/DepartmentEditDialog.cpp
    src/ui/HistoryWidget.h
    src/ui/HistoryWidget.cpp
    src/ui/QueryDialog.h
    src/ui/QueryDialog.cpp
)

add_library(hospital_core STATIC ${HOSPITAL_CORE_SOURCES})
target_include_directories(hospital_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(hospital_core PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Sql)

# ---------------------------------------------------------------------------
# 主程序
# ---------------------------------------------------------------------------
add_executable(HospitalManager src/main.cpp)
target_link_libraries(HospitalManager PRIVATE hospital_core)

# ---------------------------------------------------------------------------
# 数据层自测程序（控制台，无界面，用于实验报告的“测试结果”）
# ---------------------------------------------------------------------------
add_executable(HospitalSelfTest tests/selftest_main.cpp)
target_link_libraries(HospitalSelfTest PRIVATE hospital_core)

# ---------------------------------------------------------------------------
# 截图程序（离屏渲染真实窗口，用于生成实验报告插图）
# ---------------------------------------------------------------------------
add_executable(HospitalScreenshots tools/screenshot_main.cpp)
target_link_libraries(HospitalScreenshots PRIVATE hospital_core)

if(MSVC)
    target_compile_options(hospital_core PUBLIC /utf-8)
endif()
