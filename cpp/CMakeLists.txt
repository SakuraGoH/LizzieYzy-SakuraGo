cmake_minimum_required(VERSION 3.20)
project(LizzieYzyCpp VERSION 0.5.5 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

if(MSVC)
  add_compile_options(/utf-8 /W4 /permissive-)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# ---- core: rules / sgf / history (framework independent) ----
add_library(lizzie_core STATIC
  src/core/zobrist.cpp
  src/core/board.cpp
  src/core/rules.cpp
  src/core/scoring.cpp
    src/core/feidao_mode.cpp
  src/core/gib.cpp
  src/core/game_tree.cpp
  src/core/sgf.cpp
)
target_include_directories(lizzie_core PUBLIC src)
target_compile_features(lizzie_core PUBLIC cxx_std_20)

# ---- console test harness for the core ----
add_executable(gib_test tests/gib_test.cpp)
  target_link_libraries(gib_test PRIVATE lizzie_core)


add_executable(sgf_tree_test tests/sgf_tree_test.cpp)
  target_link_libraries(sgf_tree_test PRIVATE lizzie_core)


add_executable(game_tree_test tests/game_tree_test.cpp)
target_link_libraries(game_tree_test PRIVATE lizzie_core)

add_executable(lizzie_rules_test tests/rules_test.cpp)
target_link_libraries(lizzie_rules_test PRIVATE lizzie_core)

# ---- Qt layer: UI + engine ----
option(LIZZIE_WITH_QT "Build the Qt Widgets GUI" OFF)
if(LIZZIE_WITH_QT)
  find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network)

  add_library(lizzie_ui STATIC
    src/ui/theme.cpp
    src/ui/board_renderer.cpp
    src/ui/main_window.cpp
    src/ui/winrate_graph.cpp
    src/ui/engine_match_dialog.cpp
    src/ui/engine_manager_dialog.cpp
    src/ui/engine_pk_dialog.cpp
    src/ui/engine_parameters_dialog.cpp
    src/ui/theme_settings_dialog.cpp
    src/ui/sound.cpp
    src/ui/gtp_console_dialog.cpp
    src/ui/settings_dialog.cpp
    src/ui/analysis_batch_dialog.cpp
    src/ui/board_editor_dialog.cpp
    src/ui/first_use_dialog.cpp
    src/ui/independent_board_dialog.cpp
    src/ui/tsumego_dialog.cpp
    src/ui/game_browser_dialog.cpp
    src/ui/board_workspace_dialog.cpp
    src/ui/lang.cpp
    src/ui/readboard_dialog.cpp
    src/ui/fox_dialog.cpp
    src/ui/float_board.cpp
    src/ui/move_list.cpp
    src/ui/candidate_list.cpp
    src/ui/variation_tree.cpp
    src/app/app_config.cpp
    src/app/tsumego_progress.cpp
  )
  target_link_libraries(lizzie_ui PUBLIC lizzie_core lizzie_engine Qt6::Widgets)
  if(WIN32)
    target_link_libraries(lizzie_ui PRIVATE winmm)
  endif()

  add_library(lizzie_engine STATIC
    src/engine/gtp_engine.cpp
    src/engine/analysis.cpp
    src/engine/leelaz.cpp
    src/engine/engine_match.cpp
    src/engine/fox_protocol.cpp
    src/engine/fox_bridge.cpp
    src/engine/engine_pk.cpp
    src/engine/batch_analysis.cpp
    src/engine/readboard_client.cpp
  )
  target_link_libraries(lizzie_engine PUBLIC lizzie_core Qt6::Core Qt6::Network)

  add_executable(lizzie_qt src/app/main.cpp)
  target_link_libraries(lizzie_qt PRIVATE lizzie_ui lizzie_engine)
  target_compile_definitions(lizzie_ui PRIVATE LIZZIE_VERSION="${PROJECT_VERSION}")
  target_compile_definitions(lizzie_qt PRIVATE LIZZIE_VERSION="${PROJECT_VERSION}")

  add_executable(ui_smoke_test tests/ui_smoke_test.cpp)
  target_link_libraries(ui_smoke_test PRIVATE lizzie_ui)

  add_executable(match_engine_demo tests/match_engine_demo.cpp)
  target_link_libraries(match_engine_demo PRIVATE lizzie_engine)

  add_executable(batch_engine_demo tests/batch_engine_demo.cpp)
  target_link_libraries(batch_engine_demo PRIVATE lizzie_engine)

  add_executable(feidao_engine_demo tests/feidao_engine_demo.cpp)
  target_link_libraries(feidao_engine_demo PRIVATE lizzie_ui)

  add_executable(feidao_demo tests/feidao_demo.cpp)
  target_link_libraries(feidao_demo PRIVATE lizzie_ui)

  add_executable(feidao_test tests/feidao_test.cpp)
  target_link_libraries(feidao_test PRIVATE lizzie_core)

  add_executable(handicap_test tests/handicap_test.cpp)
  target_link_libraries(handicap_test PRIVATE lizzie_core)

  add_executable(coordinate_test tests/coordinate_test.cpp)
  target_link_libraries(coordinate_test PRIVATE lizzie_core Qt6::Core)

  add_executable(analysis_test tests/analysis_test.cpp)
  target_link_libraries(analysis_test PRIVATE lizzie_engine)

  add_executable(tsumego_progress_test tests/tsumego_progress_test.cpp)
  target_link_libraries(tsumego_progress_test PRIVATE lizzie_ui)

  add_executable(ui_teardown_test tests/ui_teardown_test.cpp)
  target_link_libraries(ui_teardown_test PRIVATE lizzie_ui)
  add_dependencies(ui_teardown_test fake_gtp_engine)

  add_executable(ui_fox_test tests/ui_fox_test.cpp)
  target_link_libraries(ui_fox_test PRIVATE lizzie_ui)
  add_dependencies(ui_fox_test fake_gtp_engine)

  add_executable(ui_engine_test tests/ui_engine_test.cpp)
  target_link_libraries(ui_engine_test PRIVATE lizzie_ui Qt6::Widgets)
  add_dependencies(ui_engine_test fake_gtp_engine)

  add_executable(ui_dialog_shots tests/ui_dialog_shots.cpp)
  target_link_libraries(ui_dialog_shots PRIVATE lizzie_ui)

  add_executable(ui_workspace_test tests/ui_workspace_test.cpp)
  target_link_libraries(ui_workspace_test PRIVATE lizzie_ui)
  add_dependencies(ui_workspace_test fake_gtp_engine)

  add_executable(ui_browser_test tests/ui_browser_test.cpp)
  target_link_libraries(ui_browser_test PRIVATE lizzie_ui)

  add_executable(ui_panels_test tests/ui_panels_test.cpp)
  target_link_libraries(ui_panels_test PRIVATE lizzie_ui)

  add_executable(theme_test tests/theme_test.cpp)
  target_link_libraries(theme_test PRIVATE lizzie_ui)

  add_executable(config_java_test tests/config_java_test.cpp)
  target_link_libraries(config_java_test PRIVATE lizzie_ui)

  add_executable(config_test tests/config_test.cpp)
  target_link_libraries(config_test PRIVATE lizzie_ui)

  add_executable(readboard_test tests/readboard_test.cpp)
  target_link_libraries(readboard_test PRIVATE lizzie_engine)

  add_executable(fox_test tests/fox_test.cpp)
  target_link_libraries(fox_test PRIVATE lizzie_engine)

  add_executable(engine_pk_test tests/engine_pk_test.cpp)
  target_link_libraries(engine_pk_test PRIVATE lizzie_engine)

  add_executable(engine_match_demo tests/engine_match_demo.cpp)
  target_link_libraries(engine_match_demo PRIVATE lizzie_engine)

  add_executable(ui_real_engine_demo tests/ui_real_engine_demo.cpp)
  target_link_libraries(ui_real_engine_demo PRIVATE lizzie_ui)

  add_executable(engine_options tests/engine_options.cpp)
  target_link_libraries(engine_options PRIVATE lizzie_engine)

  add_executable(engine_analyze tests/engine_analyze.cpp)
  target_link_libraries(engine_analyze PRIVATE lizzie_engine)

  add_executable(fake_gtp_engine tests/fake_gtp_engine.cpp)

  add_executable(gtp_engine_test tests/gtp_engine_test.cpp)
  target_link_libraries(gtp_engine_test PRIVATE lizzie_engine)
  add_dependencies(gtp_engine_test fake_gtp_engine)

  add_executable(leelaz_test tests/leelaz_test.cpp)
  target_link_libraries(leelaz_test PRIVATE lizzie_engine)
  add_dependencies(leelaz_test fake_gtp_engine)

  add_executable(engine_command tests/engine_command.cpp)
  target_link_libraries(engine_command PRIVATE lizzie_engine)

  add_executable(engine_smoke tests/engine_smoke.cpp)
  target_link_libraries(engine_smoke PRIVATE lizzie_engine)
endif()