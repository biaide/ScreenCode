cmake_minimum_required(VERSION 3.20)
cmake_policy(SET CMP0091 NEW)

project(ScreenCode VERSION 0.1.5 LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR "ScreenCode supports Windows 11 x64 only.")
endif()

# ScreenCode deliberately has no 32-bit build. Fail instead of accidentally
# producing an x86 executable from a differently configured toolchain.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "ScreenCode supports x64 only. 32-bit/x86 builds are not supported.")
endif()

if(NOT MSVC)
    message(FATAL_ERROR "ScreenCode's supported build toolchain is Microsoft Visual C++ (MSVC) x64.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Use the DLL form of the Microsoft C/C++ Runtime (/MD, /MDd).
# ZXing itself is still linked statically into ScreenCode.exe.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

include(FetchContent)

# Build only the barcode-reading parts of ZXing-C++.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ZXING_READERS ON CACHE BOOL "" FORCE)
set(ZXING_WRITERS OFF CACHE STRING "" FORCE)
set(ZXING_C_API OFF CACHE BOOL "" FORCE)
set(ZXING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ZXING_EXAMPLES_QT OFF CACHE BOOL "" FORCE)
set(ZXING_BLACKBOX_TESTS OFF CACHE BOOL "" FORCE)
set(ZXING_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(ZXING_TEST_DOTNET OFF CACHE BOOL "" FORCE)
set(ZXING_TEST_GO OFF CACHE BOOL "" FORCE)
set(ZXING_TEST_INSTALL OFF CACHE BOOL "" FORCE)
set(ZXING_PYTHON_MODULE OFF CACHE BOOL "" FORCE)
set(ZXING_EXPERIMENTAL_API OFF CACHE BOOL "" FORCE)
set(ZXING_LINK_CPP_STATICALLY OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    zxing_cpp
    URL https://github.com/zxing-cpp/zxing-cpp/releases/download/v3.1.0/zxing-cpp-3.1.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(zxing_cpp)

configure_file(src/resource.rc.in ${CMAKE_CURRENT_BINARY_DIR}/resource.rc @ONLY)

add_executable(ScreenCode WIN32
    src/main.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/resource.rc
)

target_compile_definitions(ScreenCode PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

target_compile_options(ScreenCode PRIVATE
    /W4
    /permissive-
    /utf-8
    /EHsc
)

target_link_libraries(ScreenCode PRIVATE
    ZXing::ZXing
    user32
    gdi32
)

set_target_properties(ScreenCode PROPERTIES
    OUTPUT_NAME "ScreenCode"
)
