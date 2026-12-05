
cmake_minimum_required(VERSION 3.16)

project(DSA_project
    VERSION 1.0
    LANGUAGES CXX
)

# ==========================================
# C++ CONFIGURATION
# ==========================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ==========================================
# SOURCE FILES
# ==========================================

set(SOURCES
    src/main.cpp
    src/menu.cpp

    src/BookingManagement.cpp
    src/CustomerManagement.cpp
    src/InvoiceAndPayment.cpp
    src/MaintenanceManagement.cpp
    src/RoomManagement.cpp
    src/RoomTypeManagement.cpp
    src/ServiceManagement.cpp
    src/StatisticsAndReports.cpp
    src/StayManagement.cpp
    src/Storage.cpp
    # src/UndoOperation.cpp
    src/VIPBookingQueue.cpp
)

# ==========================================
# EXECUTABLE
# ==========================================

add_executable(${PROJECT_NAME} ${SOURCES})

# ==========================================
# INCLUDE DIRECTORIES
# ==========================================

target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

# ==========================================
# COMPILER OPTIONS
# ==========================================

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()
