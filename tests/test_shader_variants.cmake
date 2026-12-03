cmake_minimum_required(VERSION 3.25)

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/ShaderVariants.cmake")

set(test_root "${CMAKE_CURRENT_LIST_DIR}/.tmp-shader-variants")
file(REMOVE_RECURSE "${test_root}")

# lit.frag reaches the replaced role through a shared header, plain.frag includes only a role the variant keeps, and
# post.frag includes nothing.
set(shaders "${test_root}/roles-only")
file(WRITE "${shaders}/lit.frag.hlsl" "#include \"lighting.hlsli\"\n")
file(WRITE "${shaders}/plain.frag.hlsl" "#include \"kept.hlsli\"\n")
file(WRITE "${shaders}/post.frag.hlsl" "float4 main() : SV_Target { return 0; }\n")
file(WRITE "${shaders}/lighting.hlsli" "#include \"replaced.hlsli\"\n")
file(WRITE "${shaders}/roles/replaced.hlsli" "// default\n")
file(WRITE "${shaders}/roles/kept.hlsli" "// default\n")
file(WRITE "${shaders}/variants/warm/replaced.hlsli" "// warm\n")
file(WRITE "${shaders}/variants/cool/kept.hlsli" "// cool\n")

mu_shader_variants(variants "${shaders}" lit.frag plain.frag post.frag)
set(expected
    "plain_cool.frag|plain.frag|${shaders}/variants/cool"
    "lit_warm.frag|lit.frag|${shaders}/variants/warm"
)
if(NOT variants STREQUAL expected)
    message(FATAL_ERROR "mu_shader_variants:\n  got      ${variants}\n  expected ${expected}")
endif()

mu_shader_include_files(files "${shaders}/lit.frag.hlsl" "${shaders}/variants/warm" "${shaders}/roles")
set(expected "${shaders}/lighting.hlsli" "${shaders}/variants/warm/replaced.hlsli")
if(NOT files STREQUAL expected)
    message(FATAL_ERROR "mu_shader_include_files:\n  got      ${files}\n  expected ${expected}")
endif()

# A header in a subfolder includes a name found beside the shader and in a variant: the compilers search the
# includers' folders (the shader's among them) before the include path, so the shader's own file wins and no
# variant is made.
set(shaders "${test_root}/nested")
file(WRITE "${shaders}/nested.frag.hlsl" "#include \"sub/header.hlsli\"\n")
file(WRITE "${shaders}/sub/header.hlsli" "#include \"replaced.hlsli\"\n")
file(WRITE "${shaders}/replaced.hlsli" "// beside the shader\n")
file(WRITE "${shaders}/variants/warm/replaced.hlsli" "// warm\n")

mu_shader_include_files(files "${shaders}/nested.frag.hlsl" "${shaders}/variants/warm" "${shaders}/roles")
set(expected "${shaders}/sub/header.hlsli" "${shaders}/replaced.hlsli")
if(NOT files STREQUAL expected)
    message(FATAL_ERROR "mu_shader_include_files (nested):\n  got      ${files}\n  expected ${expected}")
endif()
mu_shader_variants(variants "${shaders}" nested.frag)
if(variants)
    message(FATAL_ERROR "mu_shader_variants (nested): expected none, got ${variants}")
endif()

file(REMOVE_RECURSE "${test_root}")
message(STATUS "Shader variants found as expected")
