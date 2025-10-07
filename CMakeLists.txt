cmake_minimum_required(VERSION 3.10)
project(HUDYocto LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Inclui diretórios de cabeçalhos
include_directories(
    /opt/tdx-xwayland/7.3.0/sysroots/armv8a-tdx-linux/usr/include/gstreamer-1.0
    /opt/tdx-xwayland/7.3.0/sysroots/armv8a-tdx-linux/usr/lib/gstreamer-1.0/include
)
# include_directories(${CMAKE_SOURCE_DIR}/HUD)

# Busca todos os arquivos .cpp nas subpastas
file(GLOB SOURCES
    "${CMAKE_SOURCE_DIR}/main.cpp"
    "${CMAKE_SOURCE_DIR}/v4l2/*.cpp"
    "${CMAKE_SOURCE_DIR}/gstreamer/*.cpp"
    "${CMAKE_SOURCE_DIR}/HUD/*.cpp"
    "${CMAKE_SOURCE_DIR}/python_connection/*.cpp"
)

set(SHADERS
    hud_vertex
    hud_fragment
    tex_vertex
    tex_fragment
    yaw_vertex
    yaw_fragment
    pitch_vertex
    pitch_fragment
    compositor_vertex
    compositor_fragment
    generic_vertex
    generic_fragment
)

set(SHADER_HEADERS "")
foreach(SHADER ${SHADERS})
    set(GLSL_FILE ${CMAKE_CURRENT_SOURCE_DIR}/HUD/shaders_glsl/${SHADER}.glsl)
    set(HEADER_FILE ${CMAKE_CURRENT_SOURCE_DIR}/HUD/shaders/${SHADER}.h)
    add_custom_command(
        OUTPUT ${HEADER_FILE}
        COMMAND xxd -i -n ${SHADER} ${GLSL_FILE} > ${HEADER_FILE}
        DEPENDS ${GLSL_FILE}
        COMMENT "Gerando ${SHADER}.h a partir de ${SHADER}.glsl"
    )
    list(APPEND SHADER_HEADERS ${HEADER_FILE})
endforeach()

add_custom_target(generate_shader_headers ALL DEPENDS ${SHADER_HEADERS})

add_executable(main ${SOURCES})

# Linka com as bibliotecas do GStreamer
find_package(PkgConfig REQUIRED)
pkg_check_modules(GST REQUIRED gstreamer-1.0 gstreamer-app-1.0)
pkg_check_modules(GST_ALLOCATORS REQUIRED gstreamer-allocators-1.0)

target_include_directories(main PRIVATE ${GST_INCLUDE_DIRS} ${GST_ALLOCATORS_INCLUDE_DIRS})
target_link_libraries(main ${GST_LIBRARIES} ${GST_ALLOCATORS_LIBRARIES} GLESv2 EGL gbm)



