#include "dxpch.h"
#include "ProjectSelectionPanel.h"

#include "Dunix/Managers/ProjectManager.h"
#include "imgui/imgui.h"

namespace Dunix
{
    ProjectSelectionPanel::ProjectSelectionPanel()
    {
    }

    void ProjectSelectionPanel::OnImGuiRender()
    {
        ImGui::Begin("Project Selection");
        
        if (ImGui::Button("Create Project"))
        {
            m_PendingAction = EProjectAction::Create;
            ImGui::OpenPopup("Project Name");
        }
        if (ImGui::Button("Open Project"))
        {
            m_PendingAction = EProjectAction::Open;
            ImGui::OpenPopup("Project Name");
        }
        
        OpenProjectNamePopup();
        ImGui::End();
    }

    void ProjectSelectionPanel::OpenProjectNamePopup()
    {
        if (ImGui::BeginPopupModal("Project Name", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::InputText("Name", m_ProjectName, sizeof(m_ProjectName));
            
            const char* confirmLabel = (m_PendingAction == EProjectAction::Create) ? "Create" : "Open";
            if (ImGui::Button(confirmLabel) && m_ProjectName[0] != '\0')
            {
                if (m_PendingAction == EProjectAction::Create)
                    ProjectManager::Get().CreateProjectInLocalPathWithName(m_ProjectName);
                else if (m_PendingAction == EProjectAction::Open)
                    ProjectManager::Get().OpenProjectWithLocalPath(m_ProjectName);

                m_ProjectName[0] = '\0';
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
                ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }
    }
}
