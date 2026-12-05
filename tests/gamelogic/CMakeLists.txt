mu_add_test(
    NAME test_boid_steering
    SOURCES
        test_boid_steering.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_bird_landing
    SOURCES
        test_bird_landing.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_head_movement
    SOURCES
        test_head_movement.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_smooth_turning
    SOURCES
        test_smooth_turning.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_earthquake_falloff
    SOURCES
        test_earthquake_falloff.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_effect_draw
    SOURCES
        test_effect_draw.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_character_effects_phase
    SOURCES
        test_character_effects_phase.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
# The shipped looks, which the item looks that are data draw with (ShippedLooksScope.h).
target_compile_definitions(test_character_effects_phase PRIVATE MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data")

# The draw guard on the gameplay random sequences: no control socket code, so it builds and runs without the socket.
mu_add_test(
    NAME test_draw_random_guard
    SOURCES
        test_draw_random_guard.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(test_draw_random_guard PRIVATE MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data")

mu_add_test(
    NAME test_repeated_draws
    SOURCES
        test_repeated_draws.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_reference_frame_steps
    SOURCES
        test_reference_frame_steps.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_tornado_spin
    SOURCES
        test_tornado_spin.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_direction_turning
    SOURCES
        test_direction_turning.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_personal_shop_currency
    SOURCES
        test_personal_shop_currency.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_helper_attack_rotation
    SOURCES
        test_helper_attack_rotation.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS MuClient
)
if(WIN32 AND TARGET ClientLibrary)
    target_compile_definitions(test_helper_attack_rotation PRIVATE
        MU_TEST_COMBAT_AOT_TRANSPORT=1
        MU_BIN_DIR="${CMAKE_SOURCE_DIR}/src/bin"
    )
    target_link_libraries(test_helper_attack_rotation PRIVATE ws2_32)
    add_dependencies(test_helper_attack_rotation ClientLibrary)
    add_custom_command(TARGET test_helper_attack_rotation PRE_LINK
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_BINARY_DIR}/src/MUnique.Client.Library.dll"
            "$<TARGET_FILE_DIR:test_helper_attack_rotation>/MUnique.Client.Library.dll"
        COMMENT "Staging ClientLibrary beside the combat test"
        VERBATIM
    )
endif()

# Skill aiming (direction skills, auto-attack). Its own target, so the helper rotation's ClientLibrary staging and
# socket fixtures on Windows don't block it.
mu_add_test(
    NAME test_skill_aim
    SOURCES
        test_skill_aim.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS MuClient
)

# Which skill a Summoner curse cast draws its hand lights for (#1099).
mu_add_test(
    NAME test_summoner_cast_effects
    SOURCES
        test_summoner_cast_effects.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS MuClient
)

mu_add_test(
    NAME test_expired_rental_equipment
    SOURCES
        test_expired_rental_equipment.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_ancient_set_options
    SOURCES
        test_ancient_set_options.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_party_member_skill
    SOURCES
        test_party_member_skill.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_helper_actions
    SOURCES
        test_helper_actions.cpp
        test_skill_list_hotkeys.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS MuClient
)

mu_add_test(
    NAME test_character_realism
    SOURCES
        test_character_realism.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_received_attack_target
    SOURCES
        test_received_attack_target.cpp
        test_attack_target_effects.cpp
        ../monsters/MonsterModelRecorder.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS MuClient
)

target_compile_definitions(test_received_attack_target PRIVATE MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data")

mu_add_test(
    NAME test_player_target_rules
    SOURCES
        test_player_target_rules.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS MuClient
)

mu_add_test(
    NAME test_skill_hotkey_configuration
    SOURCES
        test_skill_hotkey_configuration.cpp
)

mu_add_test(
    NAME test_command_effects
    SOURCES
        test_command_effects.cpp
        ${CMAKE_SOURCE_DIR}/src/source/GameLogic/Character/CommandEffects.cpp
        ${CMAKE_SOURCE_DIR}/src/source/GameLogic/Social/GuildSize.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Data/GameData/ItemData/ItemPetStats.cpp
)

mu_add_test(
    NAME test_chat_box_configuration
    SOURCES
        test_chat_box_configuration.cpp
)

mu_add_test(
    NAME test_key_configuration_gate
    SOURCES
        test_key_configuration_gate.cpp
        ${CMAKE_SOURCE_DIR}/src/source/GameLogic/KeyConfiguration/KeyConfigurationGate.cpp
)

mu_add_test(
    NAME test_master_skill_base
    SOURCES
        test_master_skill_base.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_buff_strip_time
    SOURCES
        test_buff_strip_time.cpp
    LINK_LIBS
        MuClient
)
