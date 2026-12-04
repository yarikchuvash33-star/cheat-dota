cmake_minimum_required(VERSION 3.20)
project(umbrella_dota CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# --- nlohmann/json ---
FetchContent_Declare(json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3)
FetchContent_MakeAvailable(json)

# --- ImGui ---
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.4)
FetchContent_MakeAvailable(imgui)

# ==========================================
# 1. GSI Listener (консольное)
# ==========================================
add_executable(umbrella_gsi
    gsi/main.cpp)
target_include_directories(umbrella_gsi PRIVATE gsi)
target_link_libraries(umbrella_gsi PRIVATE nlohmann_json::nlohmann_json ws2_32)

# ==========================================
# 2. Menu Preview (ImGui)
# ==========================================
add_executable(umbrella_preview WIN32
    src/menu_preview.cpp
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp)
target_include_directories(umbrella_preview PRIVATE
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends)
target_link_libraries(umbrella_preview PRIVATE d3d11 dxgi)

# ==========================================
# 3. Launcher (Win32)
# ==========================================
add_executable(umbrella_launcher WIN32
    src/launcher.cpp)
target_link_libraries(umbrella_launcher PRIVATE ws2_32 shell32 gdi32 user32)
