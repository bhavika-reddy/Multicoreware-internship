cmake_minimum_required(VERSION 3.21)
project(QNN_CIFAR10_App)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Paths
set(QNN_SDK_ROOT "C:/Qualcomm/qairt/2.26.2.240911")
set(OPENCV_DIR "C:/opencv/opencv/build")

# OpenCV
set(OpenCV_DIR "${OPENCV_DIR}/x64/vc16/lib")
find_package(OpenCV REQUIRED)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${QNN_SDK_ROOT}/include/QNN
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/utilities/src
)

set(SOURCES
    src/main.cpp
    utilities/src/FileUtils.cpp
)

# Executable
add_executable(qnn_cifar10 ${SOURCES})

# Link libraries
target_link_directories(qnn_cifar10 PRIVATE
    ${QNN_SDK_ROOT}/lib/x86_64-windows-msvc
)

target_link_libraries(qnn_cifar10
    ${OpenCV_LIBS}
)