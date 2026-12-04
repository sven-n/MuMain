cmake_minimum_required(VERSION 3.25)

# Checks the blobs in MU_SHADER_BLOB_DIR. Included by the build without one, it only lists them (MU_SHADER_STAGE_NAMES,
# MU_SHADER_VARIANTS, MU_SHADER_BLOB_NAMES).
if(NOT DEFINED MU_SHADER_BLOB_DIR OR MU_SHADER_BLOB_DIR STREQUAL "")
    if(CMAKE_SCRIPT_MODE_FILE)
        message(FATAL_ERROR "MU_SHADER_BLOB_DIR is required")
    endif()
    set(mu_shader_blobs_list_only TRUE)
elseif(NOT IS_DIRECTORY "${MU_SHADER_BLOB_DIR}")
    message(FATAL_ERROR "Shader blob directory does not exist: ${MU_SHADER_BLOB_DIR}")
endif()

set(MU_SHADER_STAGE_NAMES
    basic_textured.vert
    basic_textured.frag
    basic_textured_fog.frag
    basic_colored.vert
    basic_colored.frag
    skinned_textured.vert
    skinned_weighted.vert
    skinned_shadow.vert
    skinned_weighted_shadow.vert
    skinned_lit.frag
    world_lit.vert
    world_lit.frag
    shadow_mask.frag
    shadow_volume.vert
    post_fullscreen.vert
    post_bloom_down.frag
    post_bloom_up.frag
    post_composite.frag
    post_ao.frag
    post_ao_blur.frag
    post_fxaa.frag
    post_fsr_easu.frag
    post_fsr_rcas.frag
    sun_depth.frag
    ui_model_resolve.frag
    ui_model_coverage.frag
)
# Each "<variant>|<shader>|<variant folder>" (ShaderVariants.cmake).
include("${CMAKE_CURRENT_LIST_DIR}/ShaderVariants.cmake")
mu_shader_variants(MU_SHADER_VARIANTS "${CMAKE_CURRENT_LIST_DIR}/../src/shaders" ${MU_SHADER_STAGE_NAMES})
set(MU_SHADER_BLOB_FORMATS spv msl dxil)
set(MU_SHADER_BLOB_NAMES)
block(SCOPE_FOR VARIABLES)
    set(variant_stage_names)
    foreach(shader_variant IN LISTS MU_SHADER_VARIANTS)
        string(REPLACE "|" ";" variant_fields "${shader_variant}")
        list(GET variant_fields 0 variant_stage)
        list(APPEND variant_stage_names "${variant_stage}")
    endforeach()
    foreach(shader_stage IN LISTS MU_SHADER_STAGE_NAMES variant_stage_names)
        foreach(format IN LISTS MU_SHADER_BLOB_FORMATS)
            list(APPEND MU_SHADER_BLOB_NAMES "${shader_stage}.${format}")
        endforeach()
    endforeach()
    set(MU_SHADER_BLOB_NAMES "${MU_SHADER_BLOB_NAMES}" PARENT_SCOPE)
endblock()
if(mu_shader_blobs_list_only)
    unset(mu_shader_blobs_list_only)
    return()
endif()

block(SCOPE_FOR VARIABLES)
    set(shader_blob_errors)
    foreach(blob_name IN LISTS MU_SHADER_BLOB_NAMES)
        set(blob_path "${MU_SHADER_BLOB_DIR}/${blob_name}")
        if(IS_SYMLINK "${blob_path}")
            list(APPEND shader_blob_errors "${blob_name}: symbolic link is not allowed")
            continue()
        endif()
        if(IS_DIRECTORY "${blob_path}")
            list(APPEND shader_blob_errors "${blob_name}: directory is not allowed")
            continue()
        endif()
        if(NOT EXISTS "${blob_path}")
            list(APPEND shader_blob_errors "${blob_name}: missing file")
            continue()
        endif()

        file(SIZE "${blob_path}" blob_size)
        if(blob_size EQUAL 0)
            list(APPEND shader_blob_errors "${blob_name}: empty file")
            continue()
        endif()

        if(blob_name MATCHES "\\.spv$")
            file(READ "${blob_path}" blob_header LIMIT 4 HEX)
            if(NOT blob_header STREQUAL "03022307")
                list(APPEND shader_blob_errors "${blob_name}: invalid SPIR-V header ${blob_header}")
            endif()
        elseif(blob_name MATCHES "\\.dxil$")
            file(READ "${blob_path}" blob_header LIMIT 4 HEX)
            if(NOT blob_header STREQUAL "44584243")
                list(APPEND shader_blob_errors "${blob_name}: invalid DXIL header ${blob_header}")
            endif()
        else()
            file(READ "${blob_path}" blob_contents)
            string(FIND "${blob_contents}" " main0(" entry_point_position)
            if(entry_point_position EQUAL -1)
                list(APPEND shader_blob_errors "${blob_name}: missing MSL main0 entry point")
            endif()
        endif()
    endforeach()

    file(GLOB actual_shader_blobs LIST_DIRECTORIES FALSE
        "${MU_SHADER_BLOB_DIR}/*.spv"
        "${MU_SHADER_BLOB_DIR}/*.msl"
        "${MU_SHADER_BLOB_DIR}/*.dxil"
    )
    foreach(blob_path IN LISTS actual_shader_blobs)
        get_filename_component(blob_name "${blob_path}" NAME)
        if(NOT blob_name IN_LIST MU_SHADER_BLOB_NAMES)
            list(APPEND shader_blob_errors "${blob_name}: unexpected file")
        endif()
    endforeach()

    if(shader_blob_errors)
        list(JOIN shader_blob_errors "\n  - " shader_blob_error_text)
        message(FATAL_ERROR
            "Shader blob validation failed for ${MU_SHADER_BLOB_DIR}:\n"
            "  - ${shader_blob_error_text}"
        )
    endif()

    list(LENGTH MU_SHADER_BLOB_NAMES shader_blob_count)
    message(STATUS "Validated ${shader_blob_count} shader blobs in ${MU_SHADER_BLOB_DIR}")
endblock()
