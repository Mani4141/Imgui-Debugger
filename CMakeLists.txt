cmake_minimum_required(VERSION 3.5.0)
project(tictactoe VERSION 0.1.0 LANGUAGES C CXX)

# ----------------------------
# Platform detection
# ----------------------------
if(${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
    set(MACOS TRUE)
elseif(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
    set(LINUX TRUE)
elseif(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
    set(WINDOWS TRUE)
endif()

# ----------------------------
# Compiler flags / standard
# ----------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Helps VS Code C/C++ extension (IntelliSense) find includes
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/W4 /permissive-)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
    # Nice to have on Windows to avoid macro clashes
    add_definitions(-DNOMINMAX -DWIN32_LEAN_AND_MEAN)
elseif (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    if(LINUX OR WINDOWS)
        add_compile_options(-Wall -Wextra -Wno-unused-parameter -Wno-ignored-qualifiers)
    endif()
endif()

# ----------------------------
# Dependencies
# ----------------------------
if(MACOS)
    find_package(OpenGL REQUIRED)
    include_directories(${OPENGL_INCLUDE_DIR})
    find_package(glfw3 REQUIRED)
    include_directories(${GLFW_INCLUDE_DIRS})
elseif(LINUX)
    find_package(OpenGL REQUIRED)
    # If your distro requires pkg-config for glfw3, you can add it later.
endif()

include(CTest)
enable_testing()

# ----------------------------
# Backend / main source selection
# ----------------------------
if(MACOS)
    set(MAIN_FILE "main_macos.cpp")
    set(IMPL_FILE "imgui/imgui_impl_glfw.cpp")
    set(BCKD_FILE "imgui/imgui_impl_opengl3.cpp")
elseif(WINDOWS)
    set(MAIN_FILE "main_win32.cpp")
    set(IMPL_FILE "imgui/imgui_impl_win32.cpp")
    set(BCKD_FILE "imgui/imgui_impl_dx11.cpp")
else() # Linux -> GLFW + OpenGL3 backend
    set(MAIN_FILE "main_macos.cpp")
    set(IMPL_FILE "imgui/imgui_impl_glfw.cpp")
    set(BCKD_FILE "imgui/imgui_impl_opengl3.cpp")
endif()

# ----------------------------
# Executable and sources
# ----------------------------
add_executable(demo
    Application.cpp
    Logger.cpp
    LogPanel.cpp
    # ImGui core
    imgui/imgui.cpp
    imgui/imgui_demo.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp

    # ImGui platform/backends
    ${IMPL_FILE}
    ${BCKD_FILE}

    # Platform main
    ${MAIN_FILE}

    # Logging system

)

# Tell compiler/IntelliSense where to find headers (fixes "cannot open source file 'imgui.h'")
target_include_directories(demo PRIVATE
    ${CMAKE_SOURCE_DIR}         # for local headers like Logger.h / LogPanel.h / Application.h
    ${CMAKE_SOURCE_DIR}/imgui   # for imgui/imgui.h and backends
)

# ----------------------------
# Linking
# ----------------------------
if(MACOS OR LINUX)
    # If OpenGL::GL is defined by find_package(OpenGL), prefer that
    if (TARGET OpenGL::GL)
        target_link_libraries(demo PRIVATE OpenGL::GL glfw)
    else()
        target_link_libraries(demo PRIVATE ${OPENGL_gl_LIBRARY} glfw)
    endif()
elseif(WINDOWS)
    target_link_libraries(demo PRIVATE
        d3d11.lib
        d3dcompiler.lib
        dxgi.lib
        user32.lib
        gdi32.lib
        winmm.lib
        imm32      
        dwmapi
    )
endif()

# Older GCC/MinGW (pre-9) sometimes needs stdc++fs explicitly; safe no-op elsewhere
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    execute_process(COMMAND ${CMAKE_CXX_COMPILER} -dumpversion OUTPUT_VARIABLE GCC_VERSION)
    if (GCC_VERSION VERSION_LESS 9)
        target_link_libraries(demo PRIVATE stdc++fs)
    endif()
endif()

# ----------------------------
# Post-build: copy resources
# ----------------------------
add_custom_command(
  TARGET demo POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMAKE_SOURCE_DIR}/resources"
          "$<TARGET_FILE_DIR:demo>/resources"
  COMMENT "Copying resources to runtime output dir"
)

# ----------------------------
# Packaging (optional)
# ----------------------------
set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
include(CPack)
