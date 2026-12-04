cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED MU_RENDERER_SOURCE)
    message(FATAL_ERROR "MU_RENDERER_SOURCE must be set")
endif()

file(READ "${MU_RENDERER_SOURCE}" renderer_source)

function(require_source source pattern failure_message)
    string(REGEX MATCH "${pattern}" match "${source}")
    if(NOT match)
        message(FATAL_ERROR "${failure_message}")
    endif()
endfunction()

function(reject_source source pattern failure_message)
    string(REGEX MATCH "${pattern}" match "${source}")
    if(match)
        message(FATAL_ERROR "${failure_message}")
    endif()
endfunction()

function(require_pipeline_descriptor helper destination set_name depth_test depth_write layout cull)
    string(CONCAT pattern
        "${helper}[ \t\r\n]*\\([ \t\r\n]*${destination}\\[i\\][ \t\r\n]*,[ \t\r\n]*blendState[ \t\r\n]*,[ \t\r\n]*"
        "\\{\"${set_name}\"[ \t\r\n]*,[ \t\r\n]*table\\[i\\]\\.name[ \t\r\n]*,[ \t\r\n]*i[ \t\r\n]*,[ \t\r\n]*"
        "${depth_test}[ \t\r\n]*,[ \t\r\n]*${depth_write}[ \t\r\n]*,[ \t\r\n]*VertexLayout::${layout}[ \t\r\n]*,[ \t\r\n]*"
        "${cull}[ \t\r\n]*\\}[ \t\r\n]*\\);"
    )
    require_source("${create_source}" "${pattern}"
        "${destination} must remain ${helper} with its exact pipeline descriptor")
endfunction()

function(require_shader_load_assignment handle asset stage stage_enum)
    string(CONCAT pattern
        "${handle}[ \t\r\n]*=[ \t\r\n]*createShader[ \t\r\n]*\\([ \t\r\n]*\"${asset}\"[ \t\r\n]*,[ \t\r\n]*"
        "\"${stage}\"[ \t\r\n]*,[ \t\r\n]*SDL_GPU_SHADERSTAGE_${stage_enum}[ \t\r\n]*,"
    )
    require_source("${executable_load_source}" "${pattern}" "${handle} must load ${asset}.${stage}")
endfunction()

string(FIND "${renderer_source}" "[[nodiscard]] static bool Init(void* pNativeWindow, std::string_view fontFamily" init_start)
string(FIND "${renderer_source}" "[[nodiscard]] static bool LoadShaders()" load_start)
string(FIND "${renderer_source}" "static void ReleaseShaders()" release_start)
string(FIND "${renderer_source}" "[[nodiscard]] static PipelineBuildResult BuildBlendPipeline" build_start)
string(FIND "${renderer_source}" "static void LogPipelineFailure" log_start)
string(FIND "${renderer_source}" "[[nodiscard]] static bool CreatePipelines()" create_start)
string(FIND "${renderer_source}" "static void DestroyPipelines()" destroy_start)
if(init_start EQUAL -1
        OR load_start EQUAL -1
        OR release_start EQUAL -1
        OR log_start EQUAL -1
        OR create_start EQUAL -1
        OR destroy_start EQUAL -1)
    message(FATAL_ERROR "renderer pipeline lifecycle functions are missing")
endif()

math(EXPR load_length "${release_start} - ${load_start}")
math(EXPR build_length "${log_start} - ${build_start}")
math(EXPR log_length "${create_start} - ${log_start}")
math(EXPR init_length "${create_start} - ${init_start}")
math(EXPR create_length "${destroy_start} - ${create_start}")
string(SUBSTRING "${renderer_source}" ${load_start} ${load_length} load_source)
string(SUBSTRING "${renderer_source}" ${build_start} ${build_length} build_source)
string(SUBSTRING "${renderer_source}" ${log_start} ${log_length} log_source)
string(SUBSTRING "${renderer_source}" ${init_start} ${init_length} init_source)
string(SUBSTRING "${renderer_source}" ${create_start} ${create_length} create_source)
string(REGEX REPLACE "//[^\r\n]*" "" executable_load_source "${load_source}")
string(REGEX REPLACE "/\\*[^*]*\\*/" "" executable_load_source "${executable_load_source}")

require_source("${renderer_source}" "struct[ \t\r\n]+PipelineBuildResult" "pipeline builds must return structured results")
require_source("${renderer_source}" "PipelineBuildResult[ \t\r\n]+BuildBlendPipeline" "BuildBlendPipeline must return PipelineBuildResult")
require_source("${renderer_source}" "PipelineBuildDescription[ \t\r\n]+description;" "pipeline results must retain build state")
require_source("${renderer_source}" "std::string[ \t\r\n]+error;" "pipeline results must retain the SDL error")
require_source("${renderer_source}" "result\\.error[ \t\r\n]*=[^;]*SDL_GetError" "pipeline builds must capture the immediate SDL error")
require_source("${renderer_source}" "constexpr[ \t]+int[ \t]+k_PipelineCount[ \t]*=[ \t]*9;"
    "the nine blend variants must remain explicit")
require_shader_load_assignment(s_vertShader2D basic_textured vert VERTEX)
require_shader_load_assignment(s_fragShaderTex basic_textured frag FRAGMENT)
require_shader_load_assignment(s_vertShaderSkinned skinned_textured vert VERTEX)
require_shader_load_assignment(s_vertShaderSkinnedWeighted skinned_weighted vert VERTEX)
require_shader_load_assignment(s_vertShaderSkinnedShadow skinned_shadow vert VERTEX)
require_shader_load_assignment(s_vertShaderSkinnedWeightedShadow skinned_weighted_shadow vert VERTEX)
require_source("${executable_load_source}"
    "s_vertShaderSkinnedShadow[ \t\r\n]*=[^;]*createShader[^;]*\"skinned_shadow\"[^;]*SDL_GPU_SHADERSTAGE_VERTEX[^;]*false[ \t\r\n]*\\);"
    "skinned_shadow.vert must be optional")
require_source("${executable_load_source}"
    "s_vertShaderSkinnedWeightedShadow[ \t\r\n]*=[^;]*createShader[^;]*\"skinned_weighted_shadow\"[^;]*SDL_GPU_SHADERSTAGE_VERTEX[^;]*false[ \t\r\n]*\\);"
    "skinned_weighted_shadow.vert must be optional")
require_source("${executable_load_source}"
    "s_vertShaderSkinned[ \t\r\n]*=[^;]*createShader[^;]*\"skinned_textured\"[^;]*SDL_GPU_SHADERSTAGE_VERTEX[^;]*true[ \t\r\n]*\\);"
    "skinned_textured.vert must be fatal")
require_source("${executable_load_source}"
    "s_vertShaderSkinnedWeighted[ \t\r\n]*=[^;]*createShader[^;]*\"skinned_weighted\"[^;]*SDL_GPU_SHADERSTAGE_VERTEX[^;]*true[ \t\r\n]*\\);"
    "skinned_weighted.vert must be fatal")
require_shader_load_assignment(s_fragShaderTexFog basic_textured_fog frag FRAGMENT)
require_shader_load_assignment(s_fragShaderLit skinned_lit frag FRAGMENT)
require_source("${executable_load_source}"
    "s_fragShaderTexFog[ \t\r\n]*=[^;]*createShader[^;]*\"basic_textured_fog\"[^;]*false[ \t\r\n]*\\);"
    "basic_textured_fog.frag must be optional")
require_source("${executable_load_source}"
    "s_fragShaderLit[ \t\r\n]*=[^;]*createShader[^;]*\"skinned_lit\"[^;]*false[ \t\r\n]*\\);"
    "skinned_lit.frag must be optional")
require_source("${executable_load_source}"
    "if[ \t\r\n]*\\(!s_vertShaderSkinned\\)[ \t\r\n]*\\{[^}]*ReleaseShaders[ \t\r\n]*\\([^}]*return false;"
    "skinned shader failure must release earlier shader handles")
require_source("${create_source}"
    "for[ \t]*\\([ \t]*int[ \t]+i[ \t]*=[ \t]*0;[ \t]*i[ \t]*<[ \t]*k_PipelineCount;[ \t]*\\+\\+i[ \t]*\\)"
    "pipeline creation must iterate over every blend variant")

string(REGEX MATCHALL "buildRequiredPipeline[ \t\r\n]*\\(" required_calls "${create_source}")
string(REGEX MATCHALL "buildOptionalPipeline[ \t\r\n]*\\(" optional_calls "${create_source}")
list(LENGTH required_calls required_call_count)
list(LENGTH optional_calls optional_call_count)
# Required: the 2D depth-off set and the world sets' required build. Optional: the 2D depth-on set,
# the four GPU body-shadow sets (BMD and weighted vertices) and the world sets' optional build.
if(NOT required_call_count EQUAL 2 OR NOT optional_call_count EQUAL 6)
    message(FATAL_ERROR "CreatePipelines must build the required 2D and world sets and the optional 2D, shadow and world sets")
endif()

# Every world set is one row of WorldPipelineSets(): its pipelines' name prefix, layout, fragment shader
# and family. The Classic family is required; Enhanced lighting is one optional family.
function(require_world_set set name layout fragment family)
    string(CONCAT pattern
        "\\{[ \t\r\n]*&${set}[ \t\r\n]*,[ \t\r\n]*\"${name}\"[ \t\r\n]*,[ \t\r\n]*VertexLayout::${layout}[ \t\r\n]*,[ \t\r\n]*"
        "FragmentShader::${fragment}[ \t\r\n]*,[ \t\r\n]*WorldSetFamily::${family}[ \t\r\n]*\\}")
    require_source("${renderer_source}" "${pattern}"
        "${set} must remain the world set ${name} (${layout}, ${fragment}, ${family})")
endfunction()
require_world_set(s_pipelines3D "3d" ThreeDimensional Textured Classic)
require_world_set(s_pipelinesSkinned "skinned" Skinned Textured Classic)
require_world_set(s_pipelines3DEnhancedFog "3d-enhanced-fog" ThreeDimensional TexturedEnhancedFog EnhancedLighting)
require_world_set(s_pipelinesSkinnedEnhancedFog "skinned-enhanced-fog" Skinned TexturedEnhancedFog EnhancedLighting)
require_world_set(s_pipelinesSkinnedLit "skinned-lit" Skinned SkinnedLit EnhancedLighting)
require_world_set(s_pipelinesWorldLit "world-lit" ThreeDimensionalWorldLit WorldLit EnhancedLighting)

# The four depth/cull states every world set is built in: suffix, depth test, depth write, culling.
function(require_world_state member suffix depth_test depth_write cull)
    string(CONCAT pattern
        "\\{[ \t\r\n]*&WorldPipelines::${member}[ \t\r\n]*,[ \t\r\n]*\"${suffix}\"[ \t\r\n]*,[ \t\r\n]*"
        "${depth_test}[ \t\r\n]*,[ \t\r\n]*${depth_write}[ \t\r\n]*,[ \t\r\n]*${cull}[ \t\r\n]*\\}")
    require_source("${renderer_source}" "${pattern}"
        "the world state ${member} must remain ${suffix} with its exact depth and cull state")
endfunction()
require_world_state(culled "culled" true true true)
require_world_state(noCull "no-cull" true true false)
require_world_state(depthOff "depth-off" false false false)
require_world_state(depthReadOnly "depth-read-only" true false false)

require_source("${create_source}"
    "for[ \t\r\n]*\\([ \t\r\n]*const[ \t\r\n]+WorldPipelineSetSpec&[ \t\r\n]+spec[ \t\r\n]*:[ \t\r\n]*WorldPipelineSets\\(\\)[ \t\r\n]*\\)[ \t\r\n]*\\{[ \t\r\n]*buildWorldSet\\("
    "CreatePipelines must build every world set of WorldPipelineSets()")
require_source("${create_source}"
    "required[ \t\r\n]*=[ \t\r\n]*spec\\.family[ \t\r\n]*==[ \t\r\n]*WorldSetFamily::Classic;"
    "the Classic world sets must be the required ones")
require_source("${create_source}"
    "if[ \t\r\n]*\\([ \t\r\n]*!required[ \t\r\n]*&&[ \t\r\n]*!GetFragmentShader\\(spec\\.fragmentShader\\)[ \t\r\n]*\\)"
    "an optional world set must be skipped without its fragment shader")
require_source("${create_source}"
    "s_enhancedLightingAvailable[ \t\r\n]*=[ \t\r\n]*IsWorldFamilyComplete\\(WorldSetFamily::EnhancedLighting\\)"
    "Enhanced lighting must be available only when every Enhanced set is complete")
require_source("${renderer_source}" "spec\\.family[ \t\r\n]*!=[ \t\r\n]*family[ \t\r\n]*\\|\\|[ \t\r\n]*spec\\.set->IsComplete\\(\\)"
    "a world family is complete only when each of its sets is")

require_pipeline_descriptor(buildOptionalPipeline s_pipelines2D "2d-depth-on" true true TwoDimensional false)
require_pipeline_descriptor(buildRequiredPipeline s_pipelines2DDepthOff "2d-depth-off" false false TwoDimensional false)
require_pipeline_descriptor(buildOptionalPipeline s_pipelinesSkinnedShadow "skinned-shadow" true false SkinnedShadow false)
require_pipeline_descriptor(buildOptionalPipeline s_pipelinesSkinnedShadowDepthOff "skinned-shadow-depth-off" false false SkinnedShadow false)
reject_source("${create_source}" "if[ \t\r\n]*\\([ \t\r\n]*s_vertShaderSkinned[ \t\r\n]*\\)"
    "required skinned pipelines must not be guarded")
require_source("${create_source}" "if[ \t\r\n]*\\([ \t\r\n]*s_vertShaderSkinnedShadow[ \t\r\n]*\\)"
    "shadow pipelines must be skipped without their optional shader")

require_source("${create_source}" "requiredFailureCount[ \t\r\n]*!=[ \t\r\n]*0" "required failures must be aggregated")
require_source("${create_source}" "firstRequiredError" "the first required SDL error must be retained")
require_source("${create_source}" "first error:[^;]*firstRequiredError" "the first required SDL error must be summarized")
require_source("${renderer_source}" "driver=\\{\\}" "pipeline diagnostics must include the driver")
require_source("${renderer_source}" "set=\\{\\}" "pipeline diagnostics must include the set")
require_source("${renderer_source}" "layout=\\{\\}" "pipeline diagnostics must include the layout")
require_source("${renderer_source}" "blend=\\{\\}" "pipeline diagnostics must include the blend mode")
require_source("${renderer_source}" "index=\\{\\}" "pipeline diagnostics must include the blend index")
require_source("${renderer_source}" "depth_test=\\{\\}" "pipeline diagnostics must include depth-test state")
require_source("${renderer_source}" "depth_write=\\{\\}" "pipeline diagnostics must include depth-write state")
require_source("${renderer_source}" "cull=\\{\\}" "pipeline diagnostics must include cull state")
require_source("${renderer_source}" "error=\\{\\}" "pipeline diagnostics must include the SDL error")
require_source("${build_source}"
    "pipelineInfo\\.vertex_shader[ \t\r\n]*=[ \t\r\n]*description\\.vertexLayout[ \t\r\n]*==[ \t\r\n]*VertexLayout::Skinned[ \t\r\n]*\\?[ \t\r\n]*s_vertShaderSkinned[ \t\r\n]*:[ \t\r\n]*description\\.vertexLayout[ \t\r\n]*==[ \t\r\n]*VertexLayout::SkinnedWeighted[ \t\r\n]*\\?[ \t\r\n]*s_vertShaderSkinnedWeighted[ \t\r\n]*:[ \t\r\n]*description\\.vertexLayout[ \t\r\n]*==[ \t\r\n]*VertexLayout::SkinnedShadow[ \t\r\n]*\\?[ \t\r\n]*s_vertShaderSkinnedShadow[ \t\r\n]*:[ \t\r\n]*description\\.vertexLayout[ \t\r\n]*==[ \t\r\n]*VertexLayout::SkinnedWeightedShadow[ \t\r\n]*\\?[ \t\r\n]*s_vertShaderSkinnedWeightedShadow[ \t\r\n]*:[ \t\r\n]*description\\.vertexLayout[ \t\r\n]*==[ \t\r\n]*VertexLayout::ThreeDimensionalWorldLit[ \t\r\n]*\\?[ \t\r\n]*s_vertShaderWorldLit[ \t\r\n]*:[ \t\r\n]*s_vertShader2D"
    "pipeline vertex shader handles must remain selected from the pipeline layout")
require_source("${build_source}"
    "pipelineInfo\\.fragment_shader[ \t\r\n]*=[ \t\r\n]*GetFragmentShader\\(description\\.fragmentShader\\)"
    "pipeline fragment shader handles must be selected from the pipeline description")
require_source("${renderer_source}"
    "FragmentShader[ \t\r\n]+fragmentShader[ \t\r\n]*=[ \t\r\n]*FragmentShader::Textured;"
    "pipeline descriptions must default to basic_textured.frag")
require_source("${renderer_source}"
    "case FragmentShader::Textured:[ \t\r\n]*break;[ \t\r\n]*\\}[ \t\r\n]*return s_fragShaderTex;"
    "the Textured fragment shader must remain basic_textured.frag")
# The depth state itself (LESS_OR_EQUAL, as the classic client's GL_LEQUAL) is covered by sdl_gpu_depth_state_tests.
require_source("${build_source}"
    "pipelineInfo\\.depth_stencil_state[ \t\r\n]*=[ \t\r\n]*Render::MakeDepthStencilState[ \t\r\n]*\\([ \t\r\n]*description\\.depthTestEnabled[ \t\r\n]*,[ \t\r\n]*description\\.depthWriteEnabled[ \t\r\n]*\\)"
    "every pipeline must take its depth state from MakeDepthStencilState")
reject_source("${renderer_source}" "SDL_GPU_COMPAREOP_LESS([^_]|$)"
    "no pipeline may compare depth with strict LESS")
require_source("${log_source}"
    "vertexShaderName[ \t\r\n]*=[ \t\r\n]*description\\.vertexLayout[ \t\r\n]*==[ \t\r\n]*VertexLayout::Skinned[ \t\r\n]*\\?[ \t\r\n]*\"skinned_textured\\.vert\"[ \t\r\n]*:[ \t\r\n]*description\\.vertexLayout[ \t\r\n]*==[ \t\r\n]*VertexLayout::SkinnedWeighted[ \t\r\n]*\\?[ \t\r\n]*\"skinned_weighted\\.vert\"[ \t\r\n]*:[ \t\r\n]*description\\.vertexLayout[ \t\r\n]*==[ \t\r\n]*VertexLayout::SkinnedShadow[ \t\r\n]*\\?[ \t\r\n]*\"skinned_shadow\\.vert\"[ \t\r\n]*:[ \t\r\n]*description\\.vertexLayout[ \t\r\n]*==[ \t\r\n]*VertexLayout::SkinnedWeightedShadow[ \t\r\n]*\\?[ \t\r\n]*\"skinned_weighted_shadow\\.vert\"[ \t\r\n]*:[ \t\r\n]*description\\.vertexLayout[ \t\r\n]*==[ \t\r\n]*VertexLayout::ThreeDimensionalWorldLit[ \t\r\n]*\\?[ \t\r\n]*\"world_lit\\.vert\"[ \t\r\n]*:[ \t\r\n]*\"basic_textured\\.vert\""
    "pipeline diagnostics must map the built vertex layout to its exact shader identifier")
require_source("${log_source}"
    "fragmentShaderName[ \t\r\n]*=[ \t\r\n]*GetFragmentShaderName\\(description\\.fragmentShader\\)"
    "pipeline diagnostics must name the exact fragment shader identifier")

string(REGEX REPLACE "\"[ \t\r\n]*\"" "" compact_log_source "${log_source}")
string(REGEX REPLACE "[ \t\r\n]+" " " compact_log_source "${compact_log_source}")
set(log_fields
    "driver={} set={} layout={} vertex_shader={} fragment_shader={} blend={} index={} depth_test={} depth_write={} cull={} error={}")
set(log_arguments
    "driverName, description\\.setName, layoutName, vertexShaderName, fragmentShaderName, description\\.blendModeName, description\\.blendIndex, description\\.depthTestEnabled, description\\.depthWriteEnabled, cullMode, result\\.error")
require_source("${compact_log_source}" "required pipeline failed: ${log_fields}"
    "required pipeline diagnostics must include exact vertex and fragment shader fields")
require_source("${compact_log_source}" "optional pipeline failed: ${log_fields}"
    "optional pipeline diagnostics must include exact vertex and fragment shader fields")
string(REGEX MATCHALL "${log_arguments}" shader_log_arguments "${compact_log_source}")
list(LENGTH shader_log_arguments shader_log_argument_count)
if(NOT shader_log_argument_count EQUAL 2)
    message(FATAL_ERROR "required and optional pipeline diagnostics must pass both shader identifier values")
endif()
require_source("${create_source}" "(^|[\r\n])[ \t]*return false;[ \t]*([\r\n]|$)"
    "CreatePipelines must contain an executable failure return")
string(REGEX REPLACE "(^|[\r\n])[ \t]*//[^\r\n]*" "\\1" executable_create_source "${create_source}")
string(FIND "${executable_create_source}" "if (requiredFailureCount != 0)" required_failure_branch)
string(FIND "${executable_create_source}" "return false;" required_failure_return)
if(required_failure_branch EQUAL -1 OR required_failure_return LESS required_failure_branch)
    message(FATAL_ERROR "CreatePipelines must reject required failures")
endif()

# Init builds through CreatePipelinesForSampleCount, which retries with one
# sample when multisampled pipelines fail and otherwise returns CreatePipelines'.
string(FIND "${init_source}" "if (!CreatePipelinesForSampleCount())" failure_branch_start)
string(FIND "${init_source}" "// Shaders are no longer needed" failure_branch_end)
if(failure_branch_start EQUAL -1 OR failure_branch_end LESS failure_branch_start)
    message(FATAL_ERROR "CreatePipelines failure branch is missing")
endif()
math(EXPR failure_branch_length "${failure_branch_end} - ${failure_branch_start}")
string(SUBSTRING "${init_source}" ${failure_branch_start} ${failure_branch_length} failure_branch_source)
require_source("${failure_branch_source}" "(^|[\r\n])[ \t]*DestroyPipelines\\(\\);[ \t]*([\r\n]|$)"
    "pipeline failure cleanup must be an executable statement")
string(REGEX REPLACE "(^|[\r\n])[ \t]*//[^\r\n]*" "\\1" executable_failure_branch "${failure_branch_source}")
string(FIND "${executable_failure_branch}" "DestroyPipelines();" cleanup_position)
string(FIND "${executable_failure_branch}" "ReleaseShaders();" shader_release_position)
string(FIND "${executable_failure_branch}" "SDL_ReleaseWindowFromGPUDevice" window_release_position)
string(FIND "${executable_failure_branch}" "SDL_DestroyGPUDevice" device_destroy_position)
if(cleanup_position EQUAL -1
        OR shader_release_position LESS cleanup_position
        OR window_release_position LESS shader_release_position
        OR device_destroy_position LESS window_release_position)
    message(FATAL_ERROR "pipeline failure cleanup must precede shader, window, and device teardown")
endif()

string(FIND "${renderer_source}" "RenderSkinnedTriangles(std::span" skinned_start)
string(FIND "${renderer_source}" "const std::optional<BonePaletteSlot> palette" skinned_pipeline_end)
if(skinned_start EQUAL -1 OR skinned_pipeline_end LESS skinned_start)
    message(FATAL_ERROR "RenderSkinnedTriangles pipeline selection is missing")
endif()
math(EXPR skinned_length "${skinned_pipeline_end} - ${skinned_start}")
string(SUBSTRING "${renderer_source}" ${skinned_start} ${skinned_length} skinned_source)
require_source("${skinned_source}" "if[ \t\r\n]*\\(!pipeline\\)[ \t\r\n]*\\{[ \t\r\n]*return false;"
    "RenderSkinnedTriangles must reject missing required pipelines")
# A frame whose vertices or strip indices could not reach the GPU draws nothing that would read them.
require_source("${renderer_source}"
    "if \\(!EnsureVertexBufferCapacity\\(s_vtxOffset\\)\\)[ \t\r\n]*\\{[ \t\r\n]*s_drawDataStaged = false;"
    "a vertex buffer that cannot grow must stop the frame's draws")
# Every pass draws through ReplayDrawCommand (the scene, the UI model atlas, offscreen captures, render targets).
require_source("${renderer_source}"
    "static void ReplayDrawCommand\\([^)]*\\)[ \t\r\n]*\\{[ \t\r\n]*if \\(!s_drawDataStaged\\)[ \t\r\n]*\\{[ \t\r\n]*return;"
    "every draw must be skipped while the frame's vertices are not staged")
require_source("${renderer_source}"
    "s_stripIdxTransfer = nullptr;[ \t\r\n]*\\}[ \t\r\n]*s_stripIdxCapacity = 0u;"
    "a strip index buffer that was released must not keep its old capacity")
