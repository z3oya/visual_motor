# ---- Eigen (header-only, vendored) ----
add_library(eigen INTERFACE)
target_include_directories(eigen SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/eigen)

# ---- GLAD ----
add_subdirectory(glad)

# ---- SDL2 ----
add_library(sdl2 INTERFACE)
if(WIN32)
    target_include_directories(sdl2 SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/sdl/include)
    if(MSVC)
        # MSVC: use the prebuilt .lib files
        target_link_libraries(sdl2 INTERFACE
            ${CMAKE_CURRENT_SOURCE_DIR}/sdl/lib/win64/SDL2.lib
            ${CMAKE_CURRENT_SOURCE_DIR}/sdl/lib/win64/SDL2main.lib)
    else()
        # MinGW/Clang: link directly against the DLL and define SDL_MAIN_HANDLED
        # (MSVC-format .lib files are incompatible with MinGW ld)
        target_link_libraries(sdl2 INTERFACE
            ${CMAKE_CURRENT_SOURCE_DIR}/sdl/lib/win64/SDL2.dll)
        target_compile_definitions(sdl2 INTERFACE SDL_MAIN_HANDLED)
    endif()
else()
    find_package(SDL2 REQUIRED)
    find_package(OpenGL REQUIRED)
    target_link_libraries(sdl2 INTERFACE SDL2::SDL2 OpenGL::GL)
endif()

# ---- Dear ImGui ----
add_library(imgui_base STATIC
    imgui/imgui.cpp
    imgui/imgui_demo.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_widgets.cpp
)
target_include_directories(imgui_base SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/imgui)

add_library(imgui_sdl STATIC
    imgui/imgui_impl_sdl.cpp
    imgui/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_sdl SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/imgui)
target_link_libraries(imgui_sdl PUBLIC imgui_base sdl2 glad)

# ---- ImPlot ----
add_library(implot STATIC
    implot/implot.cpp
    implot/implot_demo.cpp
)
target_include_directories(implot SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/implot)
target_link_libraries(implot PUBLIC imgui_base)
