#pragma once

#include "Dunix/Core/Core.h"

#include <string>

namespace Dunix
{
    class Model;
    class Texture3D;

    class AssetManager
    {
    public:
        static SharedPtr<Model> LoadModel(const std::string &inFilename);
        static SharedPtr<Texture3D> LoadTexture(const std::string &inFilename);
    };
}
