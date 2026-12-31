cmake_minimum_required(VERSION 3.21)
project(spyro_port CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(PSXPORT_DIR "${CMAKE_SOURCE_DIR}/external/psxport" CACHE PATH
    "psxport framework source directory")
if(NOT EXISTS "${PSXPORT_DIR}/cmake/psxport.cmake")
  message(FATAL_ERROR
    "PSXPORT_DIR=${PSXPORT_DIR} has no cmake/psxport.cmake; resolve the psxport checkout")
endif()
find_package(Python3 REQUIRED COMPONENTS Interpreter)

# ONE LOCKED PYTHON ENVIRONMENT. Every maintainer tool and test below runs on the project's own
# `uv` environment, never on whatever interpreter is first in PATH. Two tests were failing with
# `ModuleNotFoundError: No module named 'capstone'` because `find_package(Python3)` resolved a
# user-level interpreter while the dependency lives in ./.venv -- and the fix is not to install
# anything globally, it is to run the tools on the environment that declares them.
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/.venv/bin/python3")
  message(FATAL_ERROR
          "no project Python environment at ${CMAKE_SOURCE_DIR}/.venv; create it with "
          "`uv sync --frozen` rather than installing tools into a system interpreter")
endif()
set(Python3_EXECUTABLE "${CMAKE_SOURCE_DIR}/.venv/bin/python3"
    CACHE FILEPATH "Project interpreter" FORCE)

find_package(ZLIB REQUIRED)
find_package(Threads REQUIRED)

add_subdirectory(${PSXPORT_DIR}/vendor/beetle-psx/deps/libchdr
                 ${CMAKE_BINARY_DIR}/libchdr_build EXCLUDE_FROM_ALL)
include(${PSXPORT_DIR}/cmake/psxport.cmake)

set(SPYRO_CATALOG_HEADER ${CMAKE_BINARY_DIR}/generated/spyro_title_catalog.generated.h)
add_custom_command(
  OUTPUT ${SPYRO_CATALOG_HEADER}
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/generate_title_catalog.py
          --output ${SPYRO_CATALOG_HEADER}
  DEPENDS
    ${CMAKE_SOURCE_DIR}/tools/generate_title_catalog.py
    ${CMAKE_SOURCE_DIR}/tools/title_identity.py
    ${CMAKE_SOURCE_DIR}/titles/spyro1/executable.json
    ${CMAKE_SOURCE_DIR}/titles/spyro2/executable.json
    ${CMAKE_SOURCE_DIR}/titles/spyro3/executable.json
    ${CMAKE_SOURCE_DIR}/titles/spyro3rev1/executable.json
  COMMENT "Generating executable identity catalog"
  VERBATIM)
add_custom_target(spyro_title_catalog DEPENDS ${SPYRO_CATALOG_HEADER})

# Spyro 3's Rev 1: the code of titles/spyro3 with that disc's addresses.
file(GLOB_RECURSE SPYRO3_FILES RELATIVE ${CMAKE_SOURCE_DIR}/titles/spyro3 CONFIGURE_DEPENDS
     ${CMAKE_SOURCE_DIR}/titles/spyro3/*.cpp ${CMAKE_SOURCE_DIR}/titles/spyro3/*.h)
set(SPYRO3REV1_GENERATED ${SPYRO3_FILES})
list(TRANSFORM SPYRO3REV1_GENERATED PREPEND ${CMAKE_BINARY_DIR}/generated/spyro3rev1/)
set(SPYRO3_INPUTS ${SPYRO3_FILES})
list(TRANSFORM SPYRO3_INPUTS PREPEND ${CMAKE_SOURCE_DIR}/titles/spyro3/)
add_custom_command(
  OUTPUT ${CMAKE_BINARY_DIR}/generated/spyro3rev1.stamp
  BYPRODUCTS ${SPYRO3REV1_GENERATED}
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/generate_revision.py
          --source ${CMAKE_SOURCE_DIR}/titles/spyro3
          --table ${CMAKE_SOURCE_DIR}/titles/spyro3rev1/revision.txt
          --name spyro3rev1 --output ${CMAKE_BINARY_DIR}/generated ${SPYRO3_FILES}
  COMMAND ${CMAKE_COMMAND} -E touch ${CMAKE_BINARY_DIR}/generated/spyro3rev1.stamp
  DEPENDS ${CMAKE_SOURCE_DIR}/tools/generate_revision.py
          ${CMAKE_SOURCE_DIR}/titles/spyro3rev1/revision.txt
          ${SPYRO3_INPUTS}
  COMMENT "Generating Spyro 3 Rev 1's code"
  VERBATIM)
add_custom_target(spyro3rev1_sources DEPENDS ${CMAKE_BINARY_DIR}/generated/spyro3rev1.stamp)
set(SPYRO3REV1_SOURCES ${SPYRO3REV1_GENERATED})
list(FILTER SPYRO3REV1_SOURCES INCLUDE REGEX "\\.cpp$")

set(SPYRO_RUNTIME_SOURCES
  game/core/archive_transfer.cpp
  game/core/boot_prefix_frame_driver.cpp
  game/core/boot_prefix_runtime.cpp
  game/core/draw_motion.cpp
  game/core/draw_section.cpp
  game/core/table_slide.cpp
  game/core/field_owner.cpp
  game/core/logo_hold.cpp
  game/core/counted_screen_skip.cpp
  game/core/follow_camera.cpp
  game/core/look_view.cpp
  game/core/frame_cut.cpp
  game/core/stick_camera.cpp
  game/core/guest_magnitude.cpp
  game/core/hud_slide.cpp
  game/core/sky_wave.cpp
  game/core/continue_row.cpp
  game/core/guest_text.cpp
  game/core/newest_slot.cpp
  game/core/single_card.cpp
  game/core/session.cpp
  game/core/debug/debug_menu.cpp
  game/core/debug/moby_teleport.cpp
  game/core/debug/portal_entry.cpp
  game/core/debug/warp.cpp
  game/core/runtime.cpp
  game/core/title_runtime_registry.cpp
  game/core/wad_wordmark.cpp
  game/ui/controls.cpp
  game/ui/game_options.cpp
  game/render/terrain/guest_camera_builder.cpp
  game/render/terrain/guest_depth_bins.cpp
  game/render/hud/ui_anchor.cpp
  titles/spyro1/core/frame/boot_sequence.cpp
  titles/spyro1/core/frame/skip_map.cpp
  titles/spyro1/core/frame/frame_draw.cpp
  titles/spyro1/core/frame/draw_section.cpp
  titles/spyro1/core/frame/exit_fade.cpp
  titles/spyro1/core/frame/draw_motion.cpp
  titles/spyro1/core/frame/texture_scroll.cpp
  titles/spyro1/core/frame/screen_fade.cpp
  titles/spyro1/core/frame/dragon_shrink.cpp
  titles/spyro1/core/frame/title_slide.cpp
  titles/spyro1/core/game_options.cpp
  titles/spyro1/core/frame/continue_menu.cpp
  titles/spyro1/core/frame/save_screens.cpp
  titles/spyro1/core/frame/title_menu_draw.cpp
  titles/spyro1/core/frame/title_sprites.cpp
  titles/spyro1/core/frame/draw_cuts.cpp
  titles/spyro1/core/frame/level_transition_update.cpp
  titles/spyro1/core/frame/frame_driver.cpp
  titles/spyro1/render/ordering_table.cpp
  titles/spyro1/render/light_aim.cpp
  titles/spyro1/render/terrain_casters.cpp
  titles/spyro1/core/frame/flyby_card.cpp
  game/render/packet_layers.cpp
  game/render/overlay_pair.cpp
  game/render/real_shadows.cpp
  game/render/engine_light_aim.cpp
  titles/spyro1/core/input/input_phase.cpp
  titles/spyro1/core/frame/transition_skip.cpp
  titles/spyro1/core/runtime/runtime.cpp
  titles/spyro1/core/debug/debug_menu.cpp
  titles/spyro1/core/debug/teleport.cpp
  titles/spyro1/core/execution/cd_queue.cpp
  titles/spyro1/core/execution/native_angle.cpp
  titles/spyro1/core/execution/native_gte.cpp
  titles/spyro1/core/execution/native_leaf.cpp
  titles/spyro1/core/execution/native_rand.cpp
  titles/spyro1/core/execution/native_util.cpp
  titles/spyro1/core/execution/native_vec.cpp
  titles/spyro1/core/debug/warp.cpp
  titles/spyro1/core/audio/native_sound_position.cpp
  titles/spyro1/core/audio/native_audio_key_state.cpp
  titles/spyro1/core/audio/spu_library.cpp
  titles/spyro1/core/camera/camera_input.cpp
  titles/spyro1/core/camera/native_camera.cpp
  titles/spyro1/core/moby/native_collision_shade.cpp
  titles/spyro1/core/player/native_cutscene.cpp
  titles/spyro1/core/frame/native_draw_setup.cpp
  titles/spyro1/core/effect/native_effect_state.cpp
  titles/spyro1/core/moby/native_environment_light.cpp
  titles/spyro1/core/input/native_gamepad.cpp
  titles/spyro1/render/glow_pools.cpp
  titles/spyro1/core/hud/native_hud_collectables.cpp
  titles/spyro1/core/moby/native_level_globals_table.cpp
  titles/spyro1/core/moby/native_moby_allocator.cpp
  titles/spyro1/core/moby/native_moby_collision.cpp
  titles/spyro1/core/execution/native_level_initialization.cpp
  titles/spyro1/core/moby/native_moby_animation.cpp
  titles/spyro1/core/audio/native_moby_sound.cpp
  titles/spyro1/core/moby/native_moby_lists.cpp
  titles/spyro1/core/moby/native_moby_transform.cpp
  titles/spyro1/core/effect/native_particle_alloc.cpp
  titles/spyro1/core/effect/particle_lives.cpp
  titles/spyro1/core/hud/native_pause_menu.cpp
  titles/spyro1/core/hud/native_pixel_fade.cpp
  titles/spyro1/render/hud_anchor.cpp
  titles/spyro1/core/player/native_player_animation.cpp
  titles/spyro1/core/player/native_player_physics.cpp
  titles/spyro1/core/execution/native_random_range.cpp
  titles/spyro1/core/moby/native_shaded_moby_queue.cpp
  titles/spyro1/core/moby/native_shared_models.cpp
  titles/spyro1/core/audio/native_spu_registers.cpp
  titles/spyro1/core/audio/native_spu_voice_pitch.cpp
  titles/spyro1/core/audio/native_spu_state.cpp
  titles/spyro1/core/audio/native_spu_callbacks.cpp
  titles/spyro1/core/audio/native_spu_voice_attributes.cpp
  titles/spyro1/core/audio/native_spu_key_status.cpp
  titles/spyro1/core/audio/native_spu_transfer_mode.cpp
  titles/spyro1/core/audio/native_spu_common_attr.cpp
  game/render/field/guest_moby_rotation.cpp
  game/render/field/moby_motion.cpp
  game/render/field/moby_record.cpp
  game/render/screen_overlays.cpp
  game/render/still_picture_margins.cpp
  game/render/field/effect_pools.cpp
  game/render/field/keyframe_blend.cpp
  game/render/field/guest_moby_visibility.cpp
  game/render/field/guest_moby_drawer.cpp
  game/render/field/roomiest_pool.cpp
  game/render/field/guest_moby_shadows.cpp
  game/render/field/guest_moby_deferred.cpp
  game/render/field/intro_card.cpp
  game/render/field/moby_pose.cpp
  game/render/field/guest_view_slope.cpp
  game/render/field/guest_sky_drawer.cpp
  game/render/field/spyro_drawer_depth.cpp
  game/render/terrain/engine_terrain_image.cpp
  game/render/terrain/guest_terrain_animation.cpp
  game/render/terrain/guest_terrain_classify.cpp
  game/render/terrain/guest_terrain_coarse.cpp
  game/render/terrain/guest_terrain_cull.cpp
  game/render/terrain/guest_terrain_detail.cpp
  game/render/terrain/guest_terrain_drawer.cpp
  game/render/terrain/guest_terrain_far.cpp
  game/render/terrain/guest_terrain_far_vertices.cpp
  game/render/terrain/guest_terrain_fine.cpp
  game/render/terrain/guest_terrain_fog.cpp
  game/render/terrain/lawn_placement.cpp
  game/render/terrain/near_sector.cpp
  game/render/terrain/terrain_vegetation.cpp
  game/render/terrain/vegetation_ground.cpp
  game/render/terrain/guest_terrain_grid.cpp
  game/render/terrain/guest_terrain_mesh.cpp
  game/render/terrain/guest_terrain_resplit.cpp
  game/render/terrain/guest_terrain_sphere.cpp
  game/render/terrain/guest_terrain_split.cpp
  game/render/terrain/guest_terrain_translucent.cpp
  titles/spyro1/render/actor_emitter.cpp
  titles/spyro1/render/actor_emitter_polygons.cpp
  titles/spyro1/render/actor_emitter_passes.cpp
  titles/spyro1/render/actor_emitter_vertices.cpp
  titles/spyro1/render/actor_list.cpp
  titles/spyro1/render/local_bins.cpp
  titles/spyro1/render/lit_actor_emitter.cpp
  titles/spyro1/render/paired_actor.cpp
  titles/spyro1/render/paired_actor_polygons.cpp
  titles/spyro1/render/paired_actor_vertices.cpp
  titles/spyro1/render/drop_shadow.cpp
  titles/spyro1/render/flame.cpp
  titles/spyro1/render/rescue_star.cpp
  titles/spyro1/render/moby_shadows.cpp
  titles/spyro1/render/glows.cpp
  titles/spyro1/render/particles.cpp
  titles/spyro1/render/pause_backdrop.cpp
  titles/spyro1/render/inventory_band.cpp
  titles/spyro1/render/portals.cpp
  titles/spyro1/render/sky.cpp
  titles/spyro1/render/sprite_queue.cpp
  titles/spyro1/render/drawn_records.cpp
  titles/spyro1/render/terrain_coarse.cpp
  titles/spyro1/render/terrain_detail.cpp
  titles/spyro1/render/terrain_far.cpp
  titles/spyro1/render/terrain_fine.cpp
  titles/spyro1/render/terrain_image.cpp
  titles/spyro1/render/terrain_sectors.cpp
  titles/spyro1/render/terrain_split.cpp
  titles/spyro2/core/debug_menu.cpp
  titles/spyro2/core/draw_section.cpp
  titles/spyro2/core/continue_menu.cpp
  titles/spyro2/core/game_options.cpp
  titles/spyro2/core/save_screens.cpp
  titles/spyro2/core/scene_sound.cpp
  titles/spyro2/core/title_menu_draw.cpp
  titles/spyro2/core/runtime.cpp
  titles/spyro2/core/warp.cpp
  titles/spyro2/render/hud_anchor.cpp
  titles/spyro2/core/title_state.cpp
  titles/spyro2/render/hud_element.cpp
  titles/spyro2/render/title_strings.cpp
  titles/spyro3/core/agent9_aim.cpp
  titles/spyro3/core/continue_menu.cpp
  titles/spyro3/core/game_options.cpp
  titles/spyro3/core/save_screens.cpp
  titles/spyro3/core/title_menu_draw.cpp
  titles/spyro3/core/draw_section.cpp
  titles/spyro3/core/loader_checksum.cpp
  titles/spyro3/core/runtime.cpp
  titles/spyro3/core/warp.cpp
  titles/spyro3/render/hud_anchor.cpp
  titles/spyro3/render/sprite_fonts.cpp
  titles/spyro3/core/title_state.cpp
  titles/spyro3/render/hud_slide.cpp)

add_library(spyro_runtime STATIC ${SPYRO_RUNTIME_SOURCES} ${SPYRO3REV1_SOURCES})
add_dependencies(spyro_runtime spyro_title_catalog spyro3rev1_sources)
# Includes name the owning directory: "core/runtime.h" under game/, "spyro1/render/sky.h" under titles/.
target_include_directories(spyro_runtime PUBLIC
  game
  titles
  ${CMAKE_BINARY_DIR}/generated)
target_link_libraries(spyro_runtime PUBLIC psxport)

# Each game's overlay menu: the document and layout they share, the game's look, and the fonts of psxport it uses.
function(spyro_menu_skin game title)
  cmake_parse_arguments(PARSE_ARGV 2 MENU "MAP;VOICES" "" "FONTS")
  set(menu ${CMAKE_SOURCE_DIR}/assets/menu)
  set(stage ${CMAKE_BINARY_DIR}/menu/${game})
  set(MENU_TITLE ${title})
  set(MENU_SOUND_HELP "Music and effects.")
  if(MENU_VOICES)
    set(MENU_SOUND_HELP "Music, effects and voices.")
    set(MENU_VOICES_ROW "<select-button adjust=\"title:voices\" help=\"Spoken lines.\"><key>Voices</key><value></value></select-button>")
  endif()
  if(MENU_MAP)
    set(MENU_MAP_ROW "<select-button adjust=\"title:level_map\" help=\"A small map of the level while you play.\"><key>Map</key><value></value></select-button>")
  endif()
  configure_file(${menu}/menu.rml.in ${stage}/menu.rml @ONLY)
  configure_file(${menu}/menu.rcss ${stage}/menu.rcss COPYONLY)
  file(GLOB look RELATIVE ${menu}/${game} CONFIGURE_DEPENDS ${menu}/${game}/*)
  foreach(file IN LISTS look)
    configure_file(${menu}/${game}/${file} ${stage}/${file} COPYONLY)
  endforeach()
  foreach(font IN LISTS MENU_FONTS)
    configure_file(${PSXPORT_DIR}/assets/rml/${font} ${stage}/${font} COPYONLY)
  endforeach()
  psxport_add_menu_skin(spyro_runtime NAME ${game} DIR ${stage})
endfunction()
spyro_menu_skin(spyro1 "Spyro the Dragon")
spyro_menu_skin(spyro2 "Spyro 2" VOICES MAP FONTS Sniglet-ExtraBold.ttf Sniglet-OFL.txt)
spyro_menu_skin(spyro3 "Spyro 3" VOICES FONTS Sniglet-ExtraBold.ttf Sniglet-OFL.txt)

psxport_add_product(spyro_port
  CATALOG spyro::createCatalog
  HEADER core/title_runtime_registry.h
  LIBRARIES spyro_runtime)
psxport_add_first_run_page(spyro_port DIR assets/first_run)
add_dependencies(spyro_port gen_gpu_shaders)
