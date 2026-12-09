cmake_minimum_required(VERSION 3.20)

project(TimeProject LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(lib/sofa)
add_subdirectory(lib/eigen EXCLUDE_FROM_ALL)
add_subdirectory(lib/calceph EXCLUDE_FROM_ALL)
add_subdirectory(lib/geographiclib EXCLUDE_FROM_ALL)

add_executable(${PROJECT_NAME}
    src/GOST4401_81.cpp
    src/main.cpp
    src/classTime.cpp
    src/EOP.cpp
    src/transformation.cpp
    src/Ephemeris.cpp
    src/ThirdBodyGravity.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    sofa
    Eigen3::Eigen
    calceph
    GeographicLib
)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()