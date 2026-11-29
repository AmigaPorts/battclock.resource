# SPDX-License-Identifier: MPL-2.0
cmake_minimum_required(VERSION 3.14.0)
project(battclock.resource LANGUAGES C VERSION 47.3)

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

include(CPM-init)
get_verstring(VERSTRING)

if(NOT TARGET devicetree)
    CPMGetPackage(devicetree.resource)
endif()

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_SOURCE_DIR}/install" CACHE PATH "Install path" FORCE)
endif()

add_executable(battclock.resource
    src/main.c
    src/calendar.c
    src/discovery.c
    src/devicetree_address.c
    src/hpet_counter.c
    src/rtc.c
)

target_include_directories(battclock.resource PRIVATE include/private)
target_compile_definitions(battclock.resource PRIVATE
    VERSION_STRING="${VERSTRING}"
    LIBRARY_VERSION=${PROJECT_VERSION_MAJOR}
    LIBRARY_REVISION=${PROJECT_VERSION_MINOR}
    LIBRARY_NAME="${PROJECT_NAME}"
)
target_compile_options(battclock.resource PRIVATE -Os -m68040 -fomit-frame-pointer
    -ffreestanding -fno-builtin -fno-common -Wall -Wextra -Werror)
set_property(TARGET battclock.resource APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds")
target_link_options(battclock.resource PRIVATE -m68020 -nostdlib -nostartfiles -s
    "-Wl,-T${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds"
    "-Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/battclock.resource.map")
target_link_libraries(battclock.resource PRIVATE devicetree gcc)

check_rom(battclock.resource battclock.resource)
bin_to_header(battclock.resource)

add_project_info(
    "PC battery clock for AmigaOS 3.x"
    "marlon@amigadev.com (Marlon Beijer)"
    "driver/other"
    "m68k-amigaos"
)
add_aminet_readme_generator(battclock.resource "battclock.resource.readme")

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/battclock.resource DESTINATION Devs)
install(FILES LICENSE DESTINATION Developer)
