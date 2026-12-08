cmake_minimum_required(VERSION 3.20)
project(probe_d3d11 CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/third_party/imgui)
add_executable(probe_d3d11 WIN32
    main.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)
target_include_directories(probe_d3d11 PRIVATE ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_compile_definitions(probe_d3d11 PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(probe_d3d11 PRIVATE d3d11 dxgi d3dcompiler dwmapi user32 gdi32 imm32)
if(MINGW)
  target_link_options(probe_d3d11 PRIVATE -static -static-libgcc -static-libstdc++)
endif()

add_executable(memprobe memprobe.cpp)
target_compile_definitions(memprobe PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MINGW)
  target_link_options(memprobe PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# In-process plugin and module diagnostics.
add_library(emptydll SHARED emptydll.cpp emptydll.def)
set_target_properties(emptydll PROPERTIES PREFIX "" OUTPUT_NAME "emptydll")
add_executable(pluginhost pluginhost.cpp)
add_executable(moduleprobe moduleprobe.cpp)
foreach(target IN ITEMS emptydll pluginhost moduleprobe)
  target_compile_definitions(${target} PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
  if(MINGW)
    target_link_options(${target} PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
endforeach()
if(MINGW)
  target_link_options(pluginhost PRIVATE -municode)
endif()
