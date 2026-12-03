#include "dxpch.h"
#include "SaveManager.h"

#include "Dunix/Scene/Components.h"
#include "Dunix/Scene/Scene.h"

namespace Dunix
{
    using json = nlohmann::json;
    
    SaveManager* SaveManager::m_Instance = nullptr;
    
    SaveManager::SaveManager()
    {
        m_Instance = this;
    }

    SaveManager::~SaveManager()
    {
        m_Instance = nullptr;
    }

    json SaveManager::ConvertSceneToJson(SharedPtr<Scene> Scene)
    {
        json sceneData;
        sceneData["Entities"] = json::array();
        sceneData["Name"] = "SceneName";
        
        //Convert all entities to json
        for (auto [handle, id] : Scene->GetEnttRegistry().view<IDComponent>().each())
        {
            json e;
            e["ID"] = id.ID.Value();
            if (auto* c = Scene->GetEnttRegistry().try_get<TagComponent>(handle))       e["Tag"] = *c;
            if (auto* c = Scene->GetEnttRegistry().try_get<TransformComponent>(handle)) e["Transform"] = *c;
            sceneData["Entities"].push_back(e);
        }
        
        return sceneData;
    }

    SharedPtr<Scene> SaveManager::ConvertJsonToScene(nlohmann::json Json)
    {
        //Here we take json file and convert it to scene, filling entities and name
        SharedPtr<Scene>NewScene = std::make_shared<Scene>();
        
        return NewScene;
    }
}
