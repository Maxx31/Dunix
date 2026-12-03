#include "dxpch.h"
#include "AssetManager.h"

#include "ModelImporter.h"
#include "Dunix/Renderer/Texture.h"

namespace Dunix
{
    SharedPtr<Model> AssetManager::LoadModel(const std::string& inFilename)
    {
        static std::unordered_map<std::string, WeakPtr<Model>> loadedModels;

        if (auto it = loadedModels.find(inFilename); it != loadedModels.end())
        {
            //If model is already loaded
            if (SharedPtr<Model> model = it->second.lock())
                return model;
        }

        SharedPtr<Model> model = ModelImporter::LoadModel(inFilename);
        
        if (model)
        {
            loadedModels[inFilename] = model;
        }

        return model;
    }

    SharedPtr<Texture3D> AssetManager::LoadTexture(const std::string& inFilename)
    {
        static std::unordered_map<std::string, WeakPtr<Texture3D>> loadedTextures;

        if (auto it = loadedTextures.find(inFilename); it != loadedTextures.end())
        {
            if (SharedPtr<Texture3D> texture = it->second.lock())
                return texture;
        }

        SharedPtr<Texture3D> texture = Texture3D::Create(inFilename);

        if (texture)
        {
            loadedTextures[inFilename] = texture;
        }

        return texture;
    }
}
