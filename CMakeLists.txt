cmake_minimum_required(VERSION 3.20)
project(DriveUtility LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (NOT WIN32)
    message(FATAL_ERROR
        "DriveUtility ist eine Win32/ReactOS-GUI-Anwendung. Zum Cross-Compilen unter Linux "
        "cmake mit -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw32.cmake aufrufen "
        "(benoetigt das Paket mingw-w64-gcc / i686-w64-mingw32-g++). "
        "In CLion stattdessen ein MinGW-i686-Toolchain-Profil unter Settings > Build, Execution, "
        "Deployment > Toolchains anlegen und fuer dieses Projekt auswaehlen.")
endif()

enable_language(RC)

add_definitions(-DUNICODE -D_UNICODE)

add_executable(DriveUtility WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/Win32DiskProvider.cpp
    src/Localization.cpp
    src/Settings.cpp
    src/DriveUtility.rc
)

target_include_directories(DriveUtility PRIVATE src)

# Unicode-Einstiegspunkt (wWinMain) statt des ANSI-WinMain verwenden.
# libgcc/libstdc++ statisch einbinden, damit die exe auf einem frischen
# Windows/ReactOS-System ohne mitgelieferte MinGW-Laufzeit-DLLs lauffaehig ist.
target_link_options(DriveUtility PRIVATE -municode -static-libgcc -static-libstdc++ -static)

target_link_libraries(DriveUtility PRIVATE
    comctl32
    gdi32
    user32
    kernel32
    advapi32
    shell32
    ole32
    uuid
)
