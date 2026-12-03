#pragma once

#include <filesystem>
#include <functional>

namespace Dunix
{
    class ContentBrowserPanel
    {
    public:
        ContentBrowserPanel();

        void OnImGuiRender();

        void SetRootDirectory(const std::filesystem::path& directory);
        void SetOnSceneOpened(const std::function<void(const std::filesystem::path&)>& callback) { m_OnSceneOpened = callback; }

    private:
        std::filesystem::path m_RootDirectory;
        std::filesystem::path m_CurrentDirectory;

        std::function<void(const std::filesystem::path&)> m_OnSceneOpened;
    };
}
