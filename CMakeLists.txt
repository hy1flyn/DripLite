cmake_minimum_required(VERSION 3.20)
project(OpenDrip LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR "OpenDrip requires a Windows x64 toolchain")
endif()
enable_language(RC)
set(OPENDRIP_ATLAS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/resources/optional-fonts")
set(OPENDRIP_ATLAS_RC "${CMAKE_CURRENT_BINARY_DIR}/generated/original_font_atlas.rc")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/src/render/visual/original_font_atlas.rc.in"
    "${OPENDRIP_ATLAS_RC}" @ONLY)
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("
#if !defined(_M_X64) && !defined(__x86_64__)
#error x64 required
#endif
int main() { return 0; }
" OPENDRIP_WINDOWS_X64)
if(NOT OPENDRIP_WINDOWS_X64)
    message(FATAL_ERROR "OpenDrip requires a Windows x64 toolchain")
endif()

add_library(libdrip_lite SHARED
    src/bootstrap.cpp
    src/client.cpp
    src/control/pipe_server.cpp
    src/modules/visual/target_indicator.cpp
    src/modules/visual/bed_plates_layout.cpp
    src/modules/visual/bed_plates.cpp
    src/modules/visual/block_esp_palette.cpp
    src/modules/visual/block_esp_mesh.cpp
    src/modules/visual/block_esp_scan.cpp
    src/modules/visual/block_esp_section.cpp
    src/modules/utility/auto_item.cpp
    src/modules/utility/auto_item_buckets.cpp
    src/modules/utility/auto_item_hold.cpp
    src/modules/utility/auto_item_selection.cpp
    src/modules/combat/sprint_reset.cpp
    src/modules/visual/tracers_arrows.cpp
    src/modules/visual/tracers.cpp
    src/modules/combat/auto_clicker.cpp
    src/modules/combat/auto_clicker_cadence.cpp
    src/modules/combat/auto_clicker_phase_one.cpp
    src/modules/combat/auto_clicker_sampling.cpp
    src/modules/utility/chest_stealer_plan.cpp
    src/modules/utility/chest_stealer_transfer.cpp
    src/modules/utility/refill.cpp
    src/modules/utility/right_clicker.cpp
    src/modules/movement/bridge_assist.cpp
    src/modules/visual/chams_render.cpp
    src/modules/utility/macros.cpp
    src/modules/settings/options.cpp
    src/modules/movement/sprint.cpp
    src/modules/movement/strafe.cpp
    src/modules/movement/strafe_geometry.cpp
    src/modules/movement/timer.cpp
    src/modules/combat/hit_select.cpp
    src/modules/utility/fast_break_fast_place.cpp
    src/modules/utility/auto_soup.cpp
    src/modules/utility/auto_totem.cpp
    src/modules/combat/triggerbot.cpp
    src/modules/combat/triggerbot_selection.cpp
    src/modules/combat/reach_range.cpp
    src/modules/combat/reach_hit.cpp
    src/modules/combat/reach_history.cpp
    src/modules/combat/reach_history_layout.cpp
    src/modules/settings/options_brightness.cpp
    src/modules/visual/item_esp_boxes.cpp
    src/modules/visual/item_esp_labels.cpp
    src/modules/visual/item_esp.cpp
    src/modules/visual/hud_fps.cpp
    src/modules/visual/hud_font_metrics.cpp
    src/modules/visual/fireballs_warning.cpp
    src/modules/visual/hud_header.cpp
    src/modules/utility/refill_inventory_hint.cpp
    src/modules/visual/hud_list.cpp
    src/modules/visual/hud_list_sort.cpp
    src/modules/visual/hud_mask.cpp
    src/modules/visual/hud_module_list.cpp
    src/modules/visual/notifications.cpp
    src/modules/visual/notifications_queue.cpp
    src/modules/visual/chat_panel_composer.cpp
    src/modules/visual/chat_panel_outbox.cpp
    src/modules/visual/chat_panel_count.cpp
    src/modules/visual/chat_panel_records.cpp
    src/modules/visual/chat_panel_inbox.cpp
    src/modules/visual/chat_panel_wrap.cpp
    src/modules/visual/radar.cpp
    src/modules/settings/friends_roster.cpp
    src/modules/utility/anti_bot.cpp
    src/modules/visual/chat_unread.cpp
    src/modules/combat/velocity.cpp
    src/modules/utility/block_in.cpp
    src/modules/utility/block_in_actions.cpp
    src/modules/utility/block_in_interlock.cpp
    src/modules/utility/block_in_inventory.cpp
    src/modules/utility/block_in_targets.cpp
    src/modules/visual/player_esp_skeleton.cpp
    src/modules/visual/player_esp_boxes.cpp
    src/modules/visual/player_screen_equipment.cpp
    src/modules/visual/outlines.cpp
    src/modules/visual/name_tags.cpp
    src/modules/visual/name_tags_background.cpp
    src/modules/visual/name_tags_equipment.cpp
    src/modules/visual/name_tags_held_item.cpp
    src/modules/movement/fake_lag.cpp
    src/modules/combat/backtrack.cpp
    src/modules/combat/backtrack_selection.cpp
    src/modules/combat/lag_range.cpp
    src/modules/shared/scheduled_bindings.cpp
    src/modules/shared/scheduled_window_events.cpp
    src/modules/combat/aim_assist.cpp
    src/modules/visual/trajectories.cpp
    src/modules/visual/trajectories_color.cpp
    src/modules/visual/trajectories_replay.cpp
    src/modules/visual/freelook.cpp
    src/modules/visual/freelook_distance.cpp
    src/modules/visual/freelook_transform.cpp
    src/render/rectangles.cpp
    src/render/gl_blur_work.cpp
    src/render/world_box_gl.cpp
    src/render/world_depth_gl.cpp
    src/render/visual/player_esp_skeleton_gpu.cpp
    src/render/visual/item_esp_labels_gl.cpp
    src/render/visual/world_glyph_batch.cpp
    src/render/visual/hud_gl.cpp
    src/render/visual/hud_frame.cpp
    src/render/visual/fireballs_warning.cpp
    src/render/visual/bed_plates.cpp
    src/render/visual/chat_panel.cpp
    src/render/visual/radar.cpp
    src/render/visual/hud_overlay.cpp
    src/render/visual/trajectories_gl.cpp
    src/render/visual/target_indicator_gl.cpp
    src/jvm/visual/target_indicator_inputs.cpp
    src/jvm/visual/bed_plates_world.cpp
    src/jvm/visual/block_esp_world.cpp
    src/jvm/utility/auto_item_inputs.cpp
    src/jvm/utility/auto_item_bucket_inputs.cpp
    src/jvm/utility/auto_item_hold_inputs.cpp
    src/jvm/utility/auto_item_selection_inputs.cpp
    src/jvm/combat/sprint_reset_inputs.cpp
    src/jvm/combat/sprint_reset_target.cpp
    src/jvm/movement/bridge_assist_inputs.cpp
    src/jvm/settings/options_inputs.cpp
    src/jvm/visual/chams_inputs.cpp
    src/jvm/utility/macros_inputs.cpp
    src/jvm/movement/sprint_inputs.cpp
    src/jvm/movement/strafe_inputs.cpp
    src/jvm/movement/timer_inputs.cpp
    src/jvm/combat/hit_select_inputs.cpp
    src/jvm/combat/auto_clicker_inputs.cpp
    src/jvm/container_menu.cpp
    src/jvm/container_input_queue.cpp
    src/jvm/utility/chest_stealer_item_inputs.cpp
    src/jvm/utility/chest_stealer_transfer_inputs.cpp
    src/jvm/utility/refill_inputs.cpp
    src/jvm/utility/right_clicker_inputs.cpp
    src/jvm/nearest_player.cpp
    src/jvm/utility/fast_break_fast_place_inputs.cpp
    src/jvm/utility/auto_soup_inputs.cpp
    src/jvm/utility/auto_totem_inputs.cpp
    src/jvm/visual/item_esp_inputs.cpp
    src/jvm/combat/triggerbot_inputs.cpp
    src/jvm/combat/triggerbot_timing.cpp
    src/jvm/utility/refill_inventory.cpp
    src/jvm/splash_effects.cpp
    src/jvm/visual/fireballs_camera.cpp
    src/jvm/visual/fireballs_entities.cpp
    src/jvm/combat/reach_history_inputs.cpp
    src/jvm/combat/reach_hit_inputs.cpp
    src/jvm/visual/radar.cpp
    src/jvm/visual/radar_colors.cpp
    src/jvm/settings/friends_target.cpp
    src/jvm/utility/anti_bot.cpp
    src/jvm/runtime.cpp
    src/jvm/nio_socket_source.cpp
    src/jvm/minecraft.cpp
    src/jvm/player_inventory.cpp
    src/jvm/visual/tracers_inputs.cpp
    src/jvm/native_read_dispatch.cpp
    src/jvm/nio_thread_filter.cpp
    src/jvm/combat/backtrack_inputs.cpp
    src/jvm/native_write_queue.cpp
    src/jvm/combat/lag_range_inputs.cpp
    src/jvm/combat/velocity_inputs.cpp
    src/jvm/mouse_controls.cpp
    src/jvm/utility/block_in_host.cpp
    src/jvm/utility/block_in_keys.cpp
    src/jvm/utility/block_in_runtime.cpp
    src/jvm/visual/chat_panel_clipboard.cpp
    src/jvm/visual/chat_panel_cursor.cpp
    src/jvm/visual/chat_panel_window.cpp
    src/jvm/visual/player_esp_skeleton_inputs.cpp
    src/jvm/visual/name_tags_inputs.cpp
    src/jvm/visual/name_tags_armor_inputs.cpp
    src/jvm/visual/name_tags_held_inputs.cpp
    src/jvm/enchantment_level.cpp
    src/jvm/visual/name_tags_legacy_font.cpp
    src/jvm/movement/fake_lag_inputs.cpp
    src/jvm/combat/aim_assist_inputs.cpp
    src/jvm/visual/trajectories_collision.cpp
    src/jvm/visual/trajectories_inputs.cpp
    src/jvm/visual/freelook_inputs.cpp
)
set_target_properties(libdrip_lite PROPERTIES PREFIX "")
add_library(opendrip_atlas_resource OBJECT "${OPENDRIP_ATLAS_RC}")
target_sources(libdrip_lite PRIVATE $<TARGET_OBJECTS:opendrip_atlas_resource>)
target_include_directories(libdrip_lite PUBLIC include)
target_compile_definitions(libdrip_lite PRIVATE OPENDRIP_EXPORTS)
find_package(JNI REQUIRED)
target_include_directories(libdrip_lite PRIVATE ${JNI_INCLUDE_DIRS})
target_link_libraries(libdrip_lite PRIVATE opengl32 gdi32 user32)

function(opendrip_compile_options target)
    target_compile_features(${target} PRIVATE cxx_std_17)
    set_target_properties(${target} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /fp:strict /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror
            -fno-fast-math -ffp-contract=off)
        if(MINGW)
            target_link_options(${target} PRIVATE -static)
        endif()
    endif()
endfunction()

add_library(opendrip_host_mapping OBJECT
    src/jvm/host_mapping.cpp
    src/jvm/host_mapping_data.cpp)
target_include_directories(opendrip_host_mapping PRIVATE include src ${JNI_INCLUDE_DIRS})
opendrip_compile_options(opendrip_host_mapping)
target_sources(libdrip_lite PRIVATE $<TARGET_OBJECTS:opendrip_host_mapping>)

opendrip_compile_options(libdrip_lite)

set(opendrip_control_html "${CMAKE_CURRENT_SOURCE_DIR}/web/control/index.html")
set(opendrip_control_adapter "${CMAKE_CURRENT_SOURCE_DIR}/web/control/official-adapter.js")
set(opendrip_control_i18n "${CMAKE_CURRENT_SOURCE_DIR}/web/control/i18n.js")
set(opendrip_control_template "${CMAKE_CURRENT_SOURCE_DIR}/src/control/ui_embedded.hpp.in")
set(opendrip_control_embed "${CMAKE_CURRENT_SOURCE_DIR}/src/control/embed_ui.cmake")
set(opendrip_control_header "${CMAKE_CURRENT_BINARY_DIR}/generated/ui_embedded.hpp")
add_custom_command(
    OUTPUT "${opendrip_control_header}"
    COMMAND "${CMAKE_COMMAND}" "-DHTML=${opendrip_control_html}" "-DADAPTER=${opendrip_control_adapter}"
        "-DI18N=${opendrip_control_i18n}"
        "-DTEMPLATE=${opendrip_control_template}" "-DOUTPUT=${opendrip_control_header}"
        -P "${opendrip_control_embed}"
    DEPENDS "${opendrip_control_html}" "${opendrip_control_adapter}" "${opendrip_control_i18n}" "${opendrip_control_template}" "${opendrip_control_embed}"
    VERBATIM
)
add_executable(opendrip_injector src/control/injector.cpp src/control/injector_console.cpp
    src/control/console.cpp "${opendrip_control_header}")
set_target_properties(opendrip_injector PROPERTIES OUTPUT_NAME "Drip")
target_include_directories(opendrip_injector PRIVATE include ${JNI_INCLUDE_DIRS} "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(opendrip_injector PRIVATE shell32 user32 ws2_32)
opendrip_compile_options(opendrip_injector)

# Embed the client DLL (libdrip_lite.dll) as RCDATA resource 200 in the injector EXE.
# The DLL is gzip-compressed at build time (level 9) by opendrip_gzip; the injector
# inflates it in memory and writes it to %TEMP%\opendrip at run time, so the exe
# ships as a single self-contained file and stays small.
# Bundle and statically compile zlib so the final exe has no zlib1__.dll dependency.
set(OPENDRIP_ZLIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/zlib")
add_library(opendrip_zlib STATIC
    "${OPENDRIP_ZLIB_DIR}/adler32.c"
    "${OPENDRIP_ZLIB_DIR}/compress.c"
    "${OPENDRIP_ZLIB_DIR}/crc32.c"
    "${OPENDRIP_ZLIB_DIR}/deflate.c"
    "${OPENDRIP_ZLIB_DIR}/gzclose.c"
    "${OPENDRIP_ZLIB_DIR}/gzlib.c"
    "${OPENDRIP_ZLIB_DIR}/gzread.c"
    "${OPENDRIP_ZLIB_DIR}/gzwrite.c"
    "${OPENDRIP_ZLIB_DIR}/infback.c"
    "${OPENDRIP_ZLIB_DIR}/inffast.c"
    "${OPENDRIP_ZLIB_DIR}/inflate.c"
    "${OPENDRIP_ZLIB_DIR}/inftrees.c"
    "${OPENDRIP_ZLIB_DIR}/trees.c"
    "${OPENDRIP_ZLIB_DIR}/uncompr.c"
    "${OPENDRIP_ZLIB_DIR}/zutil.c"
)
target_include_directories(opendrip_zlib PUBLIC "${OPENDRIP_ZLIB_DIR}")
add_executable(opendrip_gzip "${CMAKE_CURRENT_SOURCE_DIR}/src/control/gzip_file.cpp")
target_link_libraries(opendrip_gzip PRIVATE opendrip_zlib)
if(MINGW)
    target_link_options(opendrip_gzip PRIVATE -static)
endif()
set(OPENDRIP_DLL_GZ "${CMAKE_CURRENT_BINARY_DIR}/generated/libdrip_lite.dll.gz")
add_custom_command(
    OUTPUT "${OPENDRIP_DLL_GZ}"
    COMMAND $<TARGET_FILE:opendrip_gzip> "$<TARGET_FILE:libdrip_lite>" "${OPENDRIP_DLL_GZ}" 9
    DEPENDS opendrip_gzip $<TARGET_FILE:libdrip_lite>
    VERBATIM
)
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/src/control/injector.rc.in"
               "${CMAKE_CURRENT_BINARY_DIR}/generated/injector.rc" @ONLY)
set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/generated/injector.rc"
                            PROPERTIES LANGUAGE RC
                                       OBJECT_DEPENDS "${OPENDRIP_DLL_GZ}")
# The RC object lives in its own object library so windres does not inherit the
# C++ include directories (JNI paths with spaces break its preprocessor).
add_library(opendrip_embed_resource OBJECT "${CMAKE_CURRENT_BINARY_DIR}/generated/injector.rc")
add_dependencies(opendrip_embed_resource libdrip_lite)
target_sources(opendrip_injector PRIVATE $<TARGET_OBJECTS:opendrip_embed_resource>)
target_link_libraries(opendrip_injector PRIVATE opendrip_embed_resource opendrip_zlib)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(opendrip_release_resource "${CMAKE_CURRENT_BINARY_DIR}/generated/release_build.rc")
    add_custom_target(opendrip_release_stamp
        BYPRODUCTS "${opendrip_release_resource}"
        COMMAND "${CMAKE_COMMAND}" "-DOUTPUT=${opendrip_release_resource}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/src/control/release_stamp.cmake"
        VERBATIM
    )
    add_library(opendrip_release_resource OBJECT "${opendrip_release_resource}")
    add_dependencies(opendrip_release_resource opendrip_release_stamp)
    target_sources(opendrip_injector PRIVATE $<TARGET_OBJECTS:opendrip_release_resource>)
    target_sources(libdrip_lite PRIVATE $<TARGET_OBJECTS:opendrip_release_resource>)
endif()
