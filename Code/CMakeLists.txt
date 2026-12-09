cmake_minimum_required(VERSION 3.20)
project(RetroMovies LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(RetroMovies WIN32
    src/main.cpp
    src/MovieData.cpp
    src/AppWindow.cpp
    src/AppWindow2.cpp
    src/AppWindow3.cpp
    src/AppWindow4.cpp
    src/AppWindow5.cpp
    resources/resource.rc
)

target_include_directories(RetroMovies PRIVATE src resources)

# RC compiler needs to find the JSON data files at the repo root
set_source_files_properties(resources/resource.rc PROPERTIES
    COMPILE_OPTIONS "/I\"${CMAKE_SOURCE_DIR}/..\""
)

target_link_libraries(RetroMovies PRIVATE
    comctl32 gdi32 user32 shell32 wininet gdiplus
)

target_compile_definitions(RetroMovies PRIVATE
    WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE
)

if(MSVC)
    target_compile_options(RetroMovies PRIVATE /W3 /utf-8)

    # Statically link the MSVC runtime so the exe needs no VC++ Redistributable.
    set_property(TARGET RetroMovies PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set_target_properties(RetroMovies PROPERTIES
    OUTPUT_NAME "RetroMovies"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>"
)
