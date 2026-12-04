cmake_minimum_required(VERSION 3.25)

foreach(required_variable IN ITEMS MU_SHADER_BLOB_DIR DXC_EXE)
    if(NOT DEFINED ${required_variable} OR "${${required_variable}}" STREQUAL "")
        message(FATAL_ERROR "${required_variable} is required")
    endif()
endforeach()

function(mu_add_dxil_validation_error error_message)
    string(REPLACE ";" "," sanitized_error "${error_message}")
    set_property(GLOBAL APPEND PROPERTY MU_DXIL_VALIDATION_ERRORS "${sanitized_error}")
endfunction()

set_property(GLOBAL PROPERTY MU_DXIL_VALIDATION_ERRORS "")

# shader|expected resource bindings; '-' means no resources.
set(shader_specs
    "basic_textured.vert|cb0,space1"
    "basic_textured.frag|cb0,space3+s0,space2+t0,space2"
    "basic_textured_fog.frag|cb0,space3+cb1,space3+s0,space2+t0,space2"
    "basic_colored.vert|cb0,space1"
    "basic_colored.frag|-"
    "shadow_volume.vert|cb0,space1"
    "skinned_textured.vert|cb0,space1+t0,space0"
    "skinned_weighted.vert|cb0,space1+t0,space0"
    "skinned_shadow.vert|cb0,space1+cb1,space1+t0,space0+t1,space0"
    "skinned_weighted_shadow.vert|cb0,space1+cb1,space1+t0,space0+t1,space0"
    "skinned_lit.frag|cb0,space3+cb1,space3+cb2,space3+s0,space2+s1,space2+s2,space2+t0,space2+t1,space2+t2,space2"
    "world_lit.vert|cb0,space1"
    "world_lit.frag|cb0,space3+cb1,space3+cb2,space3+s0,space2+s1,space2+s2,space2+s3,space2+t0,space2+t1,space2+t2,space2+t3,space2"
    "shadow_mask.frag|-"
    "post_fullscreen.vert|-"
    "post_bloom_down.frag|cb0,space3+s0,space2+t0,space2"
    "post_bloom_up.frag|cb0,space3+s0,space2+t0,space2"
    "post_composite.frag|cb0,space3+s0,space2+s1,space2+s2,space2+s3,space2+s4,space2+t0,space2+t1,space2+t2,space2+t3,space2+t4,space2"
    "post_ao.frag|cb0,space3+s0,space2+t0,space2"
    "post_ao_blur.frag|cb0,space3+s0,space2+s1,space2+t0,space2+t1,space2"
    "post_fxaa.frag|cb0,space3+s0,space2+t0,space2"
    "post_fsr_easu.frag|cb0,space3+s0,space2+t0,space2"
    "post_fsr_rcas.frag|cb0,space3+s0,space2+t0,space2"
    "sun_depth.frag|cb0,space3+s0,space2+t0,space2"
    "ui_model_resolve.frag|cb0,space3+s0,space2+t0,space2"
    "ui_model_coverage.frag|-"
)

# Each shader variant (ShaderVariants.cmake) keeps its shader's interface: its shader's spec under its own name, then
# the shader it is compiled from and its variant folder.
include("${CMAKE_CURRENT_LIST_DIR}/ShaderVariants.cmake")
block(SCOPE_FOR VARIABLES PROPAGATE shader_specs)
    set(stage_names)
    foreach(shader_spec IN LISTS shader_specs)
        string(REGEX MATCH "^[^|]+" stage_name "${shader_spec}")
        list(APPEND stage_names "${stage_name}")
    endforeach()
    # The shaders checked: the source folder given, else the repository's.
    set(variant_source_dir "${CMAKE_CURRENT_LIST_DIR}/../src/shaders")
    if(DEFINED MU_SHADER_SOURCE_DIR AND NOT MU_SHADER_SOURCE_DIR STREQUAL "")
        set(variant_source_dir "${MU_SHADER_SOURCE_DIR}")
    endif()
    mu_shader_variants(shader_variants "${variant_source_dir}" ${stage_names})
    foreach(shader_variant IN LISTS shader_variants)
        string(REPLACE "|" ";" variant_fields "${shader_variant}")
        list(GET variant_fields 0 variant_stage)
        list(GET variant_fields 1 source_stage)
        list(GET variant_fields 2 variant_dir)
        foreach(shader_spec IN LISTS shader_specs)
            string(FIND "${shader_spec}" "${source_stage}|" spec_position)
            if(spec_position EQUAL 0)
                string(REGEX REPLACE "^[^|]+" "${variant_stage}" variant_spec "${shader_spec}")
                list(APPEND shader_specs "${variant_spec}|${source_stage}|${variant_dir}")
                break()
            endif()
        endforeach()
    endforeach()
endblock()

foreach(shader_spec IN LISTS shader_specs)
    string(REPLACE "|" ";" shader_fields "${shader_spec}")
    list(GET shader_fields 0 shader_name)
    list(GET shader_fields 1 expected_binding_text)
    set(dxil_path "${MU_SHADER_BLOB_DIR}/${shader_name}.dxil")

    execute_process(
        COMMAND "${DXC_EXE}" -dumpbin "${dxil_path}"
        RESULT_VARIABLE dump_result
        OUTPUT_VARIABLE dump_output
        ERROR_VARIABLE dump_error
    )
    if(NOT dump_result EQUAL 0)
        mu_add_dxil_validation_error(
            "${shader_name}: dxc -dumpbin failed (${dump_result}): ${dump_output}${dump_error}")
        continue()
    endif()

    string(FIND "${dump_output}" "Resource Bindings:" binding_table_start)
    string(FIND "${dump_output}" "ViewId state:" binding_table_end)
    if(binding_table_start EQUAL -1 OR binding_table_end EQUAL -1)
        mu_add_dxil_validation_error("${shader_name}: resource binding table not found")
        continue()
    endif()
    math(EXPR binding_table_length "${binding_table_end} - ${binding_table_start}")
    string(SUBSTRING "${dump_output}" ${binding_table_start} ${binding_table_length} binding_table)
    # A variant keeps its base shader's buffers.
    set(source_name "${shader_name}")
    list(LENGTH shader_fields field_count)
    if(field_count EQUAL 4)
        list(GET shader_fields 2 source_name)
    endif()
    set(raw_buffers)
    if(source_name MATCHES "^skinned_.*\\.vert$")
        list(APPEND raw_buffers boneRows)
    endif()
    if(source_name MATCHES "^skinned_(weighted_)?shadow\\.vert$")
        list(APPEND raw_buffers terrainWords)
    endif()
    foreach(raw_buffer IN LISTS raw_buffers)
        string(REGEX MATCH
            "${raw_buffer}[ \t]+texture[ \t]+byte[ \t]+r/o"
            raw_binding
            "${binding_table}")
        if(NOT raw_binding)
            mu_add_dxil_validation_error(
                "${shader_name}: ${raw_buffer} must be a raw ByteAddressBuffer for SDL D3D12")
        endif()
    endforeach()
    string(REGEX MATCHALL "(cb|[stu])[0-9]+(,space[0-9]+)?" actual_bindings "${binding_table}")
    set(normalized_bindings)
    foreach(actual_binding IN LISTS actual_bindings)
        if(NOT actual_binding MATCHES ",space")
            string(APPEND actual_binding ",space0")
        endif()
        list(APPEND normalized_bindings "${actual_binding}")
    endforeach()
    set(actual_bindings "${normalized_bindings}")
    list(SORT actual_bindings)
    if(expected_binding_text STREQUAL "-")
        set(expected_bindings)
    else()
        string(REPLACE "+" ";" expected_bindings "${expected_binding_text}")
        list(SORT expected_bindings)
    endif()

    if(NOT "${actual_bindings}" STREQUAL "${expected_bindings}")
        list(JOIN actual_bindings ", " actual_binding_text)
        list(JOIN expected_bindings ", " expected_binding_text)
        mu_add_dxil_validation_error(
            "${shader_name}: bindings [${actual_binding_text}], expected [${expected_binding_text}]")
    endif()
endforeach()

get_property(validation_errors GLOBAL PROPERTY MU_DXIL_VALIDATION_ERRORS)
if(validation_errors)
    list(JOIN validation_errors "\n  - " validation_details)
    message(FATAL_ERROR "DXIL reflection validation failed:\n  - ${validation_details}")
endif()

list(LENGTH shader_specs shader_count)
message(STATUS "Validated DXIL resource bindings for ${shader_count} shaders")
