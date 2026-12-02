#include "stdafx.h"

#include "ItemModelMaterialJson.h"
#include "ItemModelValueReader.h"

#include <optional>
#include <string>

namespace Data::Items::MaterialJson
{
namespace
{
using Json::OrderedJson;

constexpr const char* SpecularKey = "specular";
constexpr const char* RoughnessKey = "roughness";
constexpr const char* MetallicKey = "metallic";

// The value under `key` when it is there and from 0 to MaxValue; anything else present is reported.
void ReadUnit(ModelJson::ItemModelValueReader& reader, const char* key, std::optional<double>& value)
{
    double read = 0.0;
    if (!reader.ReadNumber(key, read, false))
    {
        return;
    }
    if (read < 0.0 || read > MaxValue)
    {
        reader.Fatal(key, "must be from 0 to " + std::to_string(static_cast<int>(MaxValue)));
        return;
    }
    value = read;
}
} // namespace

void Write(const ItemModelDefinition& model, OrderedJson& json)
{
    if (model.material == ItemMaterial{})
    {
        return;
    }

    OrderedJson material = OrderedJson::object();
    if (model.material.specular != 0.0)
    {
        material[SpecularKey] = ModelJson::WriteNumber(model.material.specular);
    }
    if (model.material.roughness)
    {
        material[RoughnessKey] = ModelJson::WriteNumber(*model.material.roughness);
    }
    if (model.material.metallic)
    {
        material[MetallicKey] = ModelJson::WriteNumber(*model.material.metallic);
    }
    json[MaterialKey] = std::move(material);
}

void Read(const OrderedJson& json, ItemModelDefinition& model, const ModelJson::ReportIssue& report)
{
    const OrderedJson* object = ModelJson::FindObject(json, MaterialKey, report);
    if (object == nullptr)
    {
        return;
    }

    ModelJson::ItemModelValueReader reader(*object, MaterialKey, report);
    std::optional<double> specular;
    ReadUnit(reader, SpecularKey, specular);
    model.material.specular = specular.value_or(0.0);
    ReadUnit(reader, RoughnessKey, model.material.roughness);
    ReadUnit(reader, MetallicKey, model.material.metallic);
    reader.WarnAboutUnknownKeys();
}
} // namespace Data::Items::MaterialJson
