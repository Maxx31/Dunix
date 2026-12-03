#include "dxpch.h"
#include "ProjectSelectionPanel.h"

#include "Dunix/Managers/ProjectManager.h"
#include "imgui/imgui.h"

namespace Dunix
{
    static bool IsValidProjectName(const std::string& name)
    {
        return !name.empty() && name.find_first_of("\\/:*?\"<>|") == std::string::npos;
    }

    ProjectSelectionPanel::ProjectSelectionPanel()
    {
    }

    void ProjectSelectionPanel::OnImGuiRender()
    {
        ImGui::Begin("Project Selection");

        if (ImGui::Button("Create Project"))
        {
            m_ErrorMessage.clear();
            ImGui::OpenPopup("Create Project");
        }
        if (ImGui::Button("Open Project"))
        {
            m_ErrorMessage.clear();
            m_FoundProjects = ProjectManager::Get().FindProjects();
            ImGui::OpenPopup("Open Project");
        }

        DrawCreateProjectPopup();
        DrawOpenProjectPopup();
        ImGui::End();
    }

    void ProjectSelectionPanel::DrawCreateProjectPopup()
    {
        if (ImGui::BeginPopupModal("Create Project", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::InputText("Name", m_ProjectName, sizeof(m_ProjectName));

            if (!m_ErrorMessage.empty())
                ImGui::TextColored(ImVec4(0.9f, 0.3f, 0.3f, 1.0f), "%s", m_ErrorMessage.c_str());

            if (ImGui::Button("Create"))
            {
                if (!IsValidProjectName(m_ProjectName))
                {
                    m_ErrorMessage = "Name can't be empty or contain \\ / : * ? \" < > |";
                }
                else if (std::filesystem::exists(std::filesystem::path(ProjectManager::ProjectsDirectory) / m_ProjectName))
                {
                    m_ErrorMessage = "Project with this name already exists";
                }
                else if (ProjectManager::Get().CreateProject(m_ProjectName))
                {
                    m_ProjectName[0] = '\0';
                    ImGui::CloseCurrentPopup();

                    if (m_OnProjectOpened)
                        m_OnProjectOpened();
                }
                else
                {
                    m_ErrorMessage = "Failed to create project, check the log";
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
                ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }
    }

    void ProjectSelectionPanel::DrawOpenProjectPopup()
    {
        if (ImGui::BeginPopupModal("Open Project", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            if (m_FoundProjects.empty())
                ImGui::TextDisabled("No projects found in %s/", ProjectManager::ProjectsDirectory);

            for (const auto& projectFile : m_FoundProjects)
            {
                const std::string projectName = projectFile.stem().string();

                ImGui::PushID(projectFile.string().c_str());
                if (ImGui::Selectable(projectName.c_str(), false, ImGuiSelectableFlags_NoAutoClosePopups))
                {
                    if (ProjectManager::Get().OpenProject(projectFile))
                    {
                        ImGui::CloseCurrentPopup();

                        if (m_OnProjectOpened)
                            m_OnProjectOpened();
                    }
                    else
                    {
                        m_ErrorMessage = "Failed to open " + projectName + ", check the log";
                    }
                }
                ImGui::PopID();
            }

            if (!m_ErrorMessage.empty())
                ImGui::TextColored(ImVec4(0.9f, 0.3f, 0.3f, 1.0f), "%s", m_ErrorMessage.c_str());

            ImGui::Separator();
            if (ImGui::Button("Cancel"))
                ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }
    }
}
