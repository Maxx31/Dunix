#pragma once

#include "Dunix/Core/Core.h"
#include "Dunix/Utils/UUID.h"

#include <glm/glm.hpp>
#include <nlohmann/json.hpp>
#include <string>

// GLM types need conversions before the component JSON macros use them.
namespace glm
{
    inline void to_json(nlohmann::json& j, const vec3& value)
    {
        j = nlohmann::json::array({ value.x, value.y, value.z });
    }

    inline void from_json(const nlohmann::json& j, vec3& value)
    {
        value = vec3(j.at(0).get<float>(), j.at(1).get<float>(), j.at(2).get<float>());
    }

    inline void to_json(nlohmann::json& j, const vec4& value)
    {
        j = nlohmann::json::array({ value.x, value.y, value.z, value.w });
    }

    inline void from_json(const nlohmann::json& j, vec4& value)
    {
        value = vec4(j.at(0).get<float>(), j.at(1).get<float>(),
            j.at(2).get<float>(), j.at(3).get<float>());
    }
}

namespace Dunix
{
    inline void to_json(nlohmann::json& j, const UUID& id)
    {
        j = id.Value();
    }

    inline void from_json(const nlohmann::json& j, UUID& id)
    {
        id = UUID(j.get<uint64_t>());
    }

    struct IDComponent
    {
        IDComponent() = default;
        IDComponent(const UUID& id)
            : ID(id) {}

        UUID ID;
    };
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(IDComponent, ID)
    
    struct TagComponent
    {
        TagComponent() = default;
        TagComponent(const std::string& InName) 
            :Name(InName){};

        std::string Name;
    };
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TagComponent, Name)
    
    struct TransformComponent
    {
        TransformComponent() = default;
        TransformComponent(const glm::vec3& position)
            : Position(position) {}
        TransformComponent(const glm::vec3& position, const glm::vec3& rotation, const glm::vec3& scale)
            : Position(position), Rotation(rotation), Scale(scale) {}

        glm::vec3 Position{ 0.0f };
        glm::vec3 Rotation{ 0.0f };
        glm::vec3 Scale{ 1.0f };
    };
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TransformComponent, Position, Rotation, Scale)

    struct CubeRendererComponent
    {
        CubeRendererComponent() = default;
        CubeRendererComponent(const glm::vec4& color)
            : Color(color) {}
        CubeRendererComponent(const glm::vec4& color, const SharedPtr<class Texture3D>& texture, const std::string& texturePath)
            : Color(color), Texture(texture), TexturePath(texturePath) {}

        glm::vec4 Color{ 1.0f };
        SharedPtr<class Texture3D> Texture = nullptr;
        std::string TexturePath;
    };
    // Only the path is saved, the texture itself is loaded again from it
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(CubeRendererComponent, Color, TexturePath)

    struct MeshRendererComponent
    {
        MeshRendererComponent() = default;
        MeshRendererComponent(const SharedPtr<class Model>& model)
            : ModelAsset(model) {}
        MeshRendererComponent(const SharedPtr<class Model>& model, const glm::vec4& color)
            : ModelAsset(model), Color(color) {}
        MeshRendererComponent(const SharedPtr<class Model>& model, const std::string& modelPath, const glm::vec4& color)
            : ModelAsset(model), ModelPath(modelPath), Color(color) {}

        SharedPtr<class Model> ModelAsset = nullptr;
        std::string ModelPath;
        glm::vec4 Color{ 1.0f };
    };
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MeshRendererComponent, ModelPath, Color)
}
