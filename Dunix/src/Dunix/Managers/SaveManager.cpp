#include "dxpch.h"
#include "SaveManager.h"

#include "ProjectManager.h"
#include "Dunix/Assets/AssetManager.h"
#include "Dunix/Scene/Components.h"
#include "Dunix/Scene/Entity.h"
#include "Dunix/Scene/Scene.h"

#include <algorithm>
#include <fstream>
#include <vector>

namespace Dunix
{
    using json = nlohmann::json;

    static constexpr int CurrentSceneFormatVersion = 1;

    SaveManager* SaveManager::m_Instance = nullptr;

    //Paths in scene files are relative to the project folder.
    //Engine assets (assets/models/...) sit next to the editor, so check there too.
    static std::string ResolveAssetPath(const std::string& path)
    {
        if (ProjectManager::Get().IsProjectSelected())
        {
            const std::filesystem::path projectAsset = ProjectManager::Get().GetProjectDirectory() / path;
            if (std::filesystem::exists(projectAsset))
                return projectAsset.string();
        }

        if (std::filesystem::exists(path))
            return path;

        DX_CORE_WARN("Asset {} not found", path);
        return {};
    }

    SaveManager::SaveManager()
    {
        m_Instance = this;
    }

    SaveManager::~SaveManager()
    {
        m_Instance = nullptr;
    }

    json SaveManager::ConvertSceneToJson(const SharedPtr<Scene>& scene)
    {
        json sceneData;
        sceneData["FormatVersion"] = CurrentSceneFormatVersion;
        sceneData["Entities"] = json::array();

        auto& registry = scene->GetEnttRegistry();

        //entt view goes from newest to oldest, reverse it so the file keeps creation order
        auto view = registry.view<IDComponent>();
        std::vector<entt::entity> entities(view.begin(), view.end());
        std::reverse(entities.begin(), entities.end());

        for (entt::entity handle : entities)
        {
            json entityData;
            entityData["ID"] = registry.get<IDComponent>(handle).ID;

            if (auto* tag = registry.try_get<TagComponent>(handle))
                entityData["Tag"] = *tag;
            if (auto* transform = registry.try_get<TransformComponent>(handle))
                entityData["Transform"] = *transform;
            if (auto* cube = registry.try_get<CubeRendererComponent>(handle))
                entityData["CubeRenderer"] = *cube;
            if (auto* mesh = registry.try_get<MeshRendererComponent>(handle))
                entityData["MeshRenderer"] = *mesh;

            sceneData["Entities"].push_back(entityData);
        }

        return sceneData;
    }

    SharedPtr<Scene> SaveManager::ConvertJsonToScene(const json& sceneJson)
    {
        const int formatVersion = sceneJson.value("FormatVersion", 1);
        if (formatVersion > CurrentSceneFormatVersion)
        {
            DX_CORE_ERROR("Scene was saved by a newer version of Dunix (format {})", formatVersion);
            return nullptr;
        }

        SharedPtr<Scene> scene = std::make_shared<Scene>();

        for (const json& entityData : sceneJson.at("Entities"))
        {
            const UUID id = entityData.at("ID").get<UUID>();

            std::string name = "Entity";
            if (entityData.contains("Tag"))
                name = entityData["Tag"].get<TagComponent>().Name;

            //Creates ID, Tag and Transform like any other entity
            Entity entity = scene->CreateEntityWithUUID(id, name);

            if (entityData.contains("Transform"))
                entity.GetComponent<TransformComponent>() = entityData["Transform"].get<TransformComponent>();

            if (entityData.contains("CubeRenderer"))
            {
                CubeRendererComponent cube = entityData["CubeRenderer"].get<CubeRendererComponent>();
                if (!cube.TexturePath.empty())
                {
                    const std::string texturePath = ResolveAssetPath(cube.TexturePath);
                    if (!texturePath.empty())
                        cube.Texture = AssetManager::LoadTexture(texturePath);
                }
                entity.AddComponent<CubeRendererComponent>(cube);
            }

            if (entityData.contains("MeshRenderer"))
            {
                MeshRendererComponent mesh = entityData["MeshRenderer"].get<MeshRendererComponent>();
                if (!mesh.ModelPath.empty())
                {
                    const std::string modelPath = ResolveAssetPath(mesh.ModelPath);
                    if (!modelPath.empty())
                        mesh.ModelAsset = AssetManager::LoadModel(modelPath);
                }
                entity.AddComponent<MeshRendererComponent>(mesh);
            }
        }

        return scene;
    }

    bool SaveManager::SaveScene(const SharedPtr<Scene>& scene, const std::filesystem::path& path)
    {
        if (!scene)
            return false;

        if (!WriteJsonFile(path, ConvertSceneToJson(scene)))
        {
            DX_CORE_ERROR("Failed to save scene to {}", path.string());
            return false;
        }

        DX_CORE_INFO("Scene saved to {}", path.string());
        return true;
    }

    SharedPtr<Scene> SaveManager::LoadScene(const std::filesystem::path& path)
    {
        std::optional<json> sceneJson = ReadJsonFile(path);
        if (!sceneJson)
        {
            DX_CORE_ERROR("Can't read scene file {}", path.string());
            return nullptr;
        }

        try
        {
            return ConvertJsonToScene(*sceneJson);
        }
        catch (const json::exception& e)
        {
            DX_CORE_ERROR("Scene file {} is broken: {}", path.string(), e.what());
            return nullptr;
        }
    }

    bool SaveManager::WriteJsonFile(const std::filesystem::path& path, const json& data)
    {
        //Write to a temp file first so a crash in the middle doesn't destroy the old file
        std::filesystem::path tempPath = path;
        tempPath += ".tmp";

        std::ofstream file(tempPath);
        file << data.dump(4);
        file.close();

        std::error_code error;
        if (!file)
        {
            std::filesystem::remove(tempPath, error);
            return false;
        }

        std::filesystem::rename(tempPath, path, error);
        return !error;
    }

    std::optional<json> SaveManager::ReadJsonFile(const std::filesystem::path& path)
    {
        std::ifstream file(path);
        if (!file)
            return std::nullopt;

        json data = json::parse(file, nullptr, false);
        if (data.is_discarded())
            return std::nullopt;

        return data;
    }
}
