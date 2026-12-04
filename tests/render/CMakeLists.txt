mu_add_test(
    NAME bitmap_gpu_resources_tests
    SOURCES
        test_bitmap_gpu_resources.cpp
    LINK_LIBS mu_test_bitmap_gpu_resources
)

# A standalone executable permits CTest's real skip return code when not opted in.
# The GPU regression still links the same production owner and SDL dependency as
# bitmap_gpu_resources_tests; unlike doctest discovery it runs as one timed case.
add_executable(bitmap_gpu_upload_integration test_bitmap_gpu_upload_integration.cpp)
target_include_directories(bitmap_gpu_upload_integration PRIVATE ${CMAKE_SOURCE_DIR}/src/source)
target_link_libraries(bitmap_gpu_upload_integration PRIVATE mu_test_bitmap_gpu_resources)
add_test(NAME bitmap_gpu_upload_integration COMMAND bitmap_gpu_upload_integration)
set_tests_properties(bitmap_gpu_upload_integration PROPERTIES LABELS gpu SKIP_RETURN_CODE 77 TIMEOUT 180)

mu_add_test(
    NAME frame_pixel_readback_tests
    SOURCES
        test_frame_pixel_readback.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/DiagnosticFrameCaptureSchedule.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/DiagnosticFrameCaptureWriter.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/FramePixelReadback.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/SdlGpuPixelFormat.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Scenes/ScreenshotCaptureState.cpp
    LINK_LIBS
        SDL3::SDL3
)

mu_add_test(
    NAME reorderable_draw_runs_tests
    SOURCES
        test_reorderable_draw_runs.cpp
)

mu_add_test(
    NAME camera_view_tests
    SOURCES
        test_camera_view.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME skinned_bone_palette_tests
    SOURCES
        test_skinned_bone_palette.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME overlay2d_recorder_tests
    SOURCES
        test_overlay2d_recorder.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/Overlay2DRecorder.cpp
)

mu_add_test(
    NAME quad_topology_tests
    SOURCES
        test_quad_topology.cpp
)

mu_add_test(
    NAME sdl_gpu_depth_state_tests
    SOURCES
        test_sdl_gpu_depth_state.cpp
    LINK_LIBS
        SDL3::SDL3
)

mu_add_test(
    NAME mip_chain_tests
    SOURCES
        test_mip_chain.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Textures/MipChain.cpp
)

mu_add_test(
    NAME texture_filtering_tests
    SOURCES
        test_texture_filtering.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Textures/TextureFiltering.cpp
    LINK_LIBS
        mu_test_asset_path
)

mu_add_test(
    NAME sun_shadow_map_tests
    SOURCES
        test_sun_shadow_map.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME shadow_pass_selection_tests
    SOURCES
        test_shadow_pass_selection.cpp
)

mu_add_test(
    NAME antialiasing_tests
    SOURCES
        test_antialiasing.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/Antialiasing.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Core/Text/NumberParse.cpp
)

mu_add_test(
    NAME post_processing_tests
    SOURCES
        test_post_processing.cpp
        test_color_grading_table.cpp
        test_edge_smoothing.cpp
        test_render_scale.cpp
        test_frame_extension.cpp
        test_frame_description.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/PostProcessing/BloomSource.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/FrameExtension.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/FrameDescription.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/PostProcessing/EdgeSmoothing.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/PostProcessing/RenderScale.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Core/Text/NumberParse.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/PostProcessing/ColorGradingTable.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/PostProcessing/SceneBoundary.cpp
    LINK_LIBS SDL3::SDL3 mu_test_content mu_test_path_resolve
)

mu_add_test(
    NAME sdl_gpu_replay_state_tests
    SOURCES
        test_sdl_gpu_replay_state.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/SdlGpuReplayState.cpp
    LINK_LIBS SDL3::SDL3
)

mu_add_test(
    NAME range_allocator_tests
    SOURCES
        test_range_allocator.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/RangeAllocator.cpp
)

mu_add_test(
    NAME terrain_height_grid_tests
    SOURCES
        test_terrain_height_grid.cpp
)

# The decryption of version 14 BMD models, round-tripped against an encryption built the way the files are.
mu_add_test(
    NAME bmd_modulus_cipher_tests
    SOURCES
        test_bmd_modulus_cipher.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Models/BmdModulusCipher.cpp
    LINK_LIBS
        MuDep::Cryptopp
)

# The formats of a world's terrain files (Render/Terrain/TerrainFileFormat): the classic and the later seasons'
# .map/.att cipher, object record sizes by version, 24-bit height maps by size, light bitmaps.
mu_add_test(
    NAME terrain_file_format_tests
    SOURCES
        test_terrain_file_format.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Terrain/TerrainFileFormat.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Models/BmdModulusCipher.cpp
    LINK_LIBS
        MuDep::Cryptopp
)

# The OZT reader of CGlobalBitmap::OpenTga, without the renderer, and the holes it finds in a texture's alpha.
# It also reads the OZT files shipped in src/bin/Data.
mu_add_test(
    NAME ozt_file_tests
    SOURCES
        test_alpha_test_holes.cpp
        test_ozt_file.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Textures/AlphaTestHoles.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Textures/OztFile.cpp
)
target_compile_definitions(ozt_file_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)

# The marker of upscaled art that CGlobalBitmap reads from OZJ and OZT files.
mu_add_test(
    NAME upscale_marker_tests
    SOURCES
        test_upscale_marker.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Textures/UpscaleMarker.cpp
)

# The texture packs whose files CGlobalBitmap reads before those in Data.
mu_add_test(
    NAME texture_pack_tests
    SOURCES
        test_texture_pack.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Textures/TexturePack.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Textures/TexturePackFiles.cpp
    LINK_LIBS
        mu_test_asset_path
        mu_test_content
        mu_test_path_resolve
)

mu_add_test(
    NAME sdl_gpu_validation_tests
    SOURCES
        test_sdl_gpu_validation.cpp
)

# The shipped shader formats and the device's creation properties; the test brings its own target adapter.
mu_add_test(
    NAME gpu_shader_formats_tests
    SOURCES
        test_gpu_shader_formats.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/GpuDevice.cpp
    LINK_LIBS
        SDL3::SDL3
)

mu_add_test(
    NAME gpu_skinning_path_tests
    SOURCES
        test_gpu_skinning_path.cpp
)

# The playback rule: the plan per case, and BMD::Animation against MU's pose
# code on a synthetic skeleton. BMD::Animation comes with the client globals
# of Winmain.cpp.
mu_add_test(
    NAME animation_sampling_tests
    SOURCES
        test_animation_sampling.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Models/AnimationSampling.cpp
)

mu_add_test(
    NAME animation_playback_rule_tests
    SOURCES
        test_animation_playback_rule.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

# Monster models read from glTF binaries (Render/Models/Gltf): the Elite Yeti,
# Bull Fighter and Bali exported from their BMDs (data/Monster{14,01,33}.glb)
# against the BMDs themselves.
mu_add_test(
    NAME glb_model_tests
    SOURCES
        test_glb_model.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)
target_compile_definitions(glb_model_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
    MU_TEST_GLB_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)

# BMD::RenderMesh -> the model drawer seam; BMD needs the client globals of Winmain.cpp.
mu_add_test(
    NAME model_draw_tests
    SOURCES
        test_model_draw.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME dynamic_lights_tests
    SOURCES
        test_dynamic_lights.cpp
        test_dynamic_light_history.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Lighting/DynamicLightHistory.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Lighting/DynamicLightList.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Lighting/DynamicLightSelection.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Lighting/WorldDynamicLights.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Lighting/LightShadowCasters.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Terrain/TerrainLightGrid.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/SceneLighting.cpp
)

mu_add_test(
    NAME sun_shadow_tests
    SOURCES
        test_sun_shadow.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Lighting/SunShadow.cpp
    LINK_LIBS glm::glm
)
target_compile_definitions(sun_shadow_tests PRIVATE GLM_FORCE_DEPTH_ZERO_TO_ONE)

mu_add_test(
    NAME ui_model_atlas_tests
    SOURCES
        test_ui_model_atlas_layout.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/UiModelAtlasLayout.cpp
    LINK_LIBS glm::glm
)

mu_add_test(
    NAME final_scene_lighting_tests
    SOURCES
        test_final_scene_lighting.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Lighting/FinalSceneLighting.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Lighting/SunShadow.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/SceneLighting.cpp
    LINK_LIBS glm::glm
)
target_compile_definitions(final_scene_lighting_tests PRIVATE GLM_FORCE_DEPTH_ZERO_TO_ONE)

mu_add_test(
    NAME single_sample_twins_tests
    SOURCES test_single_sample_twins.cpp
)

mu_add_test(
    NAME scene_lighting_tests
    SOURCES
        test_scene_lighting.cpp
        test_world_pipeline_set.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/SceneLighting.cpp
)

mu_add_test(
    NAME light_mood_scales_tests
    SOURCES
        test_light_mood_scales.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Lighting/LightMoodScales.cpp
)

# The look profile's parameters: built-in values, CPU mirrors, range ends and uniform packing.
mu_add_test(
    NAME look_profile_tests
    SOURCES
        test_look_profile.cpp
        test_look_tuning.cpp
        test_look_preset.cpp
        test_tuning_controls.cpp
        test_tuning_session.cpp
        test_look_layers.cpp
        test_graphics_quality.cpp
        test_player_style.cpp
    LINK_LIBS
        MuClient
)
# The player tuning tests copy the shipped look file to check it stays untouched, and read
# the sources for the one place that applies a pending light mood strength.
target_compile_definitions(look_profile_tests PRIVATE
    MU_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/src/bin/Data"
)
# GCC 13 reports a -Wstringop-overflow false positive in it with the precompiled header.
mu_allow_gcc13_stringop_overflow(look_profile_tests test_look_tuning.cpp)

# The light mood against the real terrain light buffers; they come with the
# client globals of Winmain.cpp.
mu_add_test(
    NAME light_mood_terrain_tests
    SOURCES
        test_light_mood_terrain.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS
        MuClient
)

# The owned-random guard reads the compiled objects: the game's (the editor's too, when it is built) and two fixture
# sets, one that calls the CRT's rand() or srand() in every spelling and one that does not.
if(MSVC)
    set(MU_SYMBOL_TOOL "${CMAKE_LINKER}")
else()
    set(MU_SYMBOL_TOOL "${CMAKE_NM}")
endif()
file(GLOB MU_CRT_RANDOM_USES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/crt_random/uses/*.cpp")
file(GLOB MU_CRT_RANDOM_CLEAN CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/crt_random/clean/*.cpp")
add_library(crt_random_uses OBJECT ${MU_CRT_RANDOM_USES})
add_library(crt_random_clean OBJECT ${MU_CRT_RANDOM_CLEAN})
foreach(fixtures IN ITEMS crt_random_uses crt_random_clean)
    target_compile_features(${fixtures} PRIVATE cxx_std_20)
endforeach()
# A // comment that a backslash continues onto the rand() line is what this fixture checks, and what MSVC warns about.
set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/fixtures/crt_random/clean/continued_comment.cpp"
    PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:MSVC>:/wd4010>")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/game_random_objects_$<CONFIG>.txt"
     CONTENT "$<JOIN:$<TARGET_OBJECTS:MuClient>;$<TARGET_OBJECTS:Main>,\n>\n")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/crt_random_uses_$<CONFIG>.txt"
     CONTENT "$<JOIN:$<TARGET_OBJECTS:crt_random_uses>,\n>\n")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/crt_random_clean_$<CONFIG>.txt"
     CONTENT "$<JOIN:$<TARGET_OBJECTS:crt_random_clean>,\n>\n")

add_test(
    NAME game_random_is_owned
    COMMAND "${CMAKE_COMMAND}"
        "-DMU_OBJECT_LIST=${CMAKE_CURRENT_BINARY_DIR}/game_random_objects_$<CONFIG>.txt"
        "-DMU_SYMBOL_TOOL=${MU_SYMBOL_TOOL}"
        "-DMU_OUTPUT=${CMAKE_CURRENT_BINARY_DIR}/game_random_symbols_$<CONFIG>.txt"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_game_random_is_owned.cmake"
)

add_test(
    NAME game_random_guard_detects
    COMMAND "${CMAKE_COMMAND}"
        "-DMU_GUARD=${CMAKE_CURRENT_SOURCE_DIR}/test_game_random_is_owned.cmake"
        "-DMU_SYMBOL_TOOL=${MU_SYMBOL_TOOL}"
        "-DMU_USES=${CMAKE_CURRENT_BINARY_DIR}/crt_random_uses_$<CONFIG>.txt"
        "-DMU_CLEAN=${CMAKE_CURRENT_BINARY_DIR}/crt_random_clean_$<CONFIG>.txt"
        "-DMU_WORK=${CMAKE_CURRENT_BINARY_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_game_random_guard_detects.cmake"
)

add_test(
    NAME checked_in_shader_blob_validation
    COMMAND "${CMAKE_COMMAND}"
        "-DMU_SHADER_BLOB_DIR=${MU_SHADER_COMPILED_DIR}"
        -P "${MU_SHADER_VALIDATION_SCRIPT}"
)

add_test(
    NAME staged_shader_blob_validation
    COMMAND "${CMAKE_COMMAND}"
        "-DMU_SHADER_BLOB_DIR=${MU_SHADER_OUTPUT_DIR}"
        -P "${MU_SHADER_VALIDATION_SCRIPT}"
)

if(GLSLANG_EXE)
    set(MU_TEST_GLSLANG_EXE "${GLSLANG_EXE}")
else()
    unset(MU_TEST_GLSLANG_EXE CACHE)
    unset(MU_TEST_GLSLANG_EXE)
    find_program(MU_TEST_GLSLANG_EXE NAMES glslangValidator glslang)
endif()
if(SPIRV_CROSS_EXE)
    set(MU_TEST_SPIRV_CROSS_EXE "${SPIRV_CROSS_EXE}")
else()
    unset(MU_TEST_SPIRV_CROSS_EXE CACHE)
    unset(MU_TEST_SPIRV_CROSS_EXE)
    find_program(MU_TEST_SPIRV_CROSS_EXE NAMES spirv-cross)
endif()

if(MU_TEST_SPIRV_CROSS_EXE)
    add_test(
        NAME checked_in_shader_reflection_validation
        COMMAND "${CMAKE_COMMAND}"
            "-DMU_SHADER_BLOB_DIR=${MU_SHADER_COMPILED_DIR}"
            "-DMU_RENDERER_SOURCE=${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/MuRendererSDLGpu.cpp"
            "-DSPIRV_CROSS_EXE=${MU_TEST_SPIRV_CROSS_EXE}"
            -P "${CMAKE_SOURCE_DIR}/cmake/ValidateShaderReflection.cmake"
    )
    add_test(
        NAME staged_shader_reflection_validation
        COMMAND "${CMAKE_COMMAND}"
            "-DMU_SHADER_BLOB_DIR=${MU_SHADER_OUTPUT_DIR}"
            "-DMU_RENDERER_SOURCE=${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/MuRendererSDLGpu.cpp"
            "-DSPIRV_CROSS_EXE=${MU_TEST_SPIRV_CROSS_EXE}"
            -P "${CMAKE_SOURCE_DIR}/cmake/ValidateShaderReflection.cmake"
    )
endif()

if(MU_TEST_GLSLANG_EXE AND MU_TEST_SPIRV_CROSS_EXE)
    add_test(
        NAME shader_reflection_validation
        COMMAND "${CMAKE_COMMAND}"
            "-DMU_SHADER_SOURCE_DIR=${MU_SHADER_SOURCE_DIR}"
            "-DMU_SHADER_REFLECTION_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/shader-reflection"
            "-DMU_RENDERER_SOURCE=${CMAKE_SOURCE_DIR}/src/source/Render/Renderer/MuRendererSDLGpu.cpp"
            "-DGLSLANG_EXE=${MU_TEST_GLSLANG_EXE}"
            "-DSPIRV_CROSS_EXE=${MU_TEST_SPIRV_CROSS_EXE}"
            -P "${CMAKE_SOURCE_DIR}/cmake/ValidateShaderReflection.cmake"
    )
endif()

if(MU_ENABLE_SHADER_COMPILATION
        AND DXC_EXE
        AND EXISTS "${DXC_EXE}"
        AND NOT IS_DIRECTORY "${DXC_EXE}")
    add_test(
        NAME checked_in_dxil_reflection_validation
        COMMAND "${CMAKE_COMMAND}"
            "-DMU_SHADER_BLOB_DIR=${MU_SHADER_COMPILED_DIR}"
            "-DDXC_EXE=${DXC_EXE}"
            -P "${CMAKE_SOURCE_DIR}/cmake/ValidateDxilReflection.cmake"
    )
    add_test(
        NAME staged_dxil_reflection_validation
        COMMAND "${CMAKE_COMMAND}"
            "-DMU_SHADER_BLOB_DIR=${MU_SHADER_OUTPUT_DIR}"
            "-DDXC_EXE=${DXC_EXE}"
            -P "${CMAKE_SOURCE_DIR}/cmake/ValidateDxilReflection.cmake"
    )
endif()

mu_add_test(
    NAME texture_failure_tests
    SOURCES
        test_texture_failure.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Render/Textures/TextureFailure.cpp
)

mu_add_test(
    NAME bitmap_loader_tests
    SOURCES test_bitmap_loader.cpp
        ${CMAKE_SOURCE_DIR}/tests/data/ClientFolderScope.cpp
    LINK_LIBS MuClient
)

mu_add_test(
    NAME test_character_marks
    SOURCES
        test_character_marks.cpp
    LINK_LIBS
        MuClient
)

mu_add_test(
    NAME test_follow_camera_layers
    SOURCES
        test_follow_camera_layers.cpp
    LINK_LIBS
        MuClient
)
