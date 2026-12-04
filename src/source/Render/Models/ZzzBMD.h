#ifndef __ZZZBMD_H__
#define __ZZZBMD_H__

#include <array>
#include <vector>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include "Render/Sprites/TextureScript.h"

namespace Render::ModelDrawing
{
struct MeshDraw;
struct ModelSkin;
struct ShadowDraw;
struct ClothShadow;
} // namespace Render::ModelDrawing

namespace mu
{
struct ShadowProjection;
}

struct BITMAP_t;

extern const float (*g_pActiveBoneTransform)[3][4];
// Bumped by every SetActiveBoneTransform() call — lets BoneUBO detect "the pointer is
// the same address as last upload, but the content underneath it has changed" (e.g. a
// stack-local BoneTransform array reused at the same call depth for a different linked
// item, or the shared global BoneTransform[] array reused across different objects).
// Pointer identity alone is NOT safe to cache on in this codebase — see the call sites.
extern unsigned int g_BoneTransformVersion;
void SetActiveBoneTransform(const float (*ptr)[3][4]);

#define MAX_BONES    200
#define MAX_MESH     50
#define MAX_VERTICES 15000

#define RENDER_COLOR        0x00000001
#define RENDER_TEXTURE      0x00000002
#define RENDER_CHROME       0x00000004
#define RENDER_METAL        0x00000008
#define RENDER_LIGHTMAP     0x00000010
#define RENDER_SHADOWMAP    0x00000020
#define RENDER_BRIGHT       0x00000040
#define RENDER_DARK         0x00000080
#define RENDER_EXTRA        0x00000100
#define RENDER_CHROME2      0x00000200
#define RENDER_WAVE			0x00000400 
#define RENDER_CHROME3      0x00000800
#define RENDER_CHROME4      0x00001000
#define RENDER_NODEPTH      0x00002000
#define RENDER_CHROME5      0x00004000
#define RENDER_OIL          0x00008000
#define RENDER_CHROME6      0x00010000
#define RENDER_CHROME7      0x00020000
#define RENDER_DOPPELGANGER 0x00040000
// Drawn on the faces turned away from the camera too.
#define RENDER_TWOSIDED 0x00080000
#define RENDER_WAVE_EXT		0x10000000
#define RENDER_BYSCRIPT		0x80000000
#define RNDEXT_WAVE			1
#define RNDEXT_OIL          2
#define RNDEXT_RISE			4

typedef struct
{
    vec3_t Position;
    vec3_t Color;
    float  Range;
} Light_t;

typedef struct
{
    vec3_t* Position;
    vec3_t* Rotation;
    vec4_t* Quaternion;
} BoneMatrix_t;

// A second pose BMD::Animation blends into the one it builds: `Action` at `Frame` (fraction between keys), by
// `Weight` (0: none of it, 1: all of it). A character fading from one way of moving into the next.
struct PoseBlend
{
    unsigned short Action = 0;
    float Frame = 0.f;
    float Weight = 0.f;
};

typedef struct
{
    char         Name[32];
    short        Parent;
    char         Dummy;
    BoneMatrix_t* BoneMatrixes;
    char         BoundingBox;
    vec3_t       BoundingVertices[8];
} Bone_t;

typedef struct
{
    char FileName[32];
} Texture_t;

typedef struct
{
    unsigned char Width;
    unsigned char Height;
    unsigned char* Buffer;
} Bitmap_t;

typedef struct
{
    short  Node;
    vec3_t Position;
} Vertex_t;

typedef struct
{
    short  Node;
    vec3_t Normal;
    short  BindVertex;
} Normal_t;

typedef struct
{
    float TexCoordU;
    float TexCoordV;
} TexCoord_t;

typedef struct
{
    BYTE m_Colors[3];	//0~255 RGB
} VertexColor_t;

typedef struct
{
    char       Polygon;
    short      VertexIndex[4];
    short      NormalIndex[4];
    short      TexCoordIndex[4];
    short      EdgeTriangleIndex[4];
    bool       Front;
} Triangle_t;

typedef struct
{
    char       Polygon;
    short      VertexIndex[4];
    short      NormalIndex[4];
    short      TexCoordIndex[4];
    TexCoord_t LightMapCoord[4]; //ver1.2
    short      LightMapIndexes; //ver1.2
} Triangle_t2;

typedef struct
{
    bool          Loop;
    float         PlaySpeed;
    short         NumAnimationKeys;
    bool          LockPositions;
    vec3_t* Positions;
} Action_t;

typedef struct _Triangle_t3 : public Triangle_t
{
    short	   m_ivIndexAdditional[4];
} Triangle_t3;

typedef struct _Mesh_t
{
    bool          NoneBlendMesh;
    short         Texture;
    short         NumVertices;
    short         NumNormals;
    short         NumTexCoords;
    short		  NumVertexColors;	//ver1.3
    short         NumTriangles;
    int           NumCommandBytes; //ver1.1
    Vertex_t* Vertices;
    Normal_t* Normals;
    TexCoord_t* TexCoords;
    VertexColor_t* VertexColors;	//ver1.3
    Triangle_t* Triangles;
    unsigned char* Commands; //ver1.1

    TextureScript* m_csTScript;

    _Mesh_t()
    {
        Vertices = NULL;
        Normals = NULL;
        Triangles = NULL;
        Commands = NULL;
        m_csTScript = NULL;

        NumVertices = NumNormals = NumTexCoords =
            NumVertexColors = NumTriangles = 0;
    }
} Mesh_t;

class BMD
{
public:
    char          Name[64];
    char          Version;
    short         NumBones;
    short         NumMeshs;
    short         NumActions;
    Mesh_t* Meshs;
    Bone_t* Bones;
    Action_t* Actions;
    Texture_t* Textures;
    GLuint* IndexTexture;

    short         NumLightMaps;  //ver1.2
    short         IndexLightMap; //ver1.2
    Bitmap_t* LightMaps;    //ver1.2

    bool          LightEnable;
    // Enhanced lighting: Blinn-Phong strength of this model's lit, non-skin meshes, declared by
    // its item model ("material.specular"); 0 = no highlight.
    float SpecularStrength = 0.f;
    // glTF metallic-roughness values declared by its item model ("material.roughness", "material.metallic") for a
    // surface shading that uses them; nothing when not declared.
    std::optional<float> Roughness;
    std::optional<float> Metallic;
    bool          ContrastEnable;
    vec3_t        BodyLight;
    int           BoneHead;
    // A Biped's head and the neck and spine bones below it (Bip01 Head, Neck, Spine1, Spine; -1 where the chain
    // stops), found when the model loads: the head's turn spreads into them (HeadTurn.h) while BoneHead is that head.
    short HeadTurnBones[4] = {-1, -1, -1, -1};
    // The Biped's ponytail root (Bip01 Ponytail1, -1: none), found when the model loads: Animation's PonytailLag
    // swings it about the head's upright, so the hair trails behind a turn.
    short PonytailBone = -1;

    int           BoneFoot[4];
    float         BodyScale;
    vec3_t        BodyOrigin;
    vec3_t        BodyAngle;
    float         BodyHeight;
    char          StreamMesh;
    char          Skin;
    bool          HideSkin;
    float         Velocity;
    unsigned short CurrentAction;
    unsigned short PriorAction;
    float         CurrentAnimation;
    short         CurrentAnimationFrame;
    int           renderCount;
    float		  fTransformedSize;

    unsigned int		m_iBMDSeqID;
    bool				bLightMap;
    bool				bOffLight;
    char				iBillType;

    bool				m_bCompletedAlloc;
    // The loaded data (meshes, bones, actions, textures) was opened by
    // another slot (ShareFrom), which also loaded its textures.
    bool m_bSharedData = false;
    // Set on every slot that uses loaded data shared with other slots (the
    // one that opened it and those that share it): the last of them to let go
    // frees the data. Empty while the data is this slot's alone.
    std::shared_ptr<const void> m_sharedDataUsers;
    // Set when the bones and meshes come from a glTF binary
    // (Render::Models::Gltf::LoadGlbIntoBmd): its Render::Models::Gltf::SkinnedModel
    // (clips, skin, joints), read through Render::Models::Gltf::SkinnedModelOf.
    // The actions stay the BMD's. Type-erased because declaring namespace
    // Render::Models in this header would hide the global Models[] from code
    // inside namespace Render.
    std::shared_ptr<const void> GltfModel;
    // The LOD of a model from a glTF binary (0: the BMD's meshes) that
    // RenderMesh and RenderBodyShadow put in their draws; set per object around
    // its draw (RenderObject) and 0 otherwise. Draws on the CPU path keep LOD 0.
    int ActiveLod = 0;

    float (*m_pCurrentBoneTransform)[3][4]; // Active bone matrix palette stored during Transform()
    bool m_LastTranslate;       // Set by Transform(): true=Translate mode (BodyOrigin/BodyScale shift world pos),
                                // false=non-Translate mode (bone matrices already encode world position)
    vec3_t m_LastLightPosition; // Set by Transform() when LightEnable: the per-body light direction
                                // vector (HighLight/BattleCastle/default variants), consumed by
                                // RenderMesh()'s GPU-skinned draw to compute per-vertex lighting
                                // in-shader instead of replaying IntensityTransform on the CPU (DXP-20).

    // DXP-20 increment 4: lazy CPU-skin materialization. TransformCheap() stashes the skin
    // request and bumps m_SkinStamp instead of eagerly filling VertexTransform/NormalTransform/
    // IntensityTransform; EnsureCpuVertices()/EnsureCpuNormals() run the deferred work on first
    // read per mesh per Transform() call. See DXP-20-inc4-plan.md.
    // mutable: several consumers (e.g. AddMeshShadowTriangles()) are const methods that only read
    // game state but still need to trigger materialization -- this is cache state, not object
    // identity, same rationale as any other lazy-init pattern behind a const accessor.
    mutable uint32_t m_SkinStamp;           // matches g_SkinStampCounter iff this BMD owns the scratch arrays right now
    mutable bool m_CpuVertsReady[MAX_MESH]; // per-mesh: VertexTransform[mesh] materialized under m_SkinStamp
    mutable bool m_CpuNormalsReady[MAX_MESH]; // per-mesh: NormalTransform/IntensityTransform[mesh] materialized under
                                              // m_SkinStamp
    float m_LastSkinScale;                    // Transform()'s `_Scale` arg, stashed for deferred materialization
    float m_LastBoneScale; // global BoneScale AT TransformCheap() time (callers mutate the global right after)

    BMD()
        : NumBones(0), NumActions(0), NumMeshs(0), Meshs(NULL), Bones(NULL), Actions(NULL), Textures(NULL),
          IndexTexture(NULL), m_pCurrentBoneTransform(nullptr), m_LastTranslate(false), m_SkinStamp(0),
          m_LastSkinScale(0.f), m_LastBoneScale(1.f)
    {
        m_LastLightPosition[0] = m_LastLightPosition[1] = m_LastLightPosition[2] = 0.f;
        for (int _i = 0; _i < MAX_MESH; _i++)
        {
            m_CpuVertsReady[_i] = false;
            m_CpuNormalsReady[_i] = false;
        }
        LightEnable = false;
        ContrastEnable = false;
        HideSkin = false;
        bLightMap = false;
        iBillType = -1;
        bOffLight = false;
        m_bCompletedAlloc = false;
    }

    ~BMD();
    //utility
    void Init(bool Dummy);
    bool Open2(const wchar_t* DirName, const wchar_t* FileName, bool bReAlloc = true);
    bool Save2(wchar_t* DirName, wchar_t* FileName);
    void Release();
    // Uses the loaded data of the model in another slot, for items that share
    // one model file (opened once). The data stays loaded until the last slot
    // that uses it lets go (Release, or opening another file), whichever slot
    // that is. The data must not be changed through one of them: every other
    // slot that shares it would change as well. Opening the file again in one
    // slot leaves the others on the old data; a shared model is reloaded
    // through ModelLoader::OpenModels. Does nothing when `owner` has no data
    // or is this slot.
    void ShareFrom(BMD& owner);
    // Swaps the loaded data (what Open2 reads, and the slots it is shared
    // with) with `other`, for the item editor, which moves a model to another
    // slot. Nothing is opened or freed; the rest stays with each slot.
    void SwapData(BMD& other);
    bool SharesData() const
    {
        return m_bSharedData;
    }
    // How many slots use the loaded data of this slot, this one included: 1
    // while the data is its own alone, 0 without data.
    long GetDataUserCount() const;
    void CreateBoundingBox();

    // The index of the bone named `name` (exactly Bone_t::Name), -1 when the
    // model has none. Looked up once per model and name: the answer is cached
    // until the model's bones change.
    int FindBone(std::string_view name) const;
    // FindBone, or the root bone 0 when the model has no bone of that name;
    // the first miss of a name per model logs one line.
    int FindBoneOrRoot(std::string_view name) const;

    bool PlayAnimation(float* AnimationFrame, float* PriorAnimationFrame, unsigned short* PriorAction, float Speed, vec3_t Origin, vec3_t Angle);
    // BoneMatrixCapacity: element count of the caller's BoneTransform buffer. The DXP-24 stale-slot
    // fill writes identity into [NumBones, BoneMatrixCapacity) so UBO-uploaded full-size palettes
    // never carry a previous model's matrices; callers passing a buffer smaller than MAX_BONES
    // (e.g. the internal new vec34_t[NumBones] scratch arrays) MUST pass their real capacity.
    void Animation(float (*BoneTransform)[3][4], float AnimationFrame, float PriorAnimationFrame,
                   unsigned short PriorAction, const vec3_t Angle, const vec3_t HeadAngle, bool Parent = false,
                   bool Translate = true, const float (*ExtParentMatrix)[4] = nullptr, short CurrentAction = -1,
                   int BoneMatrixCapacity = MAX_BONES, float PonytailLag = 0.f, float HeadTurnUp = 0.f,
                   float HeadRoll = 0.f, const PoseBlend* Blend = nullptr);
    void InterpolationTrans(float(*Mat1)[4], float(*TransMat2)[4], float _Scale);
    void Transform(float (*BoneMatrix)[3][4], const vec3_t BoundingBoxMin, const vec3_t BoundingBoxMax, OBB_t* OBB,
                   bool Translate = false, float _Scale = 0.0f);
    // DXP-20 increment 2: the state-stash + OBB-from-args portion of Transform(), without the
    // expensive per-mesh vertex/normal loop. Only equivalent to Transform() when EditFlag != 2 and
    // not a _DEBUG build -- those need the vertex-loop-derived OBB Transform() itself still computes.
    void TransformCheap(float (*BoneMatrix)[3][4], const vec3_t BoundingBoxMin, const vec3_t BoundingBoxMax, OBB_t* OBB,
                        bool Translate = false, float _Scale = 0.0f);
    // DXP-20 increment 2: skins ONE vertex from BoneMatrix, replicating Transform()'s per-vertex
    // math exactly (position only -- no normals, lighting, or bounding box). `_Scale`/`Translate`
    // must match what the caller would have passed to Transform(); BoneScale/BodyScale/BodyOrigin
    // are read as the same ambient globals/members Transform() itself reads.
    void SkinVertex(int mesh, int vertexIndex, float (*BoneMatrix)[3][4], bool Translate, float _Scale,
                    vec3_t out) const;
    // The same, from a draw's skin and where its body stands instead of the model's last Transform.
    void SkinVertex(int mesh, int vertexIndex, const Render::ModelDrawing::ModelSkin& skin, float bodyScale,
                    const float bodyOrigin[3], vec3_t out) const;
    // Batch form: skins every vertex of `mesh` into the corresponding slice of the global
    // VertexTransform[mesh] array -- the same side effect Transform()'s loop has for that one mesh,
    // without touching any other mesh or computing normals/lighting.
    void SkinVertices(int mesh, float (*BoneMatrix)[3][4], bool Translate, float _Scale) const;
    // DXP-20 increment 4: materializes VertexTransform[mesh] (mesh == -1: all meshes) from the
    // skin request stashed by the most recent TransformCheap()/Transform() call, if not already
    // materialized under the current stamp. Idempotent -- safe to call from every consumer site.
    void EnsureCpuVertices(int mesh = -1) const;
    // Same as EnsureCpuVertices, but for NormalTransform/IntensityTransform[mesh] (needs LightEnable
    // + m_LastLightPosition, both stashed by TransformCheap()).
    void EnsureCpuNormals(int mesh = -1) const;
    // For consumers (cloth sim write-back) that populate VertexTransform[mesh] themselves, outside
    // the normal skin path -- marks it "ready" under the current stamp so a later EnsureCpuVertices
    // doesn't re-skin and clobber the externally-written data.
    void MarkCpuVerticesExternallyWritten(int mesh) const;
    void TransformByObjectBone(vec3_t vResultPosition, OBJECT* pObject, int iBoneNumber, vec3_t vRelativePosition = NULL);
    void TransformByBoneMatrix(vec3_t vResultPosition, float(*BoneMatrix)[4], vec3_t vWorldPosition = NULL, vec3_t vRelativePosition = NULL);
    void TransformPosition(float(*Matrix)[4], vec3_t Position, vec3_t WorldPosition, bool Translate = false);
    void RotationPosition(float(*Matrix)[4], vec3_t Position, vec3_t WorldPosition);

public:
    void AnimationTransformWithAttachHighModel_usingGlobalTM(
        OBJECT* oHighHierarchyModel,
        BMD* bmdHighHierarchyModel,
        int iBoneNumberHighHierarchyModel,
        vec3_t& vOutPosHighHiearachyModelBone,
        vec3_t* arrOutSetfAllBonePositions,
        bool bApplyTMtoVertices);

    void AnimationTransformWithAttachHighModel(
        OBJECT* oHighHierarchyModel,
        BMD* bmdHighHierarchyModel,
        int iBoneNumberHighHierarchyModel,
        vec3_t& vOutPosHighHiearachyModelBone,
        vec3_t* arrOutSetfAllBonePositions);

    void AnimationTransformOnlySelf(vec3_t* arrOutSetfAllBonePositions,
        const OBJECT* oSelf);

    void AnimationTransformOnlySelf(vec3_t* arrOutSetfAllBonePositions,
        const vec3_t& v3Angle,
        const vec3_t& v3Position,
        const float& fScale,
        OBJECT* oRefAnimation = NULL,
        const float fFrameArea = -1.0f,
        const float fWeight = -1.0f);

    void Lighting(float*, Light_t*, vec3_t, vec3_t);
    void Chrome(float*, int, vec3_t);

    //render
    void RenderObjectBoundingBox();
    void BeginRender(float) const;
    void EndRender() const;

    void SpawnMeshEffects(int i, int iType, int iSubType = 0, vec3_t Angle = 0, VOID* obj = NULL);

    void RenderMesh(int meshIndex, int renderFlags, float alpha = 1.f, int blendMeshIndex = -1, float blendMeshAlpha = 1.f, float blendMeshTextureCoordU = 0.f, float blendMeshTextureCoordV = 0.f, int textureIndex = -1);
    // The skinning the last Transform() set up, as RenderMesh and RenderBodyShadow put it in their draws.
    [[nodiscard]] Render::ModelDrawing::ModelSkin CurrentSkin() const;
    // The default drawer's draw of one mesh (Render/Models/ModelDraw.h).
    void DrawMesh(const Render::ModelDrawing::MeshDraw& draw) const;
    // The mesh a draw shows, or nullptr when the draw shows nothing; textureIndex and texture get what it shows.
    [[nodiscard]] Mesh_t* DrawnMesh(const Render::ModelDrawing::MeshDraw& draw, int& textureIndex,
                                    BITMAP_t*& texture) const;
    // Whether a draw is a faded bright or chrome pass that dims the model's light, for it and the meshes after it.
    [[nodiscard]] bool DimsLight(const Render::ModelDrawing::MeshDraw& draw) const;
    // Whether DrawMesh draws the mesh with vertices skinned on the CPU (not on the GPU, and not nothing);
    // readsNormals gets whether it reads their normals too (for its light, chrome or wave).
    [[nodiscard]] bool DrawsOnCpu(const Render::ModelDrawing::MeshDraw& draw, bool& readsNormals) const;
    void BeginRenderCoinHeap();
    int AddToCoinHeap(int coinIndex, int target_vertex_index);
    void EndRenderCoinHeap(int coinCount);

    void RenderBody(int RenderFlag, float Alpha = 1.f, int BlendMesh = -1, float BlendMeshLight = 1.f, float BlendMeshTexCoordU = 0.f, float BlendMeshTexCoordV = 0.f, int HiddenMesh = -1, int Texture = -1);
    // RenderBody's rules for one mesh, for looks that draw the meshes one by one. Hidden: by its texture script
    // (_H) or as `hiddenMesh`.
    [[nodiscard]] bool IsMeshHidden(int mesh, int hiddenMesh) const;
    // Glowing: by its texture script (_R), or as `blendMesh`.
    [[nodiscard]] bool IsMeshGlowing(int mesh, int blendMesh) const;
    // Draws one mesh as RenderBody does: a mesh that glows by its texture script blends itself, and a shadow
    // script (_DC, _DT) adds its shadow pass.
    void RenderScriptedMesh(int mesh, int renderFlag, float alpha, int blendMesh, float blendMeshLight,
                            float blendMeshTexCoordU, float blendMeshTexCoordV, int texture = -1);
    void RenderBodyShadow(int blendMesh = -1, int hiddenMesh = -1, int startMeshNumber = -1,
        int endMeshNumber = -1, void* pClothes = nullptr, int clothesCount = 0, float alpha = 1.f);
    // Moves a skinned position onto the ground for the planar shadow (with `context`).
    using ShadowProjection = void (*)(float position[3], const void* context);
    // The planar shadow of model file mesh `mesh` (BMD::GltfModel) at the LOD
    // of `draw` (the LODs share the skin), placed by `draw`:
    // `vertices` gets its vertices, each skinned once (LOD 0: those of
    // ShadowVertices; a coarser LOD: its own vertices with
    // the same arithmetic) and projected once; `indices` its triangles' corners
    // in triangle order, as indices into `vertices`. Both are replaced; both
    // empty for a mesh the LOD does not draw. With a pure `project` the corners
    // equal those of projecting every corner, as AddMeshShadowTriangles does for
    // a BMD.
    void ProjectWeightedShadowMesh(const Render::ModelDrawing::ShadowDraw& draw, int mesh, ShadowProjection project,
                                   const void* context, std::vector<std::array<float, 3>>& vertices,
                                   std::vector<std::uint32_t>& indices) const;
    // The default drawer's draw of a shadow (Render/Models/ModelDraw.h).
    void DrawShadow(const Render::ModelDrawing::ShadowDraw& draw) const;

    void SetBodyLight(vec3_t right) { VectorCopy(right, BodyLight); }

    bool LightMapEnable;
    bool CollisionDetectLineToMesh(vec3_t, vec3_t, bool Collision = true, int Mesh = -1, int Triangle = -1);
    void CreateLightMapSurface(Light_t*, Mesh_t*, int, int, int, int, int, int, vec3_t, vec3_t, int);
    void CreateLightMaps();
    void BindLightMaps();
    void ReleaseLightMaps();

    //#ifdef USE_SHADOWVOLUME
    void FindNearTriangle(void);

    void FindTriangleForEdge(int iMesh, int iTri, int iIndex11);
    //#endif //USE_SHADOWVOLUME
private:
    BMD(const BMD& b);

    void ClaimSkinStamp() const;
    // A name FindBone looked up: its bone (-1: none) and whether FindBoneOrRoot logged the miss.
    struct BoneLookupEntry
    {
        std::string name;
        int index = -1;
        bool missLogged = false;
    };
    BoneLookupEntry& LookupBone(std::string_view name) const;

    // FindBone's cache, valid for the bones it was made from.
    mutable const Bone_t* m_boneLookupBones = nullptr;
    mutable short m_boneLookupBoneCount = 0;
    mutable std::vector<BoneLookupEntry> m_boneLookup;
    // The shadow streams the renderer keeps for the meshes of this slot.
    void ReleaseShadowStreams();

    void AddClothesShadowTriangles(std::span<const Render::ModelDrawing::ClothShadow> clothes,
                                   const mu::ShadowProjection& projection, std::uint32_t color) const;
    // Whether VertexTransform[mesh] holds this model's vertices now: skinned on the CPU, or written by the cloth.
    [[nodiscard]] bool OwnsCpuVertices(int mesh) const;
    // Whether a shadow casts a mesh's own CPU vertices instead of skinning it on the GPU.
    [[nodiscard]] bool ShadowOwnsVertices(const Render::ModelDrawing::ShadowDraw& draw, int mesh) const;
    // The vertices a shadow casts for a mesh: as taken for the draw, else the model's own CPU vertices, else the
    // mesh skinned from the draw's skin without writing the scratch (valid until the next call).
    [[nodiscard]] const vec3_t* ShadowVertices(const Render::ModelDrawing::ShadowDraw& draw, int mesh) const;
    void AddMeshShadowTriangles(const Render::ModelDrawing::ShadowDraw& draw, int blendMesh, int hiddenMesh,
                                int startMesh, int endMesh, const mu::ShadowProjection& projection,
                                std::uint32_t color) const;
    // The same shadow from a cached rest-pose stream skinned on the GPU; false leaves it to the CPU.
    [[nodiscard]] bool RenderGpuMeshShadow(const Render::ModelDrawing::ShadowDraw& draw, int startMesh, int endMesh,
                                           const mu::ShadowProjection& projection, std::uint32_t color) const;
    // AddMeshShadowTriangles of a model file: the meshes' shadows
    // (ProjectWeightedShadowMesh) drawn indexed, in mesh and triangle order.
    void AddWeightedMeshShadowTriangles(const Render::ModelDrawing::ShadowDraw& draw, int startMesh, int endMesh,
                                        const mu::ShadowProjection& projection, std::uint32_t color) const;
    // A model file's shadow, each mesh from the mesh its body draw caches on the GPU; a mesh the GPU cannot
    // draw gets its CPU shadow (AddWeightedMeshShadowTriangles).
    void RenderWeightedMeshShadow(const Render::ModelDrawing::ShadowDraw& draw, int startMesh, int endMesh,
                                  const mu::ShadowProjection& projection, std::uint32_t color) const;
};

extern BMD* Models;
extern BMD* ModelsDump;
extern float BoneTransform[MAX_BONES][3][4];
extern vec3_t VertexTransform[MAX_MESH][MAX_VERTICES];
extern vec3_t NormalTransform[MAX_MESH][MAX_VERTICES];
extern vec3_t LightTransform[MAX_MESH][MAX_VERTICES];
extern float  IntensityTransform[MAX_MESH][MAX_VERTICES];
extern float g_chrome[MAX_VERTICES][2];

#endif
