if(WIN32)
    set(ASTER "${CMAKE_SOURCE_DIR}/external/AsterEngine/src")
    target_sources(graphique PRIVATE
        "${ASTER}/renderer/framebuffer.c"
        "${ASTER}/shapes/circle.c"
        "${ASTER}/shapes/line.c"
        "${ASTER}/shapes/square.c")
    target_include_directories(graphique PRIVATE "${ASTER}")
    target_link_libraries(graphique PRIVATE user32 gdi32)

    if(NOT MSVC)
        set_source_files_properties("${ASTER}/renderer/framebuffer.c" PROPERTIES COMPILE_OPTIONS "-include;stdio.h")
    endif()
endif()