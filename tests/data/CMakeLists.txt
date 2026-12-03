mu_add_test(
    NAME test_item_database
    SOURCES
        test_color_folders.cpp
        test_item_check_targets.cpp
        test_item_code_references.cpp
        test_item_database.cpp
        test_item_description_placeholders.cpp
        test_item_edit_history.cpp
        test_item_ground_labels.cpp
        test_item_json.cpp
        test_item_option_file_change.cpp
        test_item_pet_stats.cpp
        test_item_preview_options.cpp
        test_item_references.cpp
        test_item_list_model.cpp
        test_item_model_json.cpp
        test_item_model_display_json.cpp
        test_item_model_glow_json.cpp
        test_item_model_material_json.cpp
        test_item_model_problems.cpp
        test_item_model_tool.cpp
        test_item_names.cpp
        test_item_option_links.cpp
        test_item_options_json.cpp
        test_item_stat_file_change.cpp
        test_item_stats_json.cpp
        test_item_users.cpp
        test_localized_string.cpp
    LINK_LIBS
        MuClient
)

# The old light mood file of the world maps (Data/Maps/LightMood.json), read to upgrade a format 1
# Look.json; look_v1 holds the last shipped pair.
mu_add_test(
    NAME light_mood_data_tests
    SOURCES
        test_light_mood_json.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(light_mood_data_tests PRIVATE
    MU_TEST_LOOK_V1_DIR="${CMAKE_CURRENT_SOURCE_DIR}/look_v1"
)

# The buffs (Data/Buffs/Buffs.json, buffs design): reader, writer, checks, the
# table and the game's buff info. The character window's buff bonuses read the
# hero, which needs the client globals of Winmain.cpp.
mu_add_test(
    NAME buff_data_tests
    SOURCES
        test_buffs.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(buff_data_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)

# The sounds of map objects (Data/Maps/ObjectSounds.json, maps design MP1),
# the Map Editor's Sounds tab and the warp list (Data/Maps/Warps.json) with the
# editor's Warp List window. The tab needs the client globals of Winmain.cpp.
mu_add_test(
    NAME map_data_tests
    SOURCES
        test_map_object_sounds.cpp
        test_map_sounds_tab.cpp
        test_warp_list_window.cpp
        test_warp_rules.cpp
        test_warps.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(map_data_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)

# The code's sounds and their files (Data/Audio/SoundFiles.json): reader,
# writer, the shipped file and LoadGameSound.
mu_add_test(
    NAME sound_data_tests
    SOURCES
        test_sound_files.cpp
        test_sound_events.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(sound_data_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)

# The editor's Sound Editor: its rows, changes, names, file picker and window.
# The window needs the client globals of Winmain.cpp.
mu_add_test(
    NAME sound_editor_tests
    SOURCES
        test_sound_editor.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(sound_editor_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)

# The editor's Sound Mixer: its rules, sources, heard list and window. The
# window needs the client globals of Winmain.cpp.
mu_add_test(
    NAME sound_mixer_tests
    SOURCES
        test_sound_mixer.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

# The server groups of the login screen (Data/Local/ServerList.json). The
# window test draws the editor's Server List window, which needs the client
# globals of Winmain.cpp.
mu_add_test(
    NAME server_list_data_tests
    SOURCES
        test_channel_name_builder.cpp
        test_load_bar.cpp
        test_server_list_edits.cpp
        test_server_list_json.cpp
        test_server_list_manager.cpp
        test_server_list_window.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(server_list_data_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)

# The monster list (Data/Monsters/Monsters.json), its table, the format of
# the original client's name files and the editor's monster tools. The table
# needs the client globals of Winmain.cpp.
mu_add_test(
    NAME monster_data_tests
    SOURCES
        test_data_check_areas.cpp
        test_data_checks_window.cpp
        test_issue_table.cpp
        test_legacy_monster_kind.cpp
        test_map_picker.cpp
        test_maps.cpp
        test_monster_attack_checks.cpp
        test_monster_attack_readers.cpp
        test_monster_attacks.cpp
        test_monster_browser_window.cpp
        test_monster_check_targets.cpp
        test_monster_code_references.cpp
        test_monster_data_edits.cpp
        test_monster_data_files.cpp
        test_monster_data_users.cpp
        test_monster_database.cpp
        test_monster_edit_history.cpp
        test_monster_grouped_edits.cpp
        test_monster_grouped_tools.cpp
        test_monster_item_references.cpp
        test_monster_json.cpp
        test_monster_list_model.cpp
        test_monster_looks_json.cpp
        test_monster_model_files.cpp
        test_monster_model_values.cpp
        test_monster_models_json.cpp
        test_monster_setup_json.cpp
        test_monster_sound_files.cpp
        test_monster_sounds_json.cpp
        test_monster_names.cpp
        test_monster_npc_name_files.cpp
        test_monster_tool_windows.cpp
        test_monster_translations_window.cpp
        test_names_grid.cpp
        test_npc_name_text.cpp
        test_transformation_ring.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(monster_data_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)
# GCC 13 reports a -Wstringop-overflow false positive in it with the precompiled header.
mu_allow_gcc13_stringop_overflow(monster_data_tests test_monster_npc_name_files.cpp)

# The look profile of the Enhanced rendering features (Data/Render/Look.json), its edit operations,
# the player's own tuning of it ([EnhancedTuning] of config.ini) and the Graphics Look window's
# undo history. look_v1 holds the last shipped pair of format 1 files, which the shipped file must
# match on every map.
mu_add_test(
    NAME look_profile_data_tests
    SOURCES
        test_look_edit_history.cpp
        test_look_profile_json.cpp
        test_look_profile_edits.cpp
        test_personal_tuning.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(look_profile_data_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
    MU_TEST_LOOK_V1_DIR="${CMAKE_CURRENT_SOURCE_DIR}/look_v1"
)

# A look value a feature registers (Data::Maps::RegisterLookValue): a binary of its own, so the value it registers
# does not change what the other look tests count.
mu_add_test(
    NAME look_value_registry_tests
    SOURCES
        test_look_value_registry.cpp
    LINK_LIBS
        MuClient
)

# The editor's Graphics Look window, drawn and clicked; it needs the client globals of Winmain.cpp.
if(ENABLE_EDITOR)
    mu_add_test(
        NAME graphics_look_window_tests
        SOURCES
            test_graphics_look_window.cpp
            ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
        LINK_LIBS
            MuClient
    )
endif()

# Reads the item and item model files shipped in src/bin/Data through the real
# loader. The loader pulls in client globals defined in Winmain.cpp, so it is
# linked here (same as test_audio_playback).
mu_add_test(
    NAME test_item_database_files
    SOURCES
        test_helper_pickup_filters.cpp
        test_colors_window.cpp
        test_command_hint.cpp
        test_critical_damage_rate.cpp
        test_style_editor.cpp
        test_dark_lord_pet_tooltip.cpp
        test_item_bytes.cpp
        test_item_database_files.cpp
        test_mu_helper_data.cpp
        test_item_descriptions.cpp
        test_item_exchange_file.cpp
        test_item_mesh_list.cpp
        test_item_model_files.cpp
        test_item_option_slots.cpp
        test_item_requirement_weights.cpp
        test_item_rules.cpp
        test_item_set_chrome.cpp
        test_item_stats.cpp
        test_item_tooltip_layouts.cpp
        test_item_sync_diff.cpp
        test_item_sync_server.cpp
        test_item_tooltip_text.cpp
        test_item_texts.cpp
        test_item_tooltips.cpp
        test_skill_buff_values.cpp
        test_item_value_formulas.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
        # Item Tooltip's tooltip row reads the line colors of the themes' tooltip documents with RmlUi.
        mu_test_rml_layout_fixture
        # The test's version 14 model is encrypted with Crypto++'s ciphers.
        MuDep::Cryptopp
)
target_compile_definitions(test_item_database_files PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
    MU_TEST_TOOLTIP_SNAPSHOT="${CMAKE_CURRENT_SOURCE_DIR}/item_tooltip_snapshot.txt"
    MU_TEST_CHAIN_TEXTS_BEFORE="${CMAKE_CURRENT_SOURCE_DIR}/item_chain_texts_before.json"
)

# The skill table (Data/Skills/Skills.json): its reader and writer, and the table as the game loads it against a
# baseline of every row.
# The loader pulls in client globals defined in Winmain.cpp.
mu_add_test(
    NAME skill_data_tests
    SOURCES
        test_skill_buffs.cpp
        test_skill_database.cpp
        test_skill_rows.cpp
        test_skills_json.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(skill_data_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
    MU_SKILL_ROWS_BASELINE="${CMAKE_CURRENT_SOURCE_DIR}/baseline/SkillRows.txt"
    MU_SKILL_BUFFS_BASELINE="${CMAKE_CURRENT_SOURCE_DIR}/baseline/SkillBuffs.txt"
)

# Animates the shipped player model the way the character pre-pass does, and
# reads the shipped player body parts and their textures through the game's
# loaders.
mu_add_test(
    NAME test_character_bones
    SOURCES
        test_character_bones.cpp
        test_character_realism_bones.cpp
        test_player_body_models.cpp
        ClientFolderScope.cpp
        PlayerTextureScope.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(test_character_bones PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)

# Drawing later (DeferredDraws) against drawing at once, for models posed from the shipped player files.
mu_add_test(
    NAME test_draw_parity
    SOURCES
        test_draw_parity.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(test_draw_parity PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)

# The effect catalogue (Data/Effects): the format, the compiled symbol lists
# and the shipped files. The registry check pulls in the effect code, which
# needs the client globals of Winmain.cpp. The effect browser test reads the
# switches of ZzzEffect.cpp and the conditions of MoveEffect's shared code
# (MU_TEST_SOURCE_DIR) and, in editor builds, checks the browser's model and
# the parts of its previews that need no frame.
mu_add_test(
    NAME test_effect_types
    SOURCES
        test_effect_types.cpp
        test_effect_browser.cpp
        test_effect_preview.cpp
        test_effect_world_preview.cpp
        test_effect_call_sites.cpp
        ${CMAKE_SOURCE_DIR}/tests/effects/EffectSourceCases.cpp
        ${CMAKE_SOURCE_DIR}/tests/effects/EffectSourceCondition.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
        mu_test_effect_data
)
target_compile_definitions(test_effect_types PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
    MU_TEST_SOURCE_DIR="${CMAKE_SOURCE_DIR}/src/source"
)
target_include_directories(test_effect_types PRIVATE ${CMAKE_SOURCE_DIR}/tests/effects)

# The effect registry before the effect catalogue is loaded: a binary of its
# own, so no other test has built the registry yet.
mu_add_test(
    NAME test_effect_registry_before_load
    SOURCES
        test_effect_registry_before_load.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

# The model files that replace a model's BMD (Data/Models/ModelFiles.json) and
# the developer overlay (MU_DATA_OVERLAY). The table the game reads at start
# (ReadModelFileTable) comes with the client globals of Winmain.cpp.
mu_add_test(
    NAME model_files_data_tests
    SOURCES
        test_model_files.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(model_files_data_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
    MU_TEST_ENUM_HEADER="${CMAKE_SOURCE_DIR}/src/source/Core/Globals/_enum.h"
)

mu_add_test(
    NAME player_model_selector_tests
    SOURCES test_player_model_selector.cpp
        ClientFolderScope.cpp
        UserConfigFile.cpp
        PlayerTextureScope.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS MuClient
)
target_compile_definitions(player_model_selector_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)

# Render styles as data (docs/item-data.md, "Render styles and effects"): the look file, the layers' drawing
# and the comparison of each moved look with its old code, on the item models of the test data.
mu_add_test(
    NAME render_style_tests
    SOURCES
        test_look_files.cpp
        test_look_checks.cpp
        test_look_effects.cpp
        test_look_drawing.cpp
        test_look_recorder.cpp
        test_bone_things_preview.cpp
        LookRecorder.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(render_style_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
    MU_RENDER_STYLE_BASELINE="${CMAKE_CURRENT_SOURCE_DIR}/baseline/RenderStyleDraws.txt"
    MU_SPAWN_BASELINE="${CMAKE_CURRENT_SOURCE_DIR}/baseline/ItemEffectSpawns.txt"
)

# Each case of the data tests once more, with the shipped client data read from a storage of the test's own and the
# working directory elsewhere (ClientDataScope), so a loader that goes around the content layer (Core/Content) fails
# here. The extra argument keeps this discovery's files apart from the first one's.
foreach(data_test IN ITEMS monster_data_tests skill_data_tests test_item_database_files)
    doctest_discover_tests(${data_test}
        TEST_PREFIX "content storage: "
        EXTRA_ARGS --no-version=true
        PROPERTIES
            ENVIRONMENT MU_TEST_CONTENT=storage
            TIMEOUT ${MU_TEST_CASE_TIMEOUT_SECONDS}
            RESOURCE_LOCK ${data_test}
            FAIL_REGULAR_EXPRESSION "${MU_TEST_RAN_NO_CASE}"
            SKIP_REGULAR_EXPRESSION "${MU_TEST_SKIPPED}")
endforeach()

# Every model file of the shipped data is one the model loader can read: a header-only file loads as nothing and logs
# an error on every load of its map.
add_test(NAME model_files_are_readable
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/check_model_files.py" "${CMAKE_SOURCE_DIR}/src/bin/Data")

# The camera zoom file (Data/Camera/PlayerZoom.json).
mu_add_test(
    NAME player_zoom_data_tests
    SOURCES
        test_player_zoom.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(player_zoom_data_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)
