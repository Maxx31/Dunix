#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace Dunix
{
    class ProjectSelectionPanel
    {
    public:
        ProjectSelectionPanel();

        void OnImGuiRender();

        //Called after a project was created or opened successfully
        void SetOnProjectOpened(const std::function<void()>& callback) { m_OnProjectOpened = callback; }

    private:
        void DrawCreateProjectPopup();
        void DrawOpenProjectPopup();

        std::function<void()> m_OnProjectOpened;
        std::vector<std::filesystem::path> m_FoundProjects;
        std::string m_ErrorMessage;
        char m_ProjectName[128] = "";
    };
}
