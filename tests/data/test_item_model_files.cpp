#include "stdafx.h"

#include "doctest.h"

#include "ItemModelDatabaseScope.h"
#include "TestFiles.h"
#include "TestModelSlots.h"
#include "../render/BmdModulusTestEncryption.h"

#include "Data/DataHandler/ItemData/ItemJsonStorage.h"
#include "Data/DataHandler/ItemData/ItemModelLoader.h"
#include "Data/DataHandler/LoadData.h"
#include "Data/DataHandler/LookData/LookDataHandler.h"
#include "Data/GameData/EffectData/GlowColorList.h"
#include "Data/GameData/EffectData/GlowColors.h"
#include "Data/GameData/ItemData/ItemDataValidation.h"
#include "Data/GameData/ItemData/ItemModelDatabase.h"
#include "Data/GameData/ItemData/ItemModelGlowJson.h"
#include "Data/GameData/ItemData/ItemModelJsonFormat.h"
#include "Data/GameData/ItemData/ItemModelSlots.h"
#include "Data/GameData/ItemData/PartModelSlots.h"
#include "Data/GameData/ItemData/ItemTextureFiles.h"
#include "Data/GameData/ItemData/ItemType.h"
#include "Data/GameData/LookData/LookStore.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzOpenData.h"
#include "GameLogic/Social/MonkSystem.h"
#include "Render/Items/ItemDisplay.h"
#include "Render/Items/ItemEffects.h"
#include "Render/Items/ItemGlow.h"
#include "Render/Items/ItemModelLookup.h"
#include "Render/Items/ItemRenderStyles.h"
#include "Render/Models/BmdModulusCipher.h"
#include "Render/Models/ZzzBMD.h"
#ifdef _EDITOR
#include "UI/ItemTools/ItemHeldByCharacter.h"
#endif

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace Data::Items;

// These tests read the item models shipped in src/bin/Data, so broken model
// data is caught before it is merged.
namespace
{
const std::filesystem::path DataDirectory = MU_TEST_DATA_DIR;
const std::filesystem::path ClientDirectory = DataDirectory.parent_path();
const std::filesystem::path ModelDirectory = DataDirectory / "Items" / "Models";

const ItemModelDefinition* FindModel(const std::vector<ItemModelDefinition>& models, int group, int number)
{
    const auto found = std::find_if(models.begin(), models.end(), [&](const ItemModelDefinition& model) {
        return model.group == group && model.number == number;
    });
    return found != models.end() ? &*found : nullptr;
}

// The render styles and effects of Data/Effects in g_LookStore while it lives, as the game loads them before
// the item models; the moved looks are no longer in code.
struct ShippedRenderStylesScope
{
    ShippedRenderStylesScope()
    {
        for (const Data::Looks::LookKind kind : {Data::Looks::LookKind::RenderStyle, Data::Looks::LookKind::Effect})
        {
            Data::Looks::RenderStylesLoadResult result = Data::Looks::LoadLookFile(DataDirectory / "Effects", kind);
            REQUIRE_FALSE(HasFatal(result.issues));
            Data::Looks::g_LookStore.SetLooks(kind, std::move(result.looks));
        }
    }
    ~ShippedRenderStylesScope()
    {
        Data::Looks::g_LookStore.SetRenderStyles({});
        Data::Looks::g_LookStore.SetEffects({});
    }
    ShippedRenderStylesScope(const ShippedRenderStylesScope&) = delete;
    ShippedRenderStylesScope& operator=(const ShippedRenderStylesScope&) = delete;
};

const ItemModelDataLoadResult& ShippedModels()
{
    static const ItemModelDataLoadResult result = LoadItemModelDataDirectory(ModelDirectory);
    return result;
}

// The models need the entries of their numbers in the item files to be saved.
const ItemDataLoadResult& ShippedItems()
{
    static const ItemDataLoadResult result = LoadItemDataDirectory(DataDirectory / "Items");
    return result;
}

using GlowLevels = std::array<int, ItemGlow::ItemLevelCount>;

GlowLevels SameGlowLevel(int level)
{
    GlowLevels levels{};
    levels.fill(level);
    return levels;
}

const GlowColorsLoadResult& ShippedGlowColors()
{
    static const GlowColorsLoadResult result = LoadGlowColorsFile(DataDirectory / "Effects" / "GlowColors.json");
    return result;
}

std::string ToLower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return text;
}

// The file the game reads for a texture of a model, in lower case. Empty for
// textures the game does not load: hidden ones and other file types.
std::string GetStoredTextureName(const std::string& texture)
{
    if (IsHiddenTexture(texture))
    {
        return {};
    }
    return ToLower(GetStoredTextureFileName(texture).value_or(""));
}

// The files of a folder below Data/ in lower case, because the game finds
// textures regardless of upper and lower case.
const std::set<std::string>& GetFolderFiles(const std::string& folder)
{
    static std::map<std::string, std::set<std::string>> cache;
    auto [entry, inserted] = cache.try_emplace(folder);
    if (inserted)
    {
        for (const auto& file : std::filesystem::directory_iterator(DataDirectory / folder))
        {
            entry->second.insert(ToLower(file.path().filename().string()));
        }
    }
    return entry->second;
}

bool IsInFolders(const std::string& storedName, const std::vector<std::string>& folders)
{
    return std::any_of(folders.begin(), folders.end(),
                       [&](const std::string& folder) { return GetFolderFiles(folder).contains(storedName); });
}

std::unique_ptr<BMD> OpenModelFile(const ItemModelDefinition& model)
{
    const std::filesystem::path path = ClientDirectory / model.file;
    const std::wstring folder = path.parent_path().wstring() + L"/";
    auto bmd = std::make_unique<BMD>();
    REQUIRE(bmd->Open2(folder.c_str(), path.filename().wstring().c_str()));
    return bmd;
}

// The texture names of the meshes of the model file.
std::vector<std::string> ReadMeshTextures(const ItemModelDefinition& model)
{
    const std::unique_ptr<BMD> bmd = OpenModelFile(model);
    std::vector<std::string> textures;
    for (int mesh = 0; mesh < bmd->NumMeshs; ++mesh)
    {
        textures.emplace_back(bmd->Textures[mesh].FileName);
    }
    return textures;
}

// The textures of the model that none of its texture folders has.
std::vector<std::string> FindTexturesOutsideFolders(const ItemModelDefinition& model)
{
    const std::vector<std::string> textures = ReadMeshTextures(model);
    std::vector<std::string> missing;
    for (size_t mesh = 0; mesh < textures.size(); ++mesh)
    {
        const std::string& texture = textures[mesh];
        const std::string storedName = GetStoredTextureName(texture);
        if (!storedName.empty() && !IsInFolders(storedName, model.textureFolders))
        {
            missing.push_back("mesh " + std::to_string(mesh) + ": " + texture);
        }
    }
    return missing;
}
} // namespace

TEST_CASE("Shipped item models load without problems [data][items]")
{
    const ItemModelDataLoadResult& result = ShippedModels();

    for (const ItemDataIssue& issue : result.issues)
    {
        INFO(issue.ToString());
        CHECK(false);
    }
    CHECK(result.models.size() > 850);
}

// The shipped files are in the format the writer produces (sorted, fixed
// field order), so the item editor's save leaves the models it did not move
// as they are.
TEST_CASE("Shipped item model files are in the written format [data][items]")
{
    for (int group = 0; group < MAX_ITEM_TYPE; ++group)
    {
        const std::string fileName = GetItemGroupFileName(group);
        INFO(fileName);
        CHECK(WriteItemModelGroupJson(group, ShippedModels().models) ==
              TestFiles::ReadWholeFile(ModelDirectory / fileName));
    }
    CHECK(WriteSharedItemModelsJson(ShippedModels().sharedModels) ==
          TestFiles::ReadWholeFile(ModelDirectory / SharedItemModelsFileName));
    // The item editor writes the glow colors too.
    CHECK(Data::Effects::WriteGlowColorsJson(ShippedGlowColors().colors) ==
          TestFiles::ReadWholeFile(DataDirectory / "Effects" / "GlowColors.json"));
}

// The item editor saves the model files from the item model database, with
// the items.
TEST_CASE("Saving the shipped item models from the model database gives the shipped files [data][items]")
{
    ItemModelDatabase database;
    database.Build(ShippedModels().models, Data::Effects::GlowColorList{});
    const ItemDataLoadResult items = LoadItemDataDirectory(DataDirectory / "Items");
    REQUIRE_FALSE(HasFatal(items.issues));
    const std::filesystem::path folder =
        std::filesystem::temp_directory_path() / ("mu_test_item_models_" + std::to_string(std::random_device{}()));
    ItemGroupSet allGroups;
    allGroups.set();

    std::vector<ItemDataIssue> issues;
    CHECK(SaveItemAndModelDataDirectories(folder / "Items", items.items,
                                          {folder / "Models", database.GetAllSlots(), allGroups},
                                          issues) == ItemDataSaveResult::Saved);
    CHECK(issues.empty());
    for (int group = 0; group < MAX_ITEM_TYPE; ++group)
    {
        const std::string fileName = GetItemGroupFileName(group);
        INFO(fileName);
        CHECK(TestFiles::ReadWholeFile(folder / "Models" / fileName) ==
              TestFiles::ReadWholeFile(ModelDirectory / fileName));
    }
    CHECK_FALSE(std::filesystem::exists(folder / "Models" / SharedItemModelsFileName));

    std::error_code ignored;
    std::filesystem::remove_all(folder, ignored);
}

// The item editor writes the shared model file when a shared model changed.
TEST_CASE("Saving writes the shared model file only when it changed [data][items]")
{
    ItemModelDatabase database;
    database.Build(ShippedModels().models, Data::Effects::GlowColorList{});
    const std::filesystem::path folder =
        std::filesystem::temp_directory_path() / ("mu_test_item_models_" + std::to_string(std::random_device{}()));
    ItemModelSave models{folder / "Models", database.GetAllSlots(), {}, ShippedModels().sharedModels, false};

    std::vector<ItemDataIssue> issues;
    CHECK(SaveItemAndModelDataDirectories(folder / "Items", ShippedItems().items, models, issues) ==
          ItemDataSaveResult::Saved);
    CHECK_FALSE(std::filesystem::exists(folder / "Models" / SharedItemModelsFileName));

    models.sharedModelsChanged = true;
    CHECK(SaveItemAndModelDataDirectories(folder / "Items", ShippedItems().items, models, issues) ==
          ItemDataSaveResult::Saved);
    CHECK(TestFiles::ReadWholeFile(folder / "Models" / SharedItemModelsFileName) ==
          TestFiles::ReadWholeFile(ModelDirectory / SharedItemModelsFileName));

    std::error_code ignored;
    std::filesystem::remove_all(folder, ignored);
}

// The item editor writes the model files of the groups whose models it moved;
// the others keep what this client does not read from them.
TEST_CASE("Saving writes only the model files of the given groups [data][items]")
{
    ItemModelDatabase database;
    database.Build(ShippedModels().models, Data::Effects::GlowColorList{});
    const std::filesystem::path folder =
        std::filesystem::temp_directory_path() / ("mu_test_item_models_" + std::to_string(std::random_device{}()));
    constexpr int SavedGroup = 4;
    ItemGroupSet groups;
    groups.set(SavedGroup);

    std::vector<ItemDataIssue> issues;
    CHECK(SaveItemAndModelDataDirectories(folder / "Items", ShippedItems().items,
                                          {folder / "Models", database.GetAllSlots(), groups},
                                          issues) == ItemDataSaveResult::Saved);
    for (int group = 0; group < MAX_ITEM_TYPE; ++group)
    {
        const std::string fileName = GetItemGroupFileName(group);
        INFO(fileName);
        CHECK(std::filesystem::exists(folder / "Models" / fileName) == (group == SavedGroup));
    }

    std::error_code ignored;
    std::filesystem::remove_all(folder, ignored);
}

// A model file is opened once: a file that several items use is a shared
// model, and no two shared models have the same file.
TEST_CASE("Every model file that several items use is a shared model [data][items]")
{
    std::map<std::string, std::vector<const ItemModelDefinition*>> itemsOfFile;
    for (const ItemModelDefinition& model : ShippedModels().models)
    {
        itemsOfFile[model.file].push_back(&model);
    }
    for (const auto& [file, items] : itemsOfFile)
    {
        if (items.size() < 2)
        {
            continue;
        }
        for (const ItemModelDefinition* model : items)
        {
            INFO("(" << model->group << "," << model->number << ") " << file);
            CHECK_FALSE(model->model.empty());
            CHECK(model->model == items.front()->model);
        }
    }

    std::set<std::string> sharedFiles;
    for (const SharedItemModel& shared : ShippedModels().sharedModels)
    {
        INFO(shared.name << " " << shared.file);
        CHECK(sharedFiles.insert(shared.file).second);
    }
    CHECK(ShippedModels().sharedModels.size() == 34);

    const ItemModelDefinition* parchment = FindModel(ShippedModels().models, 15, 19);
    REQUIRE(parchment != nullptr);
    CHECK(parchment->model == "skillParchment");
    CHECK(parchment->file == "Data/Item/rollofpaper.bmd");
    CHECK(parchment->textureFolders == std::vector<std::string>{"Item"});
}

namespace
{
// A model folder whose files are written by the test.
class TemporaryModelFolder
{
public:
    TemporaryModelFolder()
        // CTest runs the test cases as parallel processes; each needs its own folder.
        : m_directory(std::filesystem::temp_directory_path() /
                      ("mu_test_item_models_" + std::to_string(std::random_device{}())))
    {
        std::filesystem::remove_all(m_directory);
        std::filesystem::create_directories(m_directory);
    }

    ~TemporaryModelFolder()
    {
        std::error_code ignored;
        std::filesystem::remove_all(m_directory, ignored);
    }

    void Write(const std::string& fileName, const std::string& text) const
    {
        std::ofstream(m_directory / fileName, std::ios::binary) << text;
    }

    const std::filesystem::path& Directory() const
    {
        return m_directory;
    }

private:
    std::filesystem::path m_directory;
};
} // namespace

// Windows does not tell the case of file names apart, so the shared model
// file is found whatever its case. Errors of an item name its group file.
TEST_CASE("The shared model file is found in any case, and item errors name their group file [data][items]")
{
    TemporaryModelFolder folder;
    folder.Write("Group15_Etc.json",
                 R"({"formatVersion": 1, "group": 15, "models": [{"number": 19, "model": "skillParchment"},
                                                                  {"number": 20, "model": "ring"}]})");
    folder.Write(
        "sharedModels.json",
        R"({"formatVersion": 1, "models": [{"name": "skillParchment", "file": "Data/Item/rollofpaper.bmd"}]})");

    const ItemModelDataLoadResult result = LoadItemModelDataDirectory(folder.Directory());

    REQUIRE(result.issues.size() == 1);
    CHECK(result.issues[0].source == "Group15_Etc.json");
    CHECK(result.issues[0].number == 20);
    CHECK(result.issues[0].field == "model");
    REQUIRE(result.sharedModels.size() == 1);
    const ItemModelDefinition* parchment = FindModel(result.models, 15, 19);
    REQUIRE(parchment != nullptr);
    CHECK(parchment->file == "Data/Item/rollofpaper.bmd");
}

// Items of a shared model use the data of the slot that opened it; a slot
// that lets go of it leaves the data to the others.
TEST_CASE("A model slot can share the loaded data of another one [data][items]")
{
    const ItemModelDefinition* parchment = FindModel(ShippedModels().models, 15, 19);
    REQUIRE(parchment != nullptr);
    const std::unique_ptr<BMD> owner = OpenModelFile(*parchment);
    owner->BodyScale = 2.f;

    {
        BMD user;
        user.BodyScale = 1.f;
        user.ShareFrom(*owner);
        CHECK(user.SharesData());
        CHECK_FALSE(owner->SharesData());
        CHECK(user.Meshs == owner->Meshs);
        CHECK(user.Bones == owner->Bones);
        CHECK(user.Actions == owner->Actions);
        CHECK(user.IndexTexture == owner->IndexTexture);
        CHECK(user.NumMeshs == owner->NumMeshs);
        CHECK(user.NumBones == owner->NumBones);
        CHECK(user.NumActions == owner->NumActions);
        CHECK(std::string(user.Name) == owner->Name);
        // The rest of the slot stays its own, set like after opening a file.
        CHECK(user.BodyScale == 1.f);
        CHECK(user.BoneHead == -1);
        CHECK(user.StreamMesh == -1);

        user.Release();
        CHECK_FALSE(user.SharesData());
        CHECK(user.Meshs == nullptr);
        CHECK(user.NumMeshs == 0);

        user.ShareFrom(*owner);
    } // The user is destroyed without freeing the data.

    REQUIRE(owner->Meshs != nullptr);
    CHECK(owner->NumMeshs > 0);
    CHECK(owner->Meshs[0].NumVertices > 0);
}

// The slot that opened the data can let go first (or open another file); the
// data stays for the slots that share it, and the last of them frees it.
TEST_CASE("Shared model data stays loaded until the last slot lets go [data][items]")
{
    const ItemModelDefinition* parchment = FindModel(ShippedModels().models, 15, 19);
    REQUIRE(parchment != nullptr);
    const std::unique_ptr<BMD> owner = OpenModelFile(*parchment);
    const short meshCount = owner->NumMeshs;
    BMD first;
    BMD second;
    CHECK(owner->GetDataUserCount() == 1);
    first.ShareFrom(*owner);
    second.ShareFrom(*owner);
    CHECK(owner->GetDataUserCount() == 3);

    owner->Release();
    CHECK(owner->Meshs == nullptr);
    CHECK(owner->GetDataUserCount() == 0);
    CHECK(first.GetDataUserCount() == 2);
    REQUIRE(first.Meshs != nullptr);
    CHECK(first.NumMeshs == meshCount);
    CHECK(first.Meshs[0].NumVertices > 0);

    // Opening the file again gives the slot data of its own.
    const std::filesystem::path file = ClientDirectory / parchment->file;
    const std::wstring folder = file.parent_path().wstring() + L"/";
    REQUIRE(owner->Open2(folder.c_str(), file.filename().wstring().c_str()));
    CHECK(owner->Meshs != first.Meshs);
    CHECK_FALSE(owner->SharesData());
    CHECK(owner->GetDataUserCount() == 1);

    first.Release();
    CHECK(second.GetDataUserCount() == 1);
    REQUIRE(second.Meshs != nullptr);
    CHECK(second.Meshs[0].NumVertices > 0);
    // The last user frees the data and no longer counts as sharing.
    second.Release();
    CHECK(second.Meshs == nullptr);
    CHECK_FALSE(second.SharesData());
    CHECK(second.GetDataUserCount() == 0);
}

// Sharing needs data, and a slot cannot share with itself.
TEST_CASE("A model slot does not share missing data or its own [data][items]")
{
    const ItemModelDefinition* parchment = FindModel(ShippedModels().models, 15, 19);
    REQUIRE(parchment != nullptr);
    const std::unique_ptr<BMD> owner = OpenModelFile(*parchment);
    owner->ShareFrom(*owner);
    CHECK_FALSE(owner->SharesData());
    CHECK(owner->GetDataUserCount() == 1);
    REQUIRE(owner->Meshs != nullptr);

    BMD empty;
    BMD user;
    user.ShareFrom(empty);
    CHECK_FALSE(user.SharesData());
    CHECK(user.GetDataUserCount() == 0);
    CHECK(empty.GetDataUserCount() == 0);
}

namespace
{
// The game's model slots for a test, and the item model database emptied
// again at its end.
class TestItemModelSlots
{
public:
    TestItemModelSlots() = default;

    ~TestItemModelSlots()
    {
        g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
        // Problems a failed check left behind do not reach the next test.
        ModelLoader::TakeProblemMessage();
    }

    TestItemModelSlots(const TestItemModelSlots&) = delete;
    TestItemModelSlots& operator=(const TestItemModelSlots&) = delete;

private:
    TestModelSlots m_slots;
};

// An item of a shared model, with the file filled in like the loading does.
// The path is absolute, so the test does not depend on the working folder.
ItemModelDefinition MakeSharedModelItem(int number, const std::string& model, const std::string& file)
{
    ItemModelDefinition item;
    item.group = 15;
    item.number = number;
    item.model = model;
    item.file = (ClientDirectory / file).generic_string();
    item.textureFolders = {"Item"};
    return item;
}
} // namespace

TEST_CASE("The first item of a shared model opens its file and the others share it [data][items]")
{
    TestItemModelSlots slots;
    const std::vector<ItemModelDefinition> models{
        MakeSharedModelItem(19, "skillParchment", "Data/Item/rollofpaper.bmd"),
        MakeSharedModelItem(20, "skillParchment", "Data/Item/rollofpaper.bmd"),
        MakeSharedModelItem(21, "missingModel", "Data/Item/NoSuchModel.bmd"),
        MakeSharedModelItem(22, "missingModel", "Data/Item/NoSuchModel.bmd"),
    };
    g_ItemModelDatabase.Build(models, Data::Effects::GlowColorList{});

    ModelLoader::OpenModels({});

    const BMD& opener = Models[ToModelSlot(MakeItemType(15, 19))];
    const BMD& sharer = Models[ToModelSlot(MakeItemType(15, 20))];
    REQUIRE(opener.NumMeshs > 0);
    CHECK_FALSE(opener.SharesData());
    CHECK(sharer.SharesData());
    CHECK(sharer.Meshs == opener.Meshs);
    CHECK(sharer.NumMeshs == opener.NumMeshs);
    // A shared model whose file is missing is reported for each of its items.
    CHECK(Models[ToModelSlot(MakeItemType(15, 22))].NumMeshs == 0);
    const std::string message = ModelLoader::TakeProblemMessage();
    CHECK(message.find("(15,21)") != std::string::npos);
    CHECK(message.find("(15,22)") != std::string::npos);
    CHECK(message.find("(15,19)") == std::string::npos);
    CHECK(message.find("(15,20)") == std::string::npos);
}

// OpenItems makes mesh 2 of the Grand Soul pants the grid their cloth moves; a
// model opened again is as its file has it, and the item editor makes it the
// grid again after their slot took other data (PrepareClothMeshes).
TEST_CASE("The Grand Soul pants' mesh is the cloth grid again after their model is opened again [data][items]")
{
    TestItemModelSlots slots;
    ItemModelDefinition grandSoul;
    grandSoul.group = 9;
    grandSoul.number = 18;
    grandSoul.file = (ClientDirectory / "Data/Player/t_PantMale19.bmd").generic_string();
    grandSoul.textureFolders = {"Player"};
    g_ItemModelDatabase.Build(std::vector<ItemModelDefinition>{grandSoul}, Data::Effects::GlowColorList{});
    ModelLoader::OpenModels({});
    const BMD& pants = Models[MODEL_GRAND_SOUL_PANTS];
    REQUIRE(pants.NumMeshs > 2);
    REQUIRE(pants.Meshs[2].NumTriangles > 1);
    const auto triangle = [&](int index)
    {
        const short* vertices = pants.Meshs[2].Triangles[index].VertexIndex;
        return std::array<short, 3>{vertices[0], vertices[1], vertices[2]};
    };
    // The first quad of the cloth's 5 by 8 grid (CPhysicsClothMesh::Create).
    const auto isGrid = [&]
    { return triangle(0) == std::array<short, 3>{0, 1, 5} && triangle(1) == std::array<short, 3>{1, 6, 5}; };
    REQUIRE_FALSE(isGrid());
    const std::array<short, 3> fileTriangle = triangle(0);

    // The cloth it makes to rebuild the mesh hangs on the hero.
    CHARACTER* const previousHero = Hero;
    const std::unique_ptr<CHARACTER> hero = std::make_unique<CHARACTER>();
    Hero = hero.get();
    PrepareGrandSoulPantsClothMesh();
    CHECK(isGrid());

    const int itemTypes[] = {ITEM_GRAND_SOUL_PANTS};
    ModelLoader::ReopenModels(itemTypes, {});
    CHECK(triangle(0) == fileTriangle);
#ifdef _EDITOR
    // Only when their slot is among the changed ones.
    const int otherTypes[] = {ITEM_DIVINE_PANTS, MakeItemType(9, 100)};
    MuEditor::Items::PrepareClothMeshes(otherTypes);
    CHECK(triangle(0) == fileTriangle);
    MuEditor::Items::PrepareClothMeshes(itemTypes);
#else
    PrepareGrandSoulPantsClothMesh();
#endif
    CHECK(isGrid());
    Hero = previousHero;
}

// The item editor moves an item's model with the item: the model data and the
// opened model change slots, nothing is opened again.
TEST_CASE("The item model database sets and removes single models [data][items]")
{
    ItemModelDatabaseScope restoreModels;
    Data::Effects::GlowColorList colors;
    const std::vector<Data::Effects::GlowColor> colorList = {{"red", {1.0, 0.0, 0.0}}};
    colors.Build(colorList);
    g_ItemModelDatabase.Build({}, colors);
    const int version = g_ItemModelDatabase.GetVersion();

    ItemModelDefinition sword;
    sword.group = 0;
    sword.number = 7;
    sword.file = "Data/Item/Sword08.bmd";
    sword.glow.color = "red";
    g_ItemModelDatabase.Set(sword, colors);
    const int swordType = MakeItemType(0, 7);
    REQUIRE(g_ItemModelDatabase.Find(swordType) != nullptr);
    CHECK(*g_ItemModelDatabase.Find(swordType) == sword);
    CHECK(g_ItemModelDatabase.FindGlowColors(swordType)->color == std::array<float, 3>{1.0f, 0.0f, 0.0f});
    CHECK(g_ItemModelDatabase.GetModelCount() == 1);
    CHECK(g_ItemModelDatabase.GetVersion() != version);

    // Setting it again replaces it and does not count it twice.
    sword.file = "Data/Item/Sword09.bmd";
    g_ItemModelDatabase.Set(sword, colors);
    CHECK(g_ItemModelDatabase.Find(swordType)->file == "Data/Item/Sword09.bmd");
    CHECK(g_ItemModelDatabase.GetModelCount() == 1);

    // An entry without a file and a shared model empties the slot.
    ItemModelDefinition empty;
    empty.group = 0;
    empty.number = 7;
    g_ItemModelDatabase.Set(empty, colors);
    CHECK(g_ItemModelDatabase.Find(swordType) == nullptr);
    CHECK(g_ItemModelDatabase.GetModelCount() == 0);

    g_ItemModelDatabase.Set(sword, colors);
    g_ItemModelDatabase.Remove(swordType);
    CHECK(g_ItemModelDatabase.Find(swordType) == nullptr);
    CHECK(g_ItemModelDatabase.FindGlowColors(swordType) == nullptr);
    CHECK(g_ItemModelDatabase.GetModelCount() == 0);
}

TEST_CASE("The item model database keeps the shared models [data][items]")
{
    ItemModelDatabaseScope restoreModels;
    g_ItemModelDatabase.SetSharedModels(ShippedModels().sharedModels);
    REQUIRE(g_ItemModelDatabase.GetSharedModels().size() == ShippedModels().sharedModels.size());
    const SharedItemModel& first = ShippedModels().sharedModels.front();
    REQUIRE(g_ItemModelDatabase.FindSharedModel(first.name) != nullptr);
    CHECK(*g_ItemModelDatabase.FindSharedModel(first.name) == first);
    CHECK(g_ItemModelDatabase.FindSharedModel("noSuchModel") == nullptr);

    const int version = g_ItemModelDatabase.GetVersion();
    SharedItemModel changed = first;
    changed.file = "Data/Item/Other.bmd";
    g_ItemModelDatabase.SetSharedModel(changed);
    CHECK(g_ItemModelDatabase.FindSharedModel(first.name)->file == "Data/Item/Other.bmd");
    CHECK(g_ItemModelDatabase.GetSharedModels().size() == ShippedModels().sharedModels.size());
    CHECK(g_ItemModelDatabase.GetVersion() != version);

    SharedItemModel added{"newModel", "Data/Item/New.bmd", {"Item"}, {}};
    g_ItemModelDatabase.SetSharedModel(added);
    CHECK(g_ItemModelDatabase.GetSharedModels().size() == ShippedModels().sharedModels.size() + 1);
    g_ItemModelDatabase.RemoveSharedModel("newModel");
    CHECK(g_ItemModelDatabase.FindSharedModel("newModel") == nullptr);
    CHECK(g_ItemModelDatabase.GetSharedModels().size() == ShippedModels().sharedModels.size());
}

TEST_CASE("The models of items are opened again as the model database has them now [data][items]")
{
    TestItemModelSlots slots;
    const ItemModelDefinition parchment = MakeSharedModelItem(19, "", "Data/Item/rollofpaper.bmd");
    const ItemModelDefinition firstUser = MakeSharedModelItem(20, "parchments", "Data/Item/rollofpaper.bmd");
    const ItemModelDefinition secondUser = MakeSharedModelItem(21, "parchments", "Data/Item/rollofpaper.bmd");
    g_ItemModelDatabase.Build(std::vector<ItemModelDefinition>{parchment, firstUser, secondUser},
                              Data::Effects::GlowColorList{});
    ModelLoader::OpenModels({});
    const int parchmentType = MakeItemType(15, 19);
    const BMD& parchmentSlot = Models[ToModelSlot(parchmentType)];
    REQUIRE(parchmentSlot.NumMeshs > 0);
    // The textures are looked for below the working folder, which is not the
    // client folder here; only whether the files open counts.
    const auto opened = [](const std::vector<ItemModelProblem>& problems)
    {
        return std::ranges::none_of(problems, [](const ItemModelProblem& problem)
                                    { return problem.type == ItemModelProblemType::ModelFileMissing; });
    };

    SUBCASE("another file")
    {
        ItemModelDefinition sword = parchment;
        sword.file = (ClientDirectory / "Data/Item/Sword01.bmd").generic_string();
        g_ItemModelDatabase.Set(sword, Data::Effects::GlowColorList{});
        const int types[] = {parchmentType};
        CHECK(opened(ModelLoader::ReopenModels(types, {})));
        CHECK(gLoadData.GetModelFile(ToModelSlot(parchmentType)).find(L"Sword01") != std::wstring::npos);
        CHECK(parchmentSlot.NumMeshs > 0);
    }

    SUBCASE("a model removed from the database empties its slot")
    {
        g_ItemModelDatabase.Remove(parchmentType);
        const int types[] = {parchmentType};
        CHECK(ModelLoader::ReopenModels(types, {}).empty());
        CHECK(parchmentSlot.NumMeshs == 0);
    }

    SUBCASE("the items of a shared model share the data again")
    {
        const int types[] = {MakeItemType(15, 20), MakeItemType(15, 21)};
        CHECK(opened(ModelLoader::ReopenModels(types, {})));
        const BMD& first = Models[ToModelSlot(types[0])];
        const BMD& second = Models[ToModelSlot(types[1])];
        CHECK(first.Meshs == second.Meshs);
        CHECK(second.SharesData());
    }

    SUBCASE("the items of a shared model whose file does not open are all without a model")
    {
        const int types[] = {MakeItemType(15, 20), MakeItemType(15, 21)};
        for (const int itemType : types)
        {
            ItemModelDefinition user = *g_ItemModelDatabase.Find(itemType);
            user.file = (ClientDirectory / "Data/Item/NoSuchModel.bmd").generic_string();
            g_ItemModelDatabase.Set(user, Data::Effects::GlowColorList{});
        }
        CHECK_FALSE(opened(ModelLoader::ReopenModels(types, {})));
        CHECK(Models[ToModelSlot(types[0])].NumMeshs == 0);
        CHECK(Models[ToModelSlot(types[1])].NumMeshs == 0);
        CHECK(parchmentSlot.NumMeshs > 0);
    }

    SUBCASE("a missing file is a problem of the reopen, not of the startup message")
    {
        ItemModelDefinition missing = parchment;
        missing.file = (ClientDirectory / "Data/Item/NoSuchModel.bmd").generic_string();
        g_ItemModelDatabase.Set(missing, Data::Effects::GlowColorList{});
        const int types[] = {parchmentType};
        CHECK_FALSE(opened(ModelLoader::ReopenModels(types, {})));
        CHECK(ModelLoader::TakeProblemMessage().empty());
    }
}

TEST_CASE("Moving item models swaps their data and their opened models [data][items]")
{
    TestItemModelSlots slots;
    ItemModelDefinition parchment = MakeSharedModelItem(19, "", "Data/Item/rollofpaper.bmd");
    parchment.material.specular = 0.5;
    parchment.material.roughness = 0.3;
    parchment.material.metallic = 1.0;
    ItemModelDefinition secondParchment = MakeSharedModelItem(20, "", "Data/Item/rollofpaper.bmd");
    secondParchment.material.specular = 0.25;
    g_ItemModelDatabase.Build(std::vector<ItemModelDefinition>{parchment, secondParchment},
                              Data::Effects::GlowColorList{});
    ModelLoader::OpenModels({});

    const int parchmentType = MakeItemType(15, 19);
    const int secondType = MakeItemType(15, 20);
    const int emptyType = MakeItemType(15, 23);
    const BMD& parchmentSlot = Models[ToModelSlot(parchmentType)];
    const BMD& secondSlot = Models[ToModelSlot(secondType)];
    const BMD& emptySlot = Models[ToModelSlot(emptyType)];
    REQUIRE(parchmentSlot.NumMeshs > 0);
    REQUIRE(secondSlot.NumMeshs > 0);
    const Mesh_t* parchmentMeshes = parchmentSlot.Meshs;
    const Mesh_t* secondMeshes = secondSlot.Meshs;
    const int version = g_ItemModelDatabase.GetVersion();

    SUBCASE("to an empty slot")
    {
        g_ItemModelDatabase.Swap(parchmentType, emptyType);
        ModelLoader::SwapOpenedModels(parchmentType, emptyType);

        const ItemModelDefinition* moved = g_ItemModelDatabase.Find(emptyType);
        REQUIRE(moved != nullptr);
        CHECK(moved->group == 15);
        CHECK(moved->number == 23);
        CHECK(moved->file == parchment.file);
        CHECK(g_ItemModelDatabase.Find(parchmentType) == nullptr);
        CHECK(g_ItemModelDatabase.GetVersion() != version);
        CHECK(emptySlot.Meshs == parchmentMeshes);
        CHECK(emptySlot.SpecularStrength == 0.5f);
        CHECK(emptySlot.Roughness == 0.3f);
        CHECK(emptySlot.Metallic == 1.0f);
        // The data is still the moved slot's alone; it is not shared.
        CHECK_FALSE(emptySlot.SharesData());
        CHECK(emptySlot.GetDataUserCount() == 1);
        CHECK(parchmentSlot.Meshs == nullptr);
        CHECK(parchmentSlot.NumMeshs == 0);
        CHECK(parchmentSlot.GetDataUserCount() == 0);
        CHECK(parchmentSlot.SpecularStrength == 0.f);
        CHECK_FALSE(parchmentSlot.Roughness);
        CHECK_FALSE(parchmentSlot.Metallic);
        CHECK(gLoadData.GetModelFile(ToModelSlot(emptyType)).find(L"rollofpaper") != std::wstring::npos);

        // Back again; the data stayed loaded all along.
        g_ItemModelDatabase.Swap(emptyType, parchmentType);
        ModelLoader::SwapOpenedModels(emptyType, parchmentType);
        CHECK(parchmentSlot.Meshs == parchmentMeshes);
        CHECK(parchmentSlot.SpecularStrength == 0.5f);
        CHECK(parchmentSlot.Metallic == 1.0f);
        CHECK(emptySlot.Meshs == nullptr);
        REQUIRE(g_ItemModelDatabase.Find(parchmentType) != nullptr);
        CHECK(g_ItemModelDatabase.Find(parchmentType)->number == 19);
    }

    SUBCASE("between two models")
    {
        g_ItemModelDatabase.Swap(parchmentType, secondType);
        ModelLoader::SwapOpenedModels(parchmentType, secondType);

        CHECK(parchmentSlot.Meshs == secondMeshes);
        CHECK(secondSlot.Meshs == parchmentMeshes);
        CHECK(parchmentSlot.SpecularStrength == 0.25f);
        CHECK(secondSlot.SpecularStrength == 0.5f);
        CHECK_FALSE(parchmentSlot.Roughness);
        CHECK(secondSlot.Roughness == 0.3f);
        CHECK(secondSlot.Metallic == 1.0f);
        REQUIRE(g_ItemModelDatabase.Find(parchmentType) != nullptr);
        CHECK(g_ItemModelDatabase.Find(parchmentType)->number == 19);
        CHECK(g_ItemModelDatabase.Find(parchmentType)->material.specular == 0.25);
    }
}

// The item that opened a shared model can move too: the other items of the
// model keep its data, and the moved slot is still the one that opened it.
TEST_CASE("Moving the item that opened a shared model keeps the data shared [data][items]")
{
    TestItemModelSlots slots;
    g_ItemModelDatabase.Build(
        std::vector<ItemModelDefinition>{MakeSharedModelItem(19, "skillParchment", "Data/Item/rollofpaper.bmd"),
                                         MakeSharedModelItem(20, "skillParchment", "Data/Item/rollofpaper.bmd")},
        Data::Effects::GlowColorList{});
    ModelLoader::OpenModels({});

    const int openerType = MakeItemType(15, 19);
    const int sharerType = MakeItemType(15, 20);
    const int emptyType = MakeItemType(15, 23);
    const BMD& openerSlot = Models[ToModelSlot(openerType)];
    const BMD& sharerSlot = Models[ToModelSlot(sharerType)];
    const BMD& emptySlot = Models[ToModelSlot(emptyType)];
    REQUIRE(openerSlot.NumMeshs > 0);
    REQUIRE(sharerSlot.SharesData());
    const Mesh_t* meshes = openerSlot.Meshs;

    g_ItemModelDatabase.Swap(openerType, emptyType);
    ModelLoader::SwapOpenedModels(openerType, emptyType);

    CHECK(emptySlot.Meshs == meshes);
    CHECK_FALSE(emptySlot.SharesData());
    CHECK(emptySlot.GetDataUserCount() == 2);
    CHECK(sharerSlot.Meshs == meshes);
    CHECK(sharerSlot.SharesData());
    CHECK(openerSlot.Meshs == nullptr);
    CHECK(openerSlot.GetDataUserCount() == 0);
}

TEST_CASE("Item types and model slots convert both ways [data][items]")
{
    CHECK(ToModelSlot(ITEM_KRIS) == MODEL_KRIS);
    CHECK(ToModelSlot(ITEM_SMALL_CAPE_OF_LORD) == MODEL_SMALL_CAPE_OF_LORD);
    CHECK(ToItemType(MODEL_SMALL_CAPE_OF_LORD) == ITEM_SMALL_CAPE_OF_LORD);
    CHECK(ToItemType(ToModelSlot(MakeItemType(15, 19))) == MakeItemType(15, 19));
    CHECK(IsItemModelSlot(MODEL_KRIS));
    CHECK(IsItemModelSlot(ToModelSlot(MAX_ITEM - 1)));
    CHECK_FALSE(IsItemModelSlot(ToModelSlot(MAX_ITEM)));
    CHECK_FALSE(IsItemModelSlot(MODEL_PLAYER));
}

// The paths have the case of the files, so they also load on file systems
// that tell upper and lower case apart.
TEST_CASE("Shipped item model files and texture folders exist [data][items]")
{
    for (const ItemModelDefinition& model : ShippedModels().models)
    {
        INFO("(" << model.group << "," << model.number << ") " << model.file);
        CHECK(std::filesystem::is_regular_file(ClientDirectory / model.file));
        for (const std::string& folder : model.textureFolders)
        {
            INFO(folder);
            CHECK(std::filesystem::is_directory(DataDirectory / folder));
        }
    }
}

TEST_CASE("The shipped part models name their slots, looks and files and need no checks' warnings [data][items]")
{
    const ShippedRenderStylesScope looks;
    const std::vector<PartModel>& parts = ShippedModels().partModels;
    std::vector<ItemDataIssue> issues;
    ValidatePartModels(parts, Render::Items::Styles::Exists, issues);
    for (const ItemDataIssue& issue : issues)
    {
        INFO(issue.field << ": " << issue.message);
        CHECK(false);
    }
    for (const PartModel& part : parts)
    {
        INFO(part.model.name << " " << part.model.file);
        CHECK(std::filesystem::is_regular_file(ClientDirectory / part.model.file));
    }
}

TEST_CASE("Data Checks warns about a part model of no slot, a look that is not there, a slot without an entry and a "
          "missing file [data][items]")
{
    std::vector<PartModel> parts = ShippedModels().partModels;
    REQUIRE(parts.size() == std::size(PartModelSlots));
    parts.erase(std::ranges::find(parts, "grade15Head", [](const PartModel& part) { return part.model.name; }));
    PartModel typo;
    typo.model.name = "grade15Hed";
    typo.model.file = "Data/Item/NoSuchPartModel.bmd";
    typo.renderStyle = "noSuchLook";
    parts.push_back(typo);

    std::vector<ItemDataIssue> issues;
    ValidatePartModels(parts, [](std::string_view name) { return name != "noSuchLook"; }, issues);
    ValidatePartModelFilesExist({&typo, 1}, issues);

    std::set<std::string> fields;
    for (const ItemDataIssue& issue : issues)
    {
        INFO(issue.field << ": " << issue.message);
        CHECK(issue.severity == ItemDataIssueSeverity::Warning);
        CHECK(issue.source == PartModelsFileName);
        CHECK(issue.group == ItemDataIssue::NoItem);
        fields.insert(issue.field);
    }
    CHECK(fields ==
          std::set<std::string>{"grade15Hed.name", "grade15Hed.renderStyle", "grade15Head", "grade15Hed.file"});
    CHECK(issues.size() == 4);
}

TEST_CASE("Without part models Data Checks names no slot [data][items]")
{
    std::vector<ItemDataIssue> issues;
    ValidatePartModels({}, nullptr, issues);
    CHECK(issues.empty());
}

// The game also uses a texture that another model loaded before, so a wrong
// texture folder would only work as long as that other model loads first.
TEST_CASE("Every texture of a shipped item model is in one of its texture folders [data][items]")
{
    for (const ItemModelDefinition& model : ShippedModels().models)
    {
        for (const std::string& missing : FindTexturesOutsideFolders(model))
        {
            INFO("(" << model.group << "," << model.number << ") " << model.file << " " << missing);
            CHECK(false);
        }
    }
}

// The game only loads .jpg and .tga textures; any other type is an error at
// the start of the game.
TEST_CASE("Every texture of a shipped item model is a .jpg or .tga texture or hidden [data][items]")
{
    for (const ItemModelDefinition& model : ShippedModels().models)
    {
        for (const std::string& texture : ReadMeshTextures(model))
        {
            INFO("(" << model.group << "," << model.number << ") " << model.file << " " << texture);
            CHECK((IsHiddenTexture(texture) || GetStoredTextureFileName(texture).has_value()));
        }
    }
}

TEST_CASE("Shipped item models keep the models of the old loading code [data][items]")
{
    const std::vector<ItemModelDefinition>& models = ShippedModels().models;

    const ItemModelDefinition* kris = FindModel(models, 0, 0);
    REQUIRE(kris != nullptr);
    CHECK(kris->file == "Data/Item/Sword01.bmd");
    CHECK(kris->textureFolders == std::vector<std::string>{"Item"});

    // Two of its textures are armor textures in Data/Player.
    const ItemModelDefinition* stormHardGlove = FindModel(models, 0, 33);
    REQUIRE(stormHardGlove != nullptr);
    CHECK(stormHardGlove->textureFolders == std::vector<std::string>{"Item", "Player"});

    const ItemModelDefinition* darkHorse = FindModel(models, 13, 4);
    REQUIRE(darkHorse != nullptr);
    CHECK(darkHorse->textureFolders == std::vector<std::string>{"Item", "Skill"});

    const ItemModelDefinition* spear = FindModel(models, 3, 0);
    REQUIRE(spear != nullptr);
    CHECK(spear->noneBlendMeshes == std::vector<int>{1});

    // Armor items use the player models.
    const ItemModelDefinition* bronzeHelm = FindModel(models, 7, 0);
    REQUIRE(bronzeHelm != nullptr);
    CHECK(bronzeHelm->file == "Data/Player/HelmMale01.bmd");
}

TEST_CASE("Shipped item models keep the display of the old drawing code [data][items]")
{
    const std::vector<ItemModelDefinition>& models = ShippedModels().models;

    const ItemModelDefinition* kris = FindModel(models, 0, 0);
    REQUIRE(kris != nullptr);
    CHECK(kris->inventory.anchor == std::array<double, 2>{0.8, 0.85});
    CHECK(kris->inventory.offset == std::array<double, 3>{-0.02, 0.03, 0.0});
    CHECK(kris->inventory.rotation == std::array<double, 3>{180, 270, 15});
    CHECK(kris->inventory.scale == ItemInventoryDisplay::DefaultScale);
    CHECK(kris->ground.rotation == std::array<double, 3>{60, 0, -45});
    CHECK_FALSE(kris->ground.scale.has_value());

    // The only item that is also moved in depth.
    const ItemModelDefinition* lowerRefiningStone = FindModel(models, 14, 43);
    REQUIRE(lowerRefiningStone != nullptr);
    CHECK(lowerRefiningStone->inventory.offset[2] == 0.02);

    // Armor is drawn on the character skeleton, helms 160 units down.
    const ItemModelDefinition* bronzeHelm = FindModel(models, 7, 0);
    REQUIRE(bronzeHelm != nullptr);
    CHECK(bronzeHelm->inventory.bodyHeight == -160);
    CHECK(bronzeHelm->ground.bodyHeight == -160);
}

TEST_CASE("Shipped item models mark the capes that are worn as cloth [data][items]")
{
    std::vector<std::pair<int, int>> cloth;
    for (const ItemModelDefinition& model : ShippedModels().models)
    {
        if (model.cloth)
        {
            cloth.emplace_back(model.group, model.number);
        }
    }
    std::sort(cloth.begin(), cloth.end());

    // Wing of Ruin, Cape of Emperor, Cape of Fighter, Cape of Overrule, Small
    // Cape of Lord, Little Warrior's Cloak and the Cape of Lord.
    const std::vector<std::pair<int, int>> capes{{12, 39},  {12, 40},  {12, 49}, {12, 50},
                                                 {12, 130}, {12, 135}, {13, 30}};
    CHECK(cloth == capes);
}

// Specular (Enhanced lighting) is declared for the metal armour sets only, at
// the Dragon set's strength, chosen by comparing the sets side by side.
// Destory and Phantom are left out: specular applies to the whole model, and
// their cloth parts (skirt, cape) would shine like metal.
TEST_CASE("Shipped item models declare specular for the metal armour sets [data][items]")
{
    const std::vector<int> metal{
        0,  1,  6,  8,  9,  16, 17, 21, 29, 34, 45, 46, // Dark Knight
        15, 20, 23, 32, 37,                             // Magic Gladiator
        25, 26, 27, 28, 33, 38, 51,                     // Dark Lord
    };
    std::vector<std::pair<int, int>> declared;
    std::vector<std::pair<int, int>> expected;
    for (const ItemModelDefinition& model : ShippedModels().models)
    {
        if (model.material.specular > 0.0)
        {
            declared.emplace_back(model.group, model.number);
            CAPTURE(model.group);
            CAPTURE(model.number);
            CHECK(model.material.specular == doctest::Approx(0.6));
        }
        const bool armourPart = model.group >= 7 && model.group <= 11;
        if (armourPart && std::find(metal.begin(), metal.end(), model.number) != metal.end())
        {
            expected.emplace_back(model.group, model.number);
        }
    }
    std::sort(declared.begin(), declared.end());
    std::sort(expected.begin(), expected.end());
    CHECK(declared == expected);
    CHECK(expected.size() == 115); // 24 sets, five parts each; the Magic Gladiator sets have no helm
}

// The place in the slot of the items whose place depends on their level, as
// the old drawing code had it (recorded for levels 0 to 15). The old code put
// the Life Stone above level 1 and Rena above level 3 at the top left corner
// of the slot; they now have the anchor of their item there. The Weapon of
// Archangel and the Wizard's Ring are not drawn at their other levels.
TEST_CASE("Level variants keep their place in the inventory slot [data][items]")
{
    struct Expected
    {
        int group;
        int number;
        std::vector<std::pair<std::vector<int>, Render::Items::Display::Anchor>> anchors;
        Render::Items::Display::Anchor otherLevels;
    };
    using Anchor = Render::Items::Display::Anchor;
    const Anchor defaultAnchor{static_cast<float>(ItemInventoryDisplay::DefaultAnchor[0]),
                               static_cast<float>(ItemInventoryDisplay::DefaultAnchor[1])};
    const std::vector<Expected> expected{
        {13, 11, {{{1}, {0.5f, 0.5f}}}, {0.5f, 0.8f}},                                            // Life Stone
        {13, 14, {{{1}, {0.55f, 0.85f}}}, {0.6f, 1.0f}},                                          // Loch's Feather
        {13, 19, {{{0}, {0.5f, 0.5f}}, {{1}, {0.7f, 0.8f}}, {{2}, {0.7f, 0.7f}}}, defaultAnchor}, // Weapon of Archangel
        {13, 20, {{{0}, {0.5f, 0.65f}}, {{1, 2, 3}, {0.5f, 0.8f}}}, defaultAnchor},               // Wizard's Ring
        {14, 9, {{{1}, {0.5f, 0.8f}}}, {0.5f, 0.95f}},                                            // Ale
        {14, 11, {{{3, 13}, {0.5f, 0.5f}}, {{14, 15}, {0.5f, 0.8f}}}, {0.5f, 0.95f}},             // Box of Luck
        {14, 21, {{{1, 2}, {0.4f, 0.8f}}}, {0.5f, 0.5f}},                                         // Rena
        {14, 24, {{{1}, {0.5f, 0.8f}}}, {0.5f, 0.95f}}, // Broken Sword / Dark Stone
    };
    g_ItemModelDatabase.Build(ShippedModels().models, Data::Effects::GlowColorList{});

    for (const Expected& item : expected)
    {
        for (int level = 0; level <= 15; ++level)
        {
            Anchor want = item.otherLevels;
            for (const auto& [levels, anchor] : item.anchors)
            {
                if (std::find(levels.begin(), levels.end(), level) != levels.end())
                {
                    want = anchor;
                }
            }
            const Anchor got = Render::Items::Display::GetInventoryAnchor(MakeItemType(item.group, item.number), level);
            INFO("(" << item.group << "," << item.number << ") level " << level);
            CHECK(got.x == want.x);
            CHECK(got.y == want.y);
        }
    }
    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
}

#ifdef _EDITOR
TEST_CASE("The model tool shows an inventory display before it is stored [data][items][editor]")
{
    using namespace Render::Items::Display;
    g_ItemModelDatabase.Build(ShippedModels().models, Data::Effects::GlowColorList{});
    const int kris = MakeItemType(0, 0);
    const InventoryDisplay stored = GetInventoryDisplay(Data::Items::ToModelSlot(kris));
    const Anchor storedAnchor = GetInventoryAnchor(kris, 0);

    ItemInventoryDisplay preview;
    preview.anchor = {0.25, 0.75};
    preview.rotation = {10.0, 20.0, 30.0};
    preview.scale = 0.004;
    PreviewInventoryDisplay(kris, preview);
    CHECK(GetInventoryAnchor(kris, 0).x == 0.25f);
    CHECK(GetInventoryAnchor(kris, 0).y == 0.75f);
    const InventoryDisplay shown = GetInventoryDisplay(Data::Items::ToModelSlot(kris));
    CHECK(shown.rotation == std::array<float, 3>{10.0f, 20.0f, 30.0f});
    CHECK(shown.scale == 0.004f);
    // Other items keep theirs.
    const int blade = MakeItemType(0, 2);
    CHECK(GetInventoryDisplay(Data::Items::ToModelSlot(blade)).scale ==
          static_cast<float>(g_ItemModelDatabase.Find(blade)->inventory.scale));

    ClearInventoryDisplayPreview();
    CHECK(GetInventoryDisplay(Data::Items::ToModelSlot(kris)).scale == stored.scale);
    CHECK(GetInventoryAnchor(kris, 0).x == storedAnchor.x);
    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
}
#endif

namespace
{
void CheckInventoryDisplay(int modelType, const Render::Items::Display::InventoryDisplay& expected)
{
    const Render::Items::Display::InventoryDisplay display = Render::Items::Display::GetInventoryDisplay(modelType);
    INFO("model " << modelType);
    CHECK(display.offset == expected.offset);
    CHECK(display.rotation == expected.rotation);
    CHECK(display.scale == expected.scale);
    CHECK(display.bodyHeight == expected.bodyHeight);
}

void CheckGroundDisplay(int modelType, const Render::Items::Display::GroundDisplay& expected)
{
    const Render::Items::Display::GroundDisplay display = Render::Items::Display::GetGroundDisplay(modelType);
    INFO("model " << modelType);
    CHECK(display.rotation == expected.rotation);
    CHECK(display.scale == expected.scale);
    CHECK(display.bodyHeight == expected.bodyHeight);
}
} // namespace

namespace
{
struct Drawn
{
    int modelType;
    int level;
};

// The chain is the old code as it was; its constants and branches are kept.
// The choice of RenderItem3DAt before FindInventoryModel, as it was: the
// model and level it drew with, or nothing.
std::optional<Drawn> OldInventoryModel(int Type, int Level)
{
    if (Type == ITEM_BOX_OF_LUCK && Level == 1)
    {
        return Drawn{MODEL_EVENT + 4, Level};
    }
    else if (Type == ITEM_BOX_OF_LUCK && Level == 2)
    {
        return Drawn{MODEL_EVENT + 5, Level};
    }
    else if (Type == ITEM_BOX_OF_LUCK && Level == 3)
    {
        return Drawn{MODEL_EVENT + 6, Level};
    }
    else if (Type == ITEM_BOX_OF_LUCK && Level == 5)
    {
        return Drawn{MODEL_EVENT + 8, Level};
    }
    else if (Type == ITEM_BOX_OF_LUCK && Level == 6)
    {
        return Drawn{MODEL_EVENT + 9, Level};
    }
    else if (Type == ITEM_BOX_OF_LUCK && 8 <= Level && Level <= 12)
    {
        return Drawn{MODEL_EVENT + 10, Level};
    }
    else if (Type == ITEM_BOX_OF_LUCK && Level == 13)
    {
        return Drawn{MODEL_EVENT + 6, Level};
    }
    else if (Type == ITEM_BOX_OF_LUCK && (Level == 14 || Level == 15))
    {
        return Drawn{MODEL_EVENT + 5, Level};
    }
    else if (Type == ITEM_LOCHS_FEATHER && Level == 1)
    {
        return Drawn{MODEL_EVENT + 16, Level};
    }
    else if (Type == ITEM_ALE && Level == 1)
    {
        return Drawn{MODEL_EVENT + 7, Level};
    }
    else if (Type == ITEM_RENA)
    {
        switch (Level)
        {
        case 1:
            return Drawn{MODEL_EVENT + 11, Level};
        case 2:
            return Drawn{MODEL_EVENT + 11, Level};
        case 3:
            return Drawn{Data::Items::ToModelSlot(Type), Level};
        default:
            return Drawn{Data::Items::ToModelSlot(Type), Level};
        }
    }
    else if (Type == ITEM_PUMPKIN_OF_LUCK)
    {
        return Drawn{MODEL_PUMPKIN_OF_LUCK, Level};
    }
    else if (Type >= ITEM_JACK_OLANTERN_BLESSINGS && Type <= ITEM_JACK_OLANTERN_CRY)
    {
        return Drawn{MODEL_JACK_OLANTERN_BLESSINGS, Level};
    }
    else if (Type == ITEM_JACK_OLANTERN_FOOD)
    {
        return Drawn{MODEL_JACK_OLANTERN_FOOD, Level};
    }
    else if (Type == ITEM_JACK_OLANTERN_DRINK)
    {
        return Drawn{MODEL_JACK_OLANTERN_DRINK, Level};
    }
    else if (Type == ITEM_PINK_CHOCOLATE_BOX)
    {
        switch (Level)
        {
        case 0:
            return Drawn{MODEL_PINK_CHOCOLATE_BOX, Level};
        case 1:
            return Drawn{MODEL_EVENT + 21, Level};
        }
    }
    else if (Type == ITEM_RED_CHOCOLATE_BOX)
    {
        switch (Level)
        {
        case 0:
            return Drawn{MODEL_RED_CHOCOLATE_BOX, Level};
        case 1:
            return Drawn{MODEL_EVENT + 22, Level};
        }
    }
    else if (Type == ITEM_BLUE_CHOCOLATE_BOX)
    {
        switch (Level)
        {
        case 0:
            return Drawn{MODEL_BLUE_CHOCOLATE_BOX, Level};
        case 1:
            return Drawn{MODEL_EVENT + 23, Level};
        }
    }
    else if (Type == ITEM_WEAPON_OF_ARCHANGEL)
    {
        switch (Level)
        {
        case 0:
            return Drawn{MODEL_DIVINE_STAFF_OF_ARCHANGEL, -1};
        case 1:
            return Drawn{MODEL_DIVINE_SWORD_OF_ARCHANGEL, -1};
        case 2:
            return Drawn{MODEL_DIVINE_CB_OF_ARCHANGEL, -1};
        }
    }
    else if (Type == ITEM_SCROLL_OF_EMPEROR_RING_OF_HONOR)
    {
        switch (Level)
        {
        case 0:
            return Drawn{Data::Items::ToModelSlot(Type), Level};
        case 1:
            return Drawn{MODEL_EVENT + 12, -1};
        }
    }
    else if (Type == ITEM_BROKEN_SWORD_DARK_STONE)
    {
        switch (Level)
        {
        case 0:
            return Drawn{Data::Items::ToModelSlot(Type), Level};
        case 1:
            return Drawn{MODEL_EVENT + 13, -1};
        }
    }
    else if (Type == ITEM_WIZARDS_RING)
    {
        switch (Level)
        {
        case 0:
            return Drawn{MODEL_EVENT + 15, Level};
        case 1:
        case 2:
        case 3:
            return Drawn{MODEL_EVENT + 14, Level};
        }
    }
    else if (Type == ITEM_LIFE_STONE_ITEM && Level == 1)
    {
        return Drawn{MODEL_EVENT + 18, Level};
    }
    else if (Type == ITEM_POTION + 100)
    {
        return Drawn{MODEL_POTION + 100, Level};
    }
    else
    {
        return Drawn{Render::Items::Display::GetInventoryModel(Type), Level};
    }
    return std::nullopt;
}
} // namespace

// The inventory chose the model of a level variant in RenderItem3DAt; the choice
// moved into FindInventoryModel, which the editor reads too. For every item type
// and level both give the same.
TEST_CASE("The inventory draws each item at each level with the model it drew before [data][items]")
{
    g_ItemModelDatabase.Build(ShippedModels().models, Data::Effects::GlowColorList{});
    for (int itemType = 0; itemType < MAX_ITEM; ++itemType)
    {
        for (int level = -1; level <= 20; ++level)
        {
            const std::optional<Drawn> old = OldInventoryModel(itemType, level);
            const std::optional<Render::Items::Display::InventoryModel> now =
                Render::Items::Display::FindInventoryModel(itemType, level);
            INFO("item type " << itemType << " level " << level);
            REQUIRE(now.has_value() == old.has_value());
            if (old)
            {
                CHECK(now->modelType == old->modelType);
                CHECK(now->drawLevel == old->level);
            }
        }
    }
    // The Wizard's Ring: its own models at +0 and +1 to +3, nothing above.
    using Render::Items::Display::FindInventoryModel;
    CHECK(FindInventoryModel(ITEM_WIZARDS_RING, 0)->modelType == MODEL_EVENT + 15);
    CHECK(FindInventoryModel(ITEM_WIZARDS_RING, 3)->modelType == MODEL_EVENT + 14);
    CHECK_FALSE(FindInventoryModel(ITEM_WIZARDS_RING, 4).has_value());
    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
}

// Spot checks of the models that are drawn for items but are not item
// models, with the values of the old drawing code.
TEST_CASE("Models drawn for items keep the look of the old drawing code [data][items]")
{
    using namespace Render::Items::Display;
    g_ItemModelDatabase.Build(ShippedModels().models, Data::Effects::GlowColorList{});

    // The Rage Fighter armor has inventory models of its own, drawn on the
    // character skeleton with the look of the item.
    CHECK(GetInventoryModel(ITEM_SACRED_ARMOR) == MODEL_ARMORINVEN_60);
    CHECK(GetInventoryModel(ITEM_PHOENIX_SOUL_ARMOR) == MODEL_ARMORINVEN_74);
    CHECK(GetInventoryModel(ITEM_KRIS) == ToModelSlot(ITEM_KRIS));
    CHECK(IsDrawnOnCharacterSkeleton(MODEL_ARMORINVEN_74));
    CHECK(IsDrawnOnCharacterSkeleton(MODEL_HELM));
    CHECK(IsDrawnOnCharacterSkeleton(MODEL_BOOTS + MAX_ITEM_INDEX - 1));
    CHECK_FALSE(IsDrawnOnCharacterSkeleton(MODEL_BOOTS + MAX_ITEM_INDEX));
    CHECK_FALSE(IsDrawnOnCharacterSkeleton(MODEL_SWORD));
    CheckInventoryDisplay(MODEL_ARMORINVEN_60, {{0.01f, 0.08f, 0.0f}, {0, 0, 0}, 0.0039f, -100.0f});
    CheckInventoryDisplay(MODEL_ARMORINVEN_61, {{0.01f, 0.08f, 0.0f}, {0, 0, 0}, 0.0039f, -100.0f});
    CheckInventoryDisplay(MODEL_ARMORINVEN_62, {{0.01f, 0.08f, 0.0f}, {0, 0, 0}, 0.0039f, -100.0f});
    CheckInventoryDisplay(MODEL_ARMORINVEN_74, {{0.01f, 0.05f, 0.0f}, {90, 0, 0}, 0.0039f, -100.0f});

    // Event models of level variants; MODEL_EVENT + 13 has the default look.
    CheckInventoryDisplay(MODEL_EVENT, {{}, {180, 0, 0}, 0.0025f, 0.0f});
    CheckInventoryDisplay(MODEL_EVENT + 6, {{}, {270, 90, 0}, 0.0039f, 0.0f});
    CheckInventoryDisplay(MODEL_EVENT + 10, {{}, {270, -10, 0}, 0.001f, 0.0f});
    CheckInventoryDisplay(MODEL_EVENT + 13, {{}, {270, -10, 0}, 0.0025f, 0.0f});
    CheckInventoryDisplay(MODEL_EVENT + 21, {{0.0f, 0.08f, 0.0f}, {0, -10, 0}, 0.002f, 0.0f});
    CheckGroundDisplay(MODEL_EVENT + 4, {{90, 0, -45}, std::nullopt, 0.0f});
    CheckGroundDisplay(MODEL_EVENT + 6, {{0, 0, -45}, std::nullopt, 0.0f});
    CheckGroundDisplay(MODEL_EVENT + 12, {{160, -183, 198}, 0.38f, 0.0f});
    CheckGroundDisplay(MODEL_EVENT + 13, {{160, -183, 198}, 0.54f, 0.0f});

    // (14,12) is drawn with event models at level 0 and 2.
    CHECK(GetDrawnModel(MODEL_POTION + 12, 0) == MODEL_EVENT);
    CHECK(GetDrawnModel(MODEL_POTION + 12, 1) == MODEL_POTION + 12);
    CHECK(GetDrawnModel(MODEL_POTION + 12, 2) == MODEL_EVENT + 1);
    CHECK(GetDrawnModel(MODEL_SWORD, 0) == MODEL_SWORD);

    // The Weapon of Archangel draws the archangel weapons smaller, with
    // level -1.
    CHECK(GetSmallArchangelWeaponScale(MODEL_DIVINE_STAFF_OF_ARCHANGEL, -1) == 0.001f);
    CHECK(GetSmallArchangelWeaponScale(MODEL_DIVINE_SWORD_OF_ARCHANGEL, -1) == 0.001f);
    CHECK(GetSmallArchangelWeaponScale(MODEL_DIVINE_CB_OF_ARCHANGEL, -1) == 0.0015f);
    CHECK_FALSE(GetSmallArchangelWeaponScale(MODEL_DIVINE_STAFF_OF_ARCHANGEL, 0).has_value());
    CHECK_FALSE(GetSmallArchangelWeaponScale(MODEL_EVENT + 12, -1).has_value());

    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
}

TEST_CASE("Shipped item models keep the glow of the old drawing code [data][items]")
{
    const std::vector<ItemModelDefinition>& models = ShippedModels().models;
    const auto glowOf = [&](int group, int number) -> const ItemGlow&
    {
        const ItemModelDefinition* model = FindModel(models, group, number);
        REQUIRE(model != nullptr);
        return model->glow;
    };

    CHECK(glowOf(0, 0) == ItemGlow{});

    const ItemGlow& lightningSword = glowOf(0, 14);
    CHECK(lightningSword.color == "blue");
    CHECK(lightningSword.shineColor == "blue");

    // The glow leaves out one mesh, or is on some meshes only.
    CHECK(glowOf(2, 7).meshes.hidden == 2);
    // The glow leaves out the mesh these draw as an effect of their own.
    CHECK(glowOf(0, 31).meshes.hidden == 2);
    CHECK(glowOf(3, 10).meshes.hidden == 1);
    CHECK(glowOf(6, 16).meshes.hidden == 2);
    CHECK(glowOf(3, 11).meshes.only == std::vector<int>{0, 1});

    // Armor sets: the ancient shine is gold for some, the shine plain white.
    CHECK(glowOf(7, 3).ancientColor == "gold");
    CHECK(glowOf(7, 21).shineWhite);
    CHECK(glowOf(7, 59).excellentMesh == 1);
    CHECK(glowOf(7, 39).excellentMeshWithoutSkin == 2);

    // Jewels glow like +8; wings and capes like +0 and without the excellent
    // glow.
    CHECK(glowOf(14, 13).levels == SameGlowLevel(8));
    CHECK(glowOf(12, 0).levels == SameGlowLevel(0));
    // +1 arrows glow like +3; from +8 they would glow like +17 and up, which
    // is no glow at all.
    CHECK(glowOf(4, 15).levels == GlowLevels{0, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 31});
    // The Devil's Square items glow like half their square, the seventh
    // square like +13.
    // The Devil's Square items glow like their level up to +6, so +1 and +2,
    // +3 and +4, +5 and +6 look alike (the level glow changes at +3, +5 and
    // +7), and like +13 from +7.
    CHECK(glowOf(14, 17).levels == GlowLevels{0, 1, 2, 3, 4, 5, 6, 13, 13, 13, 13, 13, 13, 13, 13, 13});
    CHECK_FALSE(glowOf(12, 0).excellent);
    CHECK_FALSE(glowOf(13, 30).excellent);
}

// A mesh the model does not have would leave the glow out without a message
// (loading only warns about it).
TEST_CASE("The glow of shipped item models is on meshes the models have [data][items]")
{
    for (const ItemModelDefinition& model : ShippedModels().models)
    {
        std::vector<std::pair<std::string, int>> meshes;
        GlowJson::ForEachMesh(model.glow,
                              [&](const std::string& field, int mesh) { meshes.emplace_back(field, mesh); });
        if (meshes.empty())
        {
            continue;
        }

        const std::unique_ptr<BMD> bmd = OpenModelFile(model);
        for (const auto& [field, mesh] : meshes)
        {
            INFO("(" << model.group << "," << model.number << ") " << field << " " << mesh);
            CHECK(mesh < bmd->NumMeshs);
        }
    }
}

// The item editor offers these lists; every name in them must be one the
// model loader accepts.
TEST_CASE("The render style and effect lists name every look once, sorted [data][items]")
{
    const ShippedRenderStylesScope renderStyles;
    for (const std::span<const std::string_view> names :
         {Render::Items::Styles::GetNames(), Render::Items::ItemEffects::GetNames()})
    {
        REQUIRE_FALSE(names.empty());
        CHECK(std::ranges::is_sorted(names));
        CHECK(std::ranges::adjacent_find(names) == names.end());
    }
    for (const std::string_view name : Render::Items::Styles::GetNames())
    {
        CHECK(Render::Items::Styles::Exists(name));
    }
    for (const std::string_view name : Render::Items::ItemEffects::GetNames())
    {
        CHECK(Render::Items::ItemEffects::Exists(name));
    }
    // Every name the shipped models use is in the lists.
    for (const ItemModelDefinition& model : ShippedModels().models)
    {
        if (!model.renderStyle.empty())
        {
            CHECK(std::ranges::binary_search(Render::Items::Styles::GetNames(), model.renderStyle));
        }
        if (!model.effect.empty())
        {
            CHECK(std::ranges::binary_search(Render::Items::ItemEffects::GetNames(), model.effect));
        }
    }
}

TEST_CASE("The shipped shine list is written as it is read, and the shipped models name its shines [data][items]")
{
    const std::filesystem::path file = DataDirectory / "Effects" / "Shines.json";
    const ShinesLoadResult shines = LoadShinesFile(file);
    CHECK(shines.issues.empty());
    std::ifstream stream(file, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    CHECK(Data::Effects::WriteShinesJson(shines.shines) == text);
    std::vector<ItemDataIssue> issues;
    ValidateItemModelShines(ShippedModels().models, shines.shines, issues);
    for (const ItemDataIssue& issue : issues)
    {
        INFO(issue.ToString());
        CHECK(false);
    }
}

TEST_CASE("Shipped item model glow colors are in the glow color list [data][items]")
{
    CHECK(ShippedGlowColors().issues.empty());
    std::vector<ItemDataIssue> issues;
    ValidateItemModelGlowColors(ShippedModels().models, ShippedGlowColors().colors, issues);
    for (const ItemDataIssue& issue : issues)
    {
        INFO(issue.ToString());
        CHECK(false);
    }
}

TEST_CASE("Models drawn for items glow like the old drawing code [data][items]")
{
    using namespace Render::Items::Glow;
    g_GlowColors.Build(ShippedGlowColors().colors);
    g_ItemModelDatabase.Build(ShippedModels().models, g_GlowColors);

    CHECK(GetLevel(MODEL_ARROWS, 0) == 0);
    CHECK(GetLevel(MODEL_ARROWS, 3) == 7);
    CHECK(GetLevel(MODEL_DEVILS_EYE, 1) == 1);
    CHECK(GetLevel(MODEL_DEVILS_EYE, 6) == 6);
    CHECK(GetLevel(MODEL_DEVILS_EYE, 7) == 13);
    // The Blood Bone and the Illusion Sorcerer Covenant glow by their level,
    // like the Scroll of Archangel and the Old Scroll.
    CHECK(GetLevel(MODEL_ITEM + MakeItemType(13, 17), 5) == 5);
    CHECK(GetLevel(MODEL_ITEM + MakeItemType(13, 50), 5) == 5);
    // The event models of level variants stay in code.
    CHECK(GetLevel(MODEL_EVENT + 14, 2) == 9);
    CHECK(GetLevel(MODEL_ITEM + MakeItemType(14, 13), 0) == 8);
    CHECK(GetLevel(MODEL_ITEM + MakeItemType(0, 0), 5) == 5);

    // The inventory models of the Rage Fighter armor and the second models of
    // the Rage Fighter gloves have the colors of their item; the inventory
    // models draw their own meshes.
    const Color copper{0.8f, 0.46f, 0.25f};
    CHECK(GetColors(ToModelSlot(ITEM_SACRED_ARMOR)).color == copper);
    CHECK(GetColors(MODEL_ARMORINVEN_60).color == copper);
    CHECK(GetColors(MODEL_SWORD_32_LEFT).color == copper);
    CHECK(Get(MODEL_ARMORINVEN_60) == ItemGlow{});
    // Models that are not items keep the colors of the drawing code, whatever
    // the list says.
    CHECK(GetColors(MODEL_PLAYER).color == Color{1.0f, 0.5f, 0.0f});
    CHECK(GetColors(MODEL_PLAYER).ancientColor == Color{0.1f, 0.6f, 1.0f});
    CHECK(Get(MODEL_PLAYER) == ItemGlow{});
    CHECK(HasExcellentGlow(MODEL_PLAYER));
    CHECK_FALSE(HasExcellentGlow(MODEL_WING));

    g_GlowColors.Build({});
    g_ItemModelDatabase.Build({}, g_GlowColors);
}

TEST_CASE("The render styles of shipped item models exist [data][items]")
{
    const ShippedRenderStylesScope renderStyles;
    for (const ItemModelDefinition& model : ShippedModels().models)
    {
        if (!model.renderStyle.empty())
        {
            INFO("(" << model.group << "," << model.number << ") " << model.renderStyle);
            CHECK(Render::Items::Styles::Exists(model.renderStyle));
        }
    }
    CHECK_FALSE(Render::Items::Styles::Exists("stormCorw"));
}

// The looks of the old drawing code (RenderPartObjectBody), recorded per
// item: spot checks of sets, of shared looks and of items without one.
TEST_CASE("Shipped item models keep the looks of the old drawing code [data][items]")
{
    const std::vector<ItemModelDefinition>& models = ShippedModels().models;
    const auto styleOf = [&](int group, int number)
    {
        const ItemModelDefinition* model = FindModel(models, group, number);
        REQUIRE(model != nullptr);
        return model->renderStyle;
    };

    CHECK(styleOf(0, 0).empty());
    // A set shares one look.
    CHECK(styleOf(8, 15) == "stormCrow");
    CHECK(styleOf(11, 15) == "stormCrow");
    CHECK(styleOf(12, 36) == "wingOfStorm");
    // The phase 3 lists that chose a look: elite potions, seed spheres.
    CHECK(styleOf(14, 70) == "elitePotion");
    CHECK(styleOf(12, 100) == "socketSeedSphere");
    // Items with the same recipe share it.
    CHECK(styleOf(5, 10) == "archangelStaff");
    CHECK(styleOf(4, 18) == "archangelStaff");
    // Looks that only apply to some drawings.
    CHECK(styleOf(0, 31) == "runeBlade");
    CHECK(styleOf(4, 3) == "monsterBattleBow");
    CHECK(styleOf(8, 9) == "helperNpcPlate");
    // The Deadly Staff also glows in its own way.
    CHECK(styleOf(5, 30) == "deadlyStaff");
    CHECK(styleOf(13, 17) == "bloodBone");
    CHECK(styleOf(13, 18) == "invisibilityCloak");
}

TEST_CASE("Render styles that are not for every drawing leave it to the drawing code [data][items]")
{
    using namespace Render::Items;
    // The Magic Gladiator sets' looks are data.
    const ShippedRenderStylesScope looks;
    g_ItemModelDatabase.Build(ShippedModels().models, Data::Effects::GlowColorList{});

    // A model without meshes draws nothing, so the styles only decide here.
    BMD model;
    OBJECT object;
    DrawLook look;
    const auto drawsWithStyle = [&](int modelType, int renderType)
    {
        object.Type = modelType;
        return Styles::Render(&model, &object, look, modelType, 1.f, renderType);
    };

    // Doppelgangers are drawn plainly.
    for (const int itemType :
         {ITEM_RUNE_BLADE, ITEM_GREAT_SCEPTER, ITEM_GRAND_SOUL_SHIELD, ITEM_MISTERY_HELM, ITEM_LILIUM_ARMOR,
          ITEM_STORM_CROW_ARMOR, ITEM_THUNDER_HAWK_ARMOR, ITEM_HURRICANE_ARMOR})
    {
        INFO("item type " << itemType);
        CHECK(drawsWithStyle(MODEL_ITEM + itemType, RENDER_TEXTURE));
        CHECK_FALSE(drawsWithStyle(MODEL_ITEM + itemType, RENDER_TEXTURE | RENDER_DOPPELGANGER));
    }
    // The look of the Battle Bow is only for monsters holding it (RENDER_EXTRA),
    // the one of the plate set only for the helper NPCs, whose object has the
    // PC room flag (the helm: the armor also puts a light on the bones of the
    // object).
    CHECK(drawsWithStyle(ToModelSlot(ITEM_BATTLE_BOW), RENDER_TEXTURE | RENDER_EXTRA));
    CHECK_FALSE(drawsWithStyle(ToModelSlot(ITEM_BATTLE_BOW), RENDER_TEXTURE));
    object.m_bpcroom = TRUE;
    CHECK(drawsWithStyle(ToModelSlot(ITEM_PLATE_HELM), RENDER_TEXTURE));
    object.m_bpcroom = FALSE;
    CHECK_FALSE(drawsWithStyle(ToModelSlot(ITEM_PLATE_HELM), RENDER_TEXTURE));
    CHECK_FALSE(drawsWithStyle(ToModelSlot(ITEM_PLATE_ARMOR), RENDER_TEXTURE));
    // Items without a style, and models that are not items, are drawn by the
    // drawing code.
    CHECK_FALSE(drawsWithStyle(ToModelSlot(ITEM_KRIS), RENDER_TEXTURE));
    CHECK_FALSE(drawsWithStyle(MODEL_PLAYER, RENDER_TEXTURE));
    CHECK(drawsWithStyle(ToModelSlot(ITEM_STORM_CROW_ARMOR), RENDER_TEXTURE));
    // A style that shares its recipe, with a texture of its own.
    CHECK(drawsWithStyle(ToModelSlot(ITEM_SEAL_OF_WEALTH), RENDER_TEXTURE));

    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
}

TEST_CASE("The second models of the Rage Fighter gloves are drawn like their glove [data][items]")
{
    using namespace Render::Items;
    // The same pairs as the Rage Fighter code.
    for (int modelType = MODEL_SWORD_32_LEFT; modelType <= MODEL_SWORD_35_RIGHT; ++modelType)
    {
        INFO("model " << modelType);
        CHECK(MODEL_ITEM + GetItemTypeOfModel(modelType) == g_CMonkSystem.EqualItemModelType(modelType));
    }
    CHECK(GetItemTypeOfModel(ToModelSlot(ITEM_KRIS)) == ITEM_KRIS);
    CHECK(GetItemTypeOfModel(MODEL_PLAYER) == -1);

    // Their glove's look (the Phoenix Soul Star's) is data.
    const ShippedRenderStylesScope looks;
    g_ItemModelDatabase.Build(ShippedModels().models, Data::Effects::GlowColorList{});
    BMD model;
    OBJECT object;
    DrawLook look;
    // They take the style of their glove.
    object.Type = MODEL_SWORD_35_LEFT;
    CHECK(Styles::Render(&model, &object, look, MODEL_SWORD_35_LEFT, 1.f, RENDER_TEXTURE));
    CHECK(Styles::Render(&model, &object, look, MODEL_SWORD_35_RIGHT, 1.f, RENDER_TEXTURE));
    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
}

TEST_CASE("The Deadly Staff glows again in white on its second mesh (design L30) [data][items]")
{
    using namespace Render::Items;
    g_ItemModelDatabase.Build(ShippedModels().models, Data::Effects::GlowColorList{});
    const ItemModelDefinition* staff = g_ItemModelDatabase.Find(ITEM_DEADLY_STAFF);
    REQUIRE(staff != nullptr);
    CHECK(staff->glow.glowAgainInWhite == 1);

    // The glow keeps the object blending that mesh, in white; other items glow with their "glow" values.
    BMD model;
    OBJECT object;
    DrawLook look;
    look.blendMesh = -1;
    Glow::RenderGlow(&model, &object, look, ToModelSlot(ITEM_DEADLY_STAFF), 1.f, RENDER_TEXTURE, BITMAP_CHROME);
    CHECK(look.blendMesh == 1);
    CHECK(model.BodyLight[0] == 1.f);
    CHECK(model.BodyLight[1] == 1.f);
    CHECK(model.BodyLight[2] == 1.f);
    look.blendMesh = -1;
    Glow::RenderGlow(&model, &object, look, ToModelSlot(ITEM_KRIS), 1.f, RENDER_TEXTURE, BITMAP_CHROME);
    CHECK(look.blendMesh == -1);

    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
}

TEST_CASE("Render styles follow the item model database when it is built again [data][items]")
{
    using namespace Render::Items;
    const ShippedRenderStylesScope looks;
    ItemModelDefinition seed;
    seed.group = 12;
    seed.number = 65;
    seed.file = "Data/Item/Test.bmd";
    seed.renderStyle = "socketSeed";
    g_ItemModelDatabase.Build(std::vector<ItemModelDefinition>{seed}, Data::Effects::GlowColorList{});

    BMD model;
    OBJECT object;
    DrawLook look;
    object.Type = MODEL_ITEM + MakeItemType(12, 65);
    CHECK(Styles::Render(&model, &object, look, object.Type, 1.f, RENDER_TEXTURE));
    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
    CHECK_FALSE(Styles::Render(&model, &object, look, object.Type, 1.f, RENDER_TEXTURE));
}

TEST_CASE("The effects of shipped item models exist [data][items]")
{
    const ShippedRenderStylesScope looks;
    for (const ItemModelDefinition& model : ShippedModels().models)
    {
        if (!model.effect.empty())
        {
            INFO("(" << model.group << "," << model.number << ") " << model.effect);
            CHECK(Render::Items::ItemEffects::Exists(model.effect));
        }
    }
    CHECK_FALSE(Render::Items::ItemEffects::Exists("wingOfEternl"));
}

// The effects of the old drawing code (RenderPartObjectEffect), recorded per
// item: spot checks.
TEST_CASE("Shipped item models keep the effects of the old drawing code [data][items]")
{
    const std::vector<ItemModelDefinition>& models = ShippedModels().models;
    const auto effectOf = [&](int group, int number)
    {
        const ItemModelDefinition* model = FindModel(models, group, number);
        REQUIRE(model != nullptr);
        return model->effect;
    };

    CHECK(effectOf(0, 0).empty());
    CHECK(effectOf(12, 37) == "wingOfEternal");
    CHECK(effectOf(14, 18) == "devilsKey");
    CHECK(effectOf(14, 19) == "devilsInvitation");
    CHECK(effectOf(14, 0) == "potion");
    CHECK(effectOf(14, 6) == "potion");
    // Items with the same code share it.
    CHECK(effectOf(14, 7) == "hiddenMeshByLevel");
    CHECK(effectOf(13, 7) == "hiddenMeshByLevel");
    // The shine below +3 is part of the render style; so are the red chrome of
    // the Blood Bone and the pulsing of the Invisibility Cloak, which glow by
    // their level.
    CHECK(effectOf(13, 43).empty());
    CHECK(effectOf(13, 17).empty());
    CHECK(effectOf(13, 18).empty());
    // The things on the bones of two render styles became effects of their names (design L29).
    CHECK(effectOf(14, 64) == "cursedCastleWater");
    CHECK(effectOf(14, 45) == "pumpkinOfLuck");

    // The socket seeds and spheres and zen glow like level 0, whatever their
    // level (the old code set their level to 0, or drew zen plainly).
    g_ItemModelDatabase.Build(models, Data::Effects::GlowColorList{});
    for (const int itemType :
         {MakeItemType(12, 60), MakeItemType(12, 100), MakeItemType(12, 129), MakeItemType(14, 15)})
    {
        INFO("item type " << itemType);
        CHECK(Render::Items::Glow::GetLevel(MODEL_ITEM + itemType, 9) == 0);
    }
    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
}

TEST_CASE("Effects run before the model is drawn [data][items]")
{
    using namespace Render::Items;
    using ItemEffects::Result;
    const ShippedRenderStylesScope looks;
    g_ItemModelDatabase.Build(ShippedModels().models, Data::Effects::GlowColorList{});

    // A model without meshes draws nothing, so only the values change here.
    BMD model;
    OBJECT object;
    DrawLook look;
    float alpha = 1.f;
    const auto apply = [&](int itemType, int& level)
    {
        object.Type = MODEL_ITEM + itemType;
        return ItemEffects::Apply(&model, &object, look, object.Type, alpha, level);
    };

    // Potions with a level glow like +7.
    int level = 3;
    CHECK(apply(MakeItemType(14, 0), level) == Result::Applied);
    CHECK(level == 7);
    level = 0;
    CHECK(apply(MakeItemType(14, 0), level) == Result::Applied);
    CHECK(level == 0);
    // The siege potion hides a mesh by level.
    level = 0;
    CHECK(apply(MakeItemType(14, 7), level) == Result::Applied);
    CHECK(look.hiddenMesh == 1);
    level = 1;
    CHECK(apply(MakeItemType(14, 7), level) == Result::Applied);
    CHECK(look.hiddenMesh == 0);
    // The effects that drew the model are render styles that draw alone (design L47).
    level = 2;
    CHECK(apply(MakeItemType(14, 27), level) == Result::None);
    CHECK(Styles::DrawsAlone(MODEL_ITEM + MakeItemType(14, 27)));
    // The Invisibility Cloak does not draw itself before the level glow; its
    // render style draws it, at its level.
    level = 5;
    CHECK(apply(MakeItemType(13, 18), level) == Result::None);
    CHECK(level == 5);
    // Items without an effect, and models that are not items.
    CHECK(apply(ITEM_KRIS, level) == Result::None);
    object.Type = MODEL_PLAYER;
    CHECK(ItemEffects::Apply(&model, &object, look, MODEL_PLAYER, alpha, level) == Result::None);

    // The effects follow the database when it is built again.
    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
    CHECK(apply(MakeItemType(14, 0), level) == Result::None);
}

// The shines below +3 (design L30): the old drawing code's three named shines, in the shine list, named by the
// glow of the 11 items that had them through their render style.
TEST_CASE("The shipped items shine below +3 as the old drawing code did [data][items]")
{
    using namespace Render::Items;
    using Data::Effects::Shine;
    using Data::Effects::ShinePass;
    const Data::Items::ShinesLoadResult shines = Data::Items::LoadShinesFile(DataDirectory / "Effects" / "Shines.json");
    REQUIRE(shines.issues.empty());
    g_Shines.Build(shines.shines);
    const std::vector<ItemModelDefinition>& models = ShippedModels().models;
    g_ItemModelDatabase.Build(models, Data::Effects::GlowColorList{});

    const auto shineOf = [](int group, int number)
    { return Glow::FindShineBelowPlus3(MODEL_ITEM + MakeItemType(group, number)); };
    const auto sameAs = [](const Shine* shine, std::optional<double> light, int firstRenderType, float firstAmount,
                           int secondRenderType)
    {
        return shine != nullptr && shine->light == light && shine->passes.size() == 2 &&
               Glow::RenderTypeOf(shine->passes[0]) == firstRenderType &&
               static_cast<float>(shine->passes[0].opacity) == firstAmount &&
               static_cast<float>(shine->passes[0].brightness) == firstAmount &&
               Glow::RenderTypeOf(shine->passes[1]) == secondRenderType && shine->passes[1].opacity == 1.0 &&
               shine->passes[1].brightness == 1.0;
    };
    constexpr int Chrome2 = RENDER_CHROME2 | RENDER_BRIGHT;
    constexpr int Chrome4 = RENDER_CHROME4 | RENDER_BRIGHT;

    // The seals: the light at 0.9.
    for (const auto& [group, number] : {std::pair{13, 43}, {13, 44}, {13, 45}, {13, 93}, {13, 94}, {13, 116}})
    {
        INFO("(" << group << "," << number << ")");
        CHECK(sameAs(shineOf(group, number), 0.9, Chrome2, 1.5f, Chrome4));
    }
    // The Illusion Sorcerer Covenant, the Jewel of Harmony and the Moonstone Pendant: the light as it is.
    for (const auto& [group, number] : {std::pair{13, 50}, {14, 42}, {13, 38}})
    {
        INFO("(" << group << "," << number << ")");
        CHECK(sameAs(shineOf(group, number), 1.0, Chrome2, 1.5f, Chrome4));
    }
    // The water of the Cursed Castle keeps the light the model has.
    CHECK(sameAs(shineOf(14, 64), std::nullopt, RENDER_TEXTURE | RENDER_BRIGHT, 0.5f, Chrome4));

    // Other items are drawn plainly below +3, and the Jewel of Harmony and the Moonstone Pendant have no render
    // style any more (harmonyShine only carried the shine).
    CHECK(shineOf(0, 0) == nullptr);
    CHECK(shineOf(12, 37) == nullptr);
    for (const auto& [group, number] : {std::pair{14, 42}, {13, 38}})
    {
        const ItemModelDefinition* model = g_ItemModelDatabase.Find(MakeItemType(group, number));
        REQUIRE(model != nullptr);
        CHECK(model->renderStyle.empty());
    }

    // The shines follow the shine list when it is built again, also without a new build of the item models.
    g_Shines.Build({});
    CHECK(shineOf(13, 43) == nullptr);
    g_Shines.Build(shines.shines);
    CHECK(sameAs(shineOf(13, 43), 0.9, Chrome2, 1.5f, Chrome4));

    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
    g_Shines.Build({});
}

TEST_CASE("The effect of a model is the one of its item, or of its event model [data][items]")
{
    using Render::Items::ItemEffects::Result;
    const ShippedRenderStylesScope looks;
    g_ItemModelDatabase.Build(ShippedModels().models, Data::Effects::GlowColorList{});

    BMD model;
    OBJECT object;
    DrawLook look;
    int level = 3;
    float alpha = 1.f;
    // An item with an effect: its effect, whatever the object is.
    object.Type = MODEL_EVENT + 11;
    CHECK(ApplyPartObjectEffect(&model, &object, look, MODEL_ITEM + MakeItemType(14, 0), alpha, level, 3) ==
          Result::Applied);
    CHECK(level == 7);
    // The event models of level variants have theirs in the drawing code: they
    // only run when the item has no effect.
    object.Type = MODEL_EVENT + 11;
    CHECK(ApplyPartObjectEffect(&model, &object, look, ToModelSlot(ITEM_KRIS), alpha, level, 0) == Result::Drawn);
    object.Type = MODEL_EVENT + 18;
    look.blendMesh = -1;
    CHECK(ApplyPartObjectEffect(&model, &object, look, MODEL_EVENT + 18, alpha, level, 0) == Result::Applied);
    CHECK(look.blendMesh == 1);
    // Neither.
    object.Type = ToModelSlot(ITEM_KRIS);
    CHECK(ApplyPartObjectEffect(&model, &object, look, object.Type, alpha, level, 0) == Result::None);

    g_ItemModelDatabase.Build({}, Data::Effects::GlowColorList{});
}

namespace
{
// Opens `bytes` as a model file of the folder through the game's loader.
bool OpensAsModel(const TemporaryModelFolder& folder, const std::string& name, const std::vector<unsigned char>& bytes)
{
    folder.Write(name, std::string(bytes.begin(), bytes.end()));
    BMD bmd;
    const std::wstring directory = folder.Directory().wstring() + L"/";
    return bmd.Open2(directory.c_str(), std::filesystem::path(name).wstring().c_str());
}

// "BMD", version 14, the payload size, then `payload`.
std::vector<unsigned char> Version14File(std::int32_t payloadSize, const std::vector<std::uint8_t>& payload)
{
    std::vector<unsigned char> bytes = {'B', 'M', 'D', 0x0E};
    const auto* size = reinterpret_cast<const unsigned char*>(&payloadSize);
    bytes.insert(bytes.end(), size, size + sizeof(payloadSize));
    bytes.insert(bytes.end(), payload.begin(), payload.end());
    return bytes;
}
} // namespace

TEST_CASE("A model file cut short or with a broken version 14 size fails to open [data][items][models]")
{
    TemporaryModelFolder folder;
    const auto filler = [](std::size_t count) { return std::vector<std::uint8_t>(count, 0x5A); };
    using Render::Models::BmdModulusCipher::BodyOffset;
    using Render::Models::BmdModulusCipher::ModelHeaderSize;

    CHECK_FALSE(OpensAsModel(folder, "empty.bmd", {}));
    CHECK_FALSE(OpensAsModel(folder, "header.bmd", {'B', 'M', 'D'}));
    // Version 14 without its payload size, with a negative one, one past the file, and one byte too short for the
    // keys and a model header (the name and the counts), which the loader would read past the payload.
    CHECK_FALSE(OpensAsModel(folder, "nosize.bmd", {'B', 'M', 'D', 0x0E, 0x10}));
    CHECK_FALSE(OpensAsModel(folder, "negative.bmd", Version14File(-1, filler(64))));
    CHECK_FALSE(OpensAsModel(folder, "pastend.bmd", Version14File(4096, filler(64))));
    const std::int32_t tooShort = static_cast<std::int32_t>(BodyOffset + ModelHeaderSize - 1);
    CHECK_FALSE(OpensAsModel(folder, "short.bmd", Version14File(tooShort, filler(tooShort))));
    // Version 12 without its size, and with one past the file.
    CHECK_FALSE(OpensAsModel(folder, "v12nosize.bmd", {'B', 'M', 'D', 0x0C}));
    CHECK_FALSE(OpensAsModel(folder, "v12pastend.bmd", {'B', 'M', 'D', 0x0C, 0x00, 0x10, 0x00, 0x00, 0x01}));
}

// A model encrypted the way the files are opens through the loader, whatever ciphers it picks: the decryption and
// the loader's offsets agree. The body is the smallest model (a name and no meshes, bones or actions); with padding
// after it, the first stage's end chunks run too.
TEST_CASE("A version 14 model opens with every pair of ciphers [data][items][models]")
{
    TemporaryModelFolder folder;
    constexpr std::size_t Padding = 1100;
    for (const std::size_t padding : {std::size_t{0}, Padding})
    {
        std::vector<std::uint8_t> body(Render::Models::BmdModulusCipher::ModelHeaderSize + padding, 0);
        const char name[] = "Version14.smd";
        std::copy(std::begin(name), std::end(name), body.begin());
        for (std::size_t second = 0; second < BmdModulusTest::AlgorithmCount; ++second)
        {
            for (std::size_t first = 0; first < BmdModulusTest::AlgorithmCount; ++first)
            {
                CAPTURE(padding);
                CAPTURE(second);
                CAPTURE(first);
                const std::vector<std::uint8_t> payload = BmdModulusTest::Encrypt(second, first, body);
                folder.Write("good.bmd", [&]
                {
                    const auto bytes = Version14File(static_cast<std::int32_t>(payload.size()), payload);
                    return std::string(bytes.begin(), bytes.end());
                }());
                BMD bmd;
                const std::wstring directory = folder.Directory().wstring() + L"/";
                REQUIRE(bmd.Open2(directory.c_str(), L"good.bmd"));
                CHECK(std::string(bmd.Name) == name);
                CHECK(bmd.NumMeshs == 0);
            }
        }
    }
}

TEST_CASE("Part models are read and written like shared models, with a render style (design L28) [data][items]")
{
    const std::string text = R"({"formatVersion": 1, "partModels": [
      {"name": "wing", "file": "Data/Item/sword36wing.bmd", "textureFolders": ["Item"], "renderStyle": "glowingWing"},
      {"name": "plain", "file": "Data/Item/class15_head.bmd"}]})";
    std::vector<PartModel> parts;
    std::vector<ItemDataIssue> issues;
    ReadPartModelsJson(text, PartModelsFileName, parts, issues);
    CHECK(issues.empty());
    REQUIRE(parts.size() == 2);
    CHECK(parts[0].model.name == "wing");
    CHECK(parts[0].model.file == "Data/Item/sword36wing.bmd");
    CHECK(parts[0].model.textureFolders == std::vector<std::string>{"Item"});
    CHECK(parts[0].renderStyle == "glowingWing");
    CHECK(parts[1].renderStyle.empty());

    // Written sorted by name, read back the same.
    const std::string written = WritePartModelsJson(parts);
    CHECK(written.find(R"("name": "plain")") < written.find(R"("name": "wing")"));
    std::vector<PartModel> again;
    ReadPartModelsJson(written, PartModelsFileName, again, issues);
    CHECK(issues.empty());
    CHECK(again == std::vector<PartModel>{parts[1], parts[0]});

    const auto fatal = [](const std::string& list)
    {
        std::vector<PartModel> read;
        std::vector<ItemDataIssue> found;
        ReadPartModelsJson(R"({"formatVersion": 1, "partModels": [)" + list + "]}", PartModelsFileName, read, found);
        return HasFatal(found);
    };
    CHECK(fatal(R"({"name": "a", "file": "Data/Item/a.bmd"}, {"name": "a", "file": "Data/Item/b.bmd"})"));
    CHECK(fatal(R"({"name": "a", "file": "Data/Item/a.bmd", "renderStyle": "two words"})"));
    CHECK(fatal(R"({"name": "a"})"));
    CHECK_FALSE(fatal(R"({"name": "a", "file": "Data/Item/a.bmd", "glow": {}})"));
}

TEST_CASE("Every part model slot has its entry in the shipped PartModels.json, written as it is read [data][items]")
{
    const std::vector<PartModel>& parts = ShippedModels().partModels;
    CHECK(parts.size() == std::size(PartModelSlots));
    for (const PartModelSlot& slot : PartModelSlots)
    {
        INFO(slot.name);
        const auto part =
            std::ranges::find_if(parts, [&](const PartModel& entry) { return entry.model.name == slot.name; });
        REQUIRE(part != parts.end());
        CHECK(std::filesystem::exists(DataDirectory.parent_path() / part->model.file));
        CHECK(PartModelNameOf(slot.modelType) == slot.name);
    }
    CHECK(WritePartModelsJson(parts) == TestFiles::ReadWholeFile(ModelDirectory / PartModelsFileName));
    CHECK_FALSE(PartModelNameOf(MODEL_PLAYER).has_value());
}

TEST_CASE("A part model is drawn with the render style of its entry (design L28) [data][items]")
{
    using namespace Render::Items;
    const ShippedRenderStylesScope looks;
    PartModel wing;
    wing.model.name = "phoenixSoulStarWing";
    wing.model.file = "Data/Item/sword36wing.bmd";
    BMD model;
    OBJECT object;
    DrawLook look;
    object.Type = MODEL_SWORD_35_WING;

    // Without a render style the drawing code draws it.
    g_ItemModelDatabase.SetPartModels(std::vector{wing});
    CHECK_FALSE(Styles::Render(&model, &object, look, MODEL_SWORD_35_WING, 1.f, RENDER_TEXTURE));
    // With one, the style draws it.
    wing.renderStyle = "chromeMesh0";
    g_ItemModelDatabase.SetPartModels(std::vector{wing});
    CHECK(Styles::Render(&model, &object, look, MODEL_SWORD_35_WING, 1.f, RENDER_TEXTURE));
    // Other slots have no part model.
    CHECK_FALSE(Styles::Render(&model, &object, look, MODEL_PLAYER, 1.f, RENDER_TEXTURE));
    g_ItemModelDatabase.SetPartModels({});
}
