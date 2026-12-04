mu_add_test(
    NAME test_particle_draw_order
    SOURCES
        test_particle_draw_order.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Effects/ParticleDrawOrder.cpp
)

# The shipped effect catalogue and the registry built from it, for test_effect_creation and test_effect_types.
mu_add_test_objects(NAME mu_test_effect_data SOURCES EffectTestData.cpp LINK_LIBS mu_test_main MuClient)
target_compile_definitions(mu_test_effect_data PRIVATE MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data")

# Creates effects through CreateEffect and records what changes: the effect
# recorder of the effect catalogue (D40). A binary of its own, because the
# recorder takes over the effect pools, the registry and the hero; the effect
# code needs the client globals of Winmain.cpp.
mu_add_test(
    NAME test_effect_creation
    SOURCES
        EffectRecorder.cpp
        PinnedWorld.cpp
        test_effect_creation.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
        mu_test_effect_data
)
target_compile_definitions(test_effect_creation PRIVATE
    MU_EFFECT_CREATION_BASELINE="${CMAKE_CURRENT_SOURCE_DIR}/baseline/EffectCreation.txt"
)

# Creates every particle type through CreateParticle and moves it through its
# lifetime with MoveParticles, recording each frame in the effect recorder's
# pinned world. A binary of its own, as test_effect_creation.
mu_add_test(
    NAME test_particle_lifetime
    SOURCES
        EffectRecorder.cpp
        PinnedWorld.cpp
        test_particle_lifetime.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
        mu_test_effect_data
)
target_compile_definitions(test_particle_lifetime PRIVATE
    MU_PARTICLE_LIFETIME_BASELINE="${CMAKE_CURRENT_SOURCE_DIR}/baseline/ParticleLifetime.txt"
)

# Phoenix Shot's move handlers (Render/Effects/Behaviors/PhoenixShotMoves.cpp) played over a cast: the blades let
# go, their flight at either frame rate, the strike.
mu_add_test(
    NAME test_phoenix_shot
    SOURCES
        test_phoenix_shot.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
        mu_test_effect_data
)

# Chain Drive's and Killing Blow's move handlers (Render/Effects/Behaviors/MoveHandlers.cpp) with a target in view
# and without one: the blows, the sounds and the sparks.
mu_add_test(
    NAME test_rage_skill_targets
    SOURCES
        test_rage_skill_targets.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
        mu_test_effect_data
)
