#pragma once

#include "Dunix/Core/Core.h"
#include "Dunix/Core/Log.h"
#include <memory>
#include <string>
#include <nlohmann/json.hpp>

namespace Dunix
{
    struct ProjectConfig
    {
        int FormatVersion = 1;
        std::string Name;
        //std::string AssetDirectory = "Assets";
        //std::string StartScene;
    };
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ProjectConfig, FormatVersion, Name)
    
    class DUNIX_API SaveManager
    {
    public:
        SaveManager();
        virtual ~SaveManager();
        
        nlohmann::json ConvertSceneToJson(SharedPtr<class Scene> Scene);
        SharedPtr<class Scene> ConvertJsonToScene(nlohmann::json Json);
        
        static SaveManager& Get()
        {
            if (!m_Instance){ DX_CORE_ERROR("Save manager instance is null!");} 
            return *m_Instance;
        }

    private:
        static SaveManager* m_Instance;
        
        std::string m_ProjectPath;
        bool m_ProjectSelected = false;
    };

    inline std::unique_ptr<SaveManager> CreateSaveManager()
    {
        return std::make_unique<SaveManager>();
    }
}
