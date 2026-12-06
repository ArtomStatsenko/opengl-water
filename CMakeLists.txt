cmake_minimum_required(VERSION 3.24)
project(OpenGLWater VERSION 1.0.1 LANGUAGES C)
if(APPLE)
    enable_language(OBJC)
endif()

include(FetchContent)
set(GLFW_BUILD_DOCS OFF)
set(GLFW_INSTALL OFF)
FetchContent_Declare(glfw
    URL https://codeload.github.com/glfw/glfw/tar.gz/7b6aead9fb88b3623e3b3725ebb42670cbe4c579
    URL_HASH SHA256=169d49096e339caabbc12e1762273c5cb9130a535a282ba46cf5c14ab6e55694
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(glfw)

find_package(libjpeg-turbo CONFIG QUIET)
if(TARGET libjpeg-turbo::jpeg-static)
    set(jpeg_target libjpeg-turbo::jpeg-static)
else()
    find_package(JPEG REQUIRED)
    set(jpeg_target JPEG::JPEG)
endif()

# Embed the small assets so the app can run from any directory.
file(GLOB shaders CONFIGURE_DEPENDS shaders/*)
file(GLOB images CONFIGURE_DEPENDS assets/*.jpg)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${shaders} ${images})
set(resources "")
foreach(path IN LISTS shaders images)
    get_filename_component(name "${path}" NAME)
    string(MAKE_C_IDENTIFIER "${name}" symbol)
    if(path MATCHES "\\.jpg$")
        file(READ "${path}" content HEX)
        string(REGEX REPLACE "(..)" "0x\\1," bytes "${content}")
        string(APPEND resources "static const unsigned char ${symbol}[] = {${bytes}};\n")
    else()
        file(READ "${path}" content)
        string(REPLACE "\"" "\\\"" content "${content}")
        string(REPLACE "\n" "\\n\"\n\"" content "${content}")
        string(APPEND resources "static const char ${symbol}[] = \"${content}\";\n")
    endif()
endforeach()
file(CONFIGURE OUTPUT resources.h CONTENT "@resources@" @ONLY)

add_executable(water MACOSX_BUNDLE main.c render.c mesh.c view_cube.c)
set_target_properties(water PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES
    MACOSX_BUNDLE_BUNDLE_NAME "OpenGL Water - View Cube" MACOSX_BUNDLE_GUI_IDENTIFIER "local.opengl-water.view-cube"
    MACOSX_BUNDLE_BUNDLE_VERSION "2" MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
if(APPLE)
    target_sources(water PRIVATE frame_pacing_mac.m)
    set_source_files_properties(frame_pacing_mac.m PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
    target_link_libraries(water PRIVATE "-framework QuartzCore")
    set(notices "${CMAKE_CURRENT_SOURCE_DIR}/README.md" "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
        "${glfw_SOURCE_DIR}/LICENSE.md")
    set_source_files_properties(${notices} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(water PRIVATE ${notices})
    set_property(TARGET water APPEND PROPERTY LINK_DEPENDS ${notices})
    add_custom_command(TARGET water POST_BUILD
        COMMAND /usr/bin/codesign --force --sign - "$<TARGET_BUNDLE_DIR:water>"
        VERBATIM)
endif()
target_include_directories(water PRIVATE "${glfw_SOURCE_DIR}/deps" "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(water PRIVATE GLFW_INCLUDE_NONE)
target_link_libraries(water PRIVATE glfw ${jpeg_target})
if(UNIX)
    target_link_libraries(water PRIVATE m)
endif()
if(NOT MSVC)
    target_compile_options(water PRIVATE -Wall -Wextra)
endif()

enable_testing()
add_test(NAME water-interaction-and-render COMMAND water --self-test)
set_tests_properties(water-interaction-and-render PROPERTIES TIMEOUT 30)

foreach(speed slow fast)
    add_test(NAME wake-appearance-${speed} COMMAND water --wake-test ${speed})
    set_tests_properties(wake-appearance-${speed} PROPERTIES TIMEOUT 30)
endforeach()
