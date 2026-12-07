cmake_minimum_required(VERSION 3.15)

project(BagetScript VERSION 0.1 LANGUAGES CXX)
project(BagetScript VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
else()
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

include_directories(include)

set(SOURCES
    src/main.cpp
    src/repl/repl.cpp
    src/lexer/lexer.cpp
    src/parser/parser.cpp
    src/interpreter/interpreter.cpp
    src/common/token.cpp
    src/interpreter/native_library.cpp
)

add_executable(bagetscript ${SOURCES})

target_link_libraries(bagetscript PRIVATE ${CMAKE_DL_LIBS})

enable_testing()

add_executable(bagetscript_tests
    tests/unit_tests.cpp
    src/lexer/lexer.cpp
    src/parser/parser.cpp
    src/interpreter/interpreter.cpp
    src/common/token.cpp
    src/interpreter/native_library.cpp
)


target_include_directories(bagetscript_tests PRIVATE include)

target_link_libraries(bagetscript_tests PRIVATE ${CMAKE_DL_LIBS})

add_test(NAME bagetscript_unit_tests COMMAND bagetscript_tests)

if(MSVC)
    add_custom_command(TARGET bagetscript_tests POST_BUILD
        COMMAND cmd.exe /d /c "chcp 65001>nul && \"$<TARGET_FILE:bagetscript_tests>\""
        COMMENT "Exécution des tests unitaires BagetScript"
    )
else()
    add_custom_command(TARGET bagetscript_tests POST_BUILD
        COMMAND $<TARGET_FILE:bagetscript_tests>
        COMMENT "Exécution des tests unitaires BagetScript"
    )
endif()

target_compile_definitions(bagetscript PRIVATE BGT_LIBS_DIR="${CMAKE_SOURCE_DIR}/libs")
target_compile_definitions(bagetscript_tests PRIVATE BGT_LIBS_DIR="${CMAKE_SOURCE_DIR}/libs")

function(bagetscript_native_module name directory)
    file(GLOB_RECURSE sources CONFIGURE_DEPENDS "${directory}/*.c" "${directory}/*.cpp")
    if(NOT sources)
        return()
    endif()

    add_library(${name} SHARED ${sources})
    target_include_directories(${name} PRIVATE "${CMAKE_SOURCE_DIR}/include" "${directory}")
    set_target_properties(${name} PROPERTIES
        PREFIX ""
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/libs/$<0:>"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/libs/$<0:>")
    if(NOT MSVC)
        target_link_libraries(${name} PRIVATE m)
    endif()
    add_dependencies(bagetscript ${name})
    add_dependencies(bagetscript_tests ${name})

    include("${directory}/module.cmake" OPTIONAL)
endfunction()

file(GLOB native_module_directories LIST_DIRECTORIES true "${CMAKE_SOURCE_DIR}/libs/*")
foreach(directory IN LISTS native_module_directories)
    if(IS_DIRECTORY "${directory}")
        get_filename_component(name "${directory}" NAME)
        bagetscript_native_module(${name} "${directory}")
    endif()
endforeach()