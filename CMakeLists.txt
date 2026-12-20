cmake_minimum_required(VERSION 3.18)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "RelWithDebInfo")
endif()

set(LLVM_MOS_PLATFORM rp6502)
set(DEVICE /dev/ttyACM0)

include(${CMAKE_CURRENT_LIST_DIR}/tools/rp6502.cmake)

find_package(llvm-mos-sdk REQUIRED)

find_program(OBJDUMP NAMES llvm-objdump objdump REQUIRED)
#find_program(OBJCOPY NAMES llvm-objcopy objcopy REQUIRED)
#find_program(LLVM_NM NAMES llvm-nm REQUIRED)
find_program(PYTHON3 NAMES python3 REQUIRED)
find_program(RP6502_EMU NAMES rp6502-emu REQUIRED)

set(DEBUG_LEVEL 0 CACHE STRING "Sets the debug message level (0-5)")

project(fury VERSION 0.0.1)
enable_language(C ASM)

function(image target name in_file bpp)
    get_filename_component(src_file "${in_file}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    set(out_file "${CMAKE_BINARY_DIR}/CMakeFiles/${target}.rp6502/${name}.rp6502")
    get_filename_component(out_dir "${out_file}" DIRECTORY)

    add_custom_command(
        OUTPUT "${out_file}"
        DEPENDS "${src_file}" "${CMAKE_SOURCE_DIR}/tools/pxo_to_data.py"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${out_dir}"
        COMMAND "${PYTHON3}"
                "${CMAKE_SOURCE_DIR}/tools/pxo_to_data.py"
                "${src_file}"
                "${out_file}"
                "${name}"
                -b "${bpp}"
                ${ARGN}
        VERBATIM
    )
    set_property(TARGET ${target} APPEND PROPERTY
        RP6502_ASSET_ROMS "${out_file}"
    )
endfunction()

function(mapdata target name in_data in_config)
    get_filename_component(data_file "${in_data}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    get_filename_component(config_file "${in_config}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    set(out_file "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}.rp6502/${name}.rp6502")
    get_filename_component(out_dir "${out_file}" DIRECTORY)

    add_custom_command(
        OUTPUT "${out_file}"
        DEPENDS
            "${data_file}"
            "${config_file}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/pxo_to_map.py"
            "${CMAKE_SOURCE_DIR}/src/mobs.json"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${out_dir}"
        COMMAND "${PYTHON3}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/pxo_to_map.py"
                "${data_file}"
                "${config_file}"
                "${out_file}"
                "${name}"
                --mob-config "${CMAKE_SOURCE_DIR}/src/mobs.json"
                ${ARGN}
        VERBATIM
    )
    set_property(TARGET ${target} APPEND PROPERTY
        RP6502_ASSET_ROMS "${out_file}"
    )
endfunction()

#function(generate_sprite FN SOURCE_LIST)
#    get_filename_component(D ${CMAKE_CURRENT_BINARY_DIR}/${FN}.S DIRECTORY)
#    file(MAKE_DIRECTORY ${D})
#    add_custom_command(
#        COMMAND ${PYTHON3} ${CMAKE_SOURCE_DIR}/scripts/spm2code.py ${CMAKE_CURRENT_SOURCE_DIR}/${FN} ${CMAKE_CURRENT_BINARY_DIR}/${FN}.c ${CMAKE_CURRENT_BINARY_DIR}/${FN}.h
#        DEPENDS ${CMAKE_SOURCE_DIR}/scripts/spm2code.py ${FN}
#        OUTPUT ${FN}.c ${FN}.h
#        COMMENT "Generating code for sprite ${FN}"
#        VERBATIM
#    )
#    list(APPEND ${SOURCE_LIST} ${CMAKE_CURRENT_BINARY_DIR}/${FN}.c)
#    set(${SOURCE_LIST} "${${SOURCE_LIST}}" PARENT_SCOPE)
#endfunction()
#
#function(generate_charset FN SOURCE_LIST SECTION)
#    get_filename_component(D ${CMAKE_CURRENT_BINARY_DIR}/${FN}.S DIRECTORY)
#    file(MAKE_DIRECTORY ${D})
#    add_custom_command(
#        COMMAND ${PYTHON3} ${CMAKE_SOURCE_DIR}/scripts/cst2code.py ${CMAKE_CURRENT_SOURCE_DIR}/${FN} ${CMAKE_CURRENT_BINARY_DIR}/${FN}.S --section=${SECTION}
#        DEPENDS ${CMAKE_SOURCE_DIR}/scripts/cst2code.py ${FN}
#        OUTPUT ${FN}.S
#        COMMENT "Generating code for charset ${FN}"
#        VERBATIM
#    )
#    list(APPEND ${SOURCE_LIST} ${CMAKE_CURRENT_BINARY_DIR}/${FN}.S)
#    set(${SOURCE_LIST} "${${SOURCE_LIST}}" PARENT_SCOPE)
#endfunction()

file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/include)
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/include/mob-types.h
           ${CMAKE_CURRENT_BINARY_DIR}/mobs/mob-dispatch.c
    DEPENDS ${CMAKE_SOURCE_DIR}/tools/mobs.py
            ${CMAKE_SOURCE_DIR}/src/mobs.json
    COMMAND "${PYTHON3}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/mobs.py"
            --type-header ${CMAKE_CURRENT_BINARY_DIR}/include/mob-types.h
            --handler-header ${CMAKE_CURRENT_BINARY_DIR}/include/mob-handlers.h
            --code ${CMAKE_CURRENT_BINARY_DIR}/mobs/mob-dispatch.c
            ${CMAKE_SOURCE_DIR}/src/mobs.json
    VERBATIM
)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/include/trigconst.h
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/trigconst.py
    COMMAND "${PYTHON3}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/trigconst.py"
            "${CMAKE_CURRENT_BINARY_DIR}/include/trigconst.h"
    VERBATIM
)

add_executable(${CMAKE_PROJECT_NAME}
    src/bcd.c
    src/char.c
    src/coin.c
    src/debug-isr.S
    src/debug.c
    src/gamepad.c
    src/heart.c
    src/image-loader.c
    src/keyboard.c
    src/main.c
    src/map.c
    src/mob-move.c
    src/mob-simple-health.c
    src/mob-simple-sprite.c
    src/mobs.c
    src/palette.c
    src/player.c
    src/ria.c
    src/skeleton.c
    src/sprites.c
    src/tile.c
    src/util.c
    src/xram.c
    ${CMAKE_CURRENT_BINARY_DIR}/mobs/mob-dispatch.c
    ${CMAKE_CURRENT_BINARY_DIR}/include/mob-types.h
    ${CMAKE_CURRENT_BINARY_DIR}/include/mob-handlers.h
    ${CMAKE_CURRENT_BINARY_DIR}/include/trigconst.h
)
if (DEBUG_MODE)
    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE DEBUG=1)
endif()
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    VERSION="${CMAKE_PROJECT_VERSION}"
    DEBUG_LEVEL=${DEBUG_LEVEL}
)
target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE -Wall -Werror -fnonreentrant)
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES
    LINK_FLAGS "-Wl,-Map,${CMAKE_PROJECT_NAME}.map -Wl,--save-temps"
)
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}/include
    src
)

image(${CMAKE_PROJECT_NAME} tiles ${CMAKE_CURRENT_SOURCE_DIR}/images/tiles.pxo 4)
image(${CMAKE_PROJECT_NAME} font ${CMAKE_CURRENT_SOURCE_DIR}/images/font.pxo 1 --no-palette)
image(${CMAKE_PROJECT_NAME} player ${CMAKE_CURRENT_SOURCE_DIR}/images/player.pxo 4)
image(${CMAKE_PROJECT_NAME} player_attack ${CMAKE_CURRENT_SOURCE_DIR}/images/player_attack.pxo 4)
image(${CMAKE_PROJECT_NAME} sword ${CMAKE_CURRENT_SOURCE_DIR}/images/sword.pxo 4)
image(${CMAKE_PROJECT_NAME} flail ${CMAKE_CURRENT_SOURCE_DIR}/images/flail.pxo 4)
image(${CMAKE_PROJECT_NAME} skeleton ${CMAKE_CURRENT_SOURCE_DIR}/images/skeleton.pxo 4)
image(${CMAKE_PROJECT_NAME} coin ${CMAKE_CURRENT_SOURCE_DIR}/images/coin.pxo 4)
image(${CMAKE_PROJECT_NAME} heart ${CMAKE_CURRENT_SOURCE_DIR}/images/heart.pxo 4)

mapdata(${CMAKE_PROJECT_NAME} level_1
    ${CMAKE_CURRENT_SOURCE_DIR}/images/level_1.pxo
    ${CMAKE_CURRENT_SOURCE_DIR}/images/level_1.json
)

configure_file(src/help.txt.in help.txt @ONLY)
rp6502_asset(${CMAKE_PROJECT_NAME} help ${CMAKE_CURRENT_BINARY_DIR}/help.txt)
rp6502_executable(${CMAKE_PROJECT_NAME} DATA file RESET file)
rp6502_web(${CMAKE_PROJECT_NAME})

set(RP6502_CMD "exec ${PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/tools/rp6502.py -d ${DEVICE}")

add_custom_command(
    COMMAND ${OBJDUMP} -S ${CMAKE_PROJECT_NAME}/${CMAKE_PROJECT_NAME}.elf > ${CMAKE_PROJECT_NAME}/${CMAKE_PROJECT_NAME}.lst
    DEPENDS ${CMAKE_PROJECT_NAME}
    OUTPUT ${CMAKE_PROJECT_NAME}.lst
    VERBATIM
)
add_custom_target(listfile ALL DEPENDS ${CMAKE_PROJECT_NAME}.lst)

add_custom_target(upload
    COMMAND /bin/sh -c "${RP6502_CMD} upload ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}/${CMAKE_PROJECT_NAME}.rp6502"
    DEPENDS ${CMAKE_PROJECT_NAME}/${CMAKE_PROJECT_NAME}.rp6502
    USES_TERMINAL
    VERBATIM
)

add_custom_target(run
    COMMAND /bin/sh -c "${RP6502_CMD} run ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}/${CMAKE_PROJECT_NAME}.rp6502"
    DEPENDS ${CMAKE_PROJECT_NAME}/${CMAKE_PROJECT_NAME}.rp6502
    USES_TERMINAL
    VERBATIM
)

add_custom_target(term
    COMMAND /bin/sh -c "${RP6502_CMD} term"
    USES_TERMINAL
    VERBATIM
)

add_custom_target(emu
    COMMAND /bin/sh -c "${RP6502_EMU} ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}/${CMAKE_PROJECT_NAME}.rp6502 --debug"
    DEPENDS
        ${CMAKE_PROJECT_NAME}/${CMAKE_PROJECT_NAME}.rp6502
        ${CMAKE_PROJECT_NAME}/${CMAKE_PROJECT_NAME}.lst
    USES_TERMINAL
    VERBATIM
)
