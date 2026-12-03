#pragma once

#include "Dunix/Core/Core.h"
#include "Dunix/Core/Log.h"
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <nlohmann/json.hpp>

namespace Dunix
{
    class Scene;

    class DUNIX_API SaveManager
    {
    public:
        SaveManager();
        virtual ~SaveManager();

        static constexpr const char* SceneExtension = ".dscene";

        nlohmann::json ConvertSceneToJson(const SharedPtr<Scene>& scene);
        SharedPtr<Scene> ConvertJsonToScene(const nlohmann::json& sceneJson);

        bool SaveScene(const SharedPtr<Scene>& scene, const std::filesystem::path& path);
        SharedPtr<Scene> LoadScene(const std::filesystem::path& path);

        static bool WriteJsonFile(const std::filesystem::path& path, const nlohmann::json& data);
        static std::optional<nlohmann::json> ReadJsonFile(const std::filesystem::path& path);

        static SaveManager& Get()
        {
            if (!m_Instance){ DX_CORE_ERROR("Save manager instance is null!");}
            return *m_Instance;
        }

    private:
        static SaveManager* m_Instance;
    };

    inline std::unique_ptr<SaveManager> CreateSaveManager()
    {
        return std::make_unique<SaveManager>();
    }
}
