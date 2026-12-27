find_program(CA65_EXECUTABLE ca65)
find_program(LD65_EXECUTABLE ld65)
if(NOT CA65_EXECUTABLE OR NOT LD65_EXECUTABLE)
    message(STATUS "ca65 and ld65 are required to build the PX ROMs")
    return()
endif()

find_package(Python3 QUIET COMPONENTS Interpreter)
if(NOT Python3_Interpreter_FOUND)
    message(STATUS "Python 3 is required to generate ROM .coe files")
endif()

function(add_px_rom name source_directory)
    set(source_base "${CMAKE_CURRENT_SOURCE_DIR}/${source_directory}/${name}")
    set(output_directory "${CMAKE_CURRENT_BINARY_DIR}/${name}")
    set(output_base "${output_directory}/${name}")

    set(outputs "${output_base}.bin" "${output_base}.lbl")
    if(NOT name STREQUAL "bios")
        set(map_options -m "${output_base}.map")
        list(APPEND outputs "${output_base}.map")
    endif()

    add_custom_command(
        OUTPUT "${output_base}.o"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${output_directory}"
        COMMAND ${CA65_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/${source_directory}"
                --create-dep "${output_base}.d" -o "${output_base}.o" "${source_base}.s"
        DEPENDS "${source_base}.s"
        DEPFILE "${output_base}.d"
        VERBATIM
    )
    add_custom_command(
        OUTPUT ${outputs}
        COMMAND ${LD65_EXECUTABLE} -C "${source_base}.cfg" -o "${output_base}.bin"
                -Ln "${output_base}.lbl" ${map_options} "${output_base}.o"
        DEPENDS "${source_base}.cfg" "${output_base}.o"
        VERBATIM
    )

    if(Python3_Interpreter_FOUND)
        set(coe_script "${CMAKE_CURRENT_SOURCE_DIR}/coe.py")
        add_custom_command(
            OUTPUT "${output_base}.coe"
            COMMAND Python3::Interpreter "${coe_script}" "${output_base}.bin" "${output_base}.coe"
            DEPENDS "${coe_script}" "${output_base}.bin"
            VERBATIM
        )
        list(APPEND outputs "${output_base}.coe")
    endif()

    add_custom_target(px-rom-${name} DEPENDS ${outputs})
endfunction()

add_px_rom(bios bios)
add_px_rom(checkerboard samples/checkerboard)
add_px_rom(hello samples/hello)
add_px_rom(hextiles samples/hextiles)

add_custom_target(px-roms)
add_dependencies(px-roms px-rom-bios px-rom-checkerboard px-rom-hello px-rom-hextiles)
