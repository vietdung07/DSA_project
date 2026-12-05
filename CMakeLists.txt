
cmake_minimum_required(VERSION 3.20)

project(project
    VERSION 1.0
    LANGUAGES CXX
)

# C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Create executable
add_executable(project
    src/main.cpp
    src/menu.cpp
)

# Include directories
target_include_directories(project
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)
