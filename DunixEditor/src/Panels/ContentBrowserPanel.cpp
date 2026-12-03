#include "ContentBrowserPanel.h"

#include <algorithm>
#include <string>
#include <vector>

#include "Dunix/Managers/ProjectManager.h"
#include "Dunix/Managers/SaveManager.h"
#include "imgui/imgui.h"

namespace Dunix
{
    ContentBrowserPanel::ContentBrowserPanel()
    {
    }

    void ContentBrowserPanel::SetRootDirectory(const std::filesystem::path& directory)
    {
        m_RootDirectory = directory;
        m_CurrentDirectory = directory;
    }

    void ContentBrowserPanel::OnImGuiRender()
    {
        ImGui::Begin("Content Browser");

        if (m_RootDirectory.empty())
        {
            ImGui::TextDisabled("No project loaded.");
            ImGui::End();
            return;
        }

        //Folder could be deleted from explorer while we are inside it
        if (!std::filesystem::exists(m_CurrentDirectory))
            m_CurrentDirectory = m_RootDirectory;

        ImGui::BeginDisabled(m_CurrentDirectory == m_RootDirectory);
        if (ImGui::Button("<-"))
            m_CurrentDirectory = m_CurrentDirectory.parent_path();
        ImGui::EndDisabled();

        ImGui::SameLine();
        ImGui::TextUnformatted(m_CurrentDirectory.lexically_relative(m_RootDirectory.parent_path()).generic_string().c_str());
        ImGui::Separator();

        std::vector<std::filesystem::directory_entry> entries;
        std::error_code error;
        for (const auto& entry : std::filesystem::directory_iterator(m_CurrentDirectory, error))
            entries.push_back(entry);

        //Folders first, then files, both by name
        std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b)
        {
            if (a.is_directory() != b.is_directory())
                return a.is_directory();
            return a.path().filename() < b.path().filename();
        });

        const float thumbnailSize = 80.0f;
        const float cellSize = thumbnailSize + 16.0f;
        const int columnCount = std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x / cellSize));

        std::filesystem::path nextDirectory;
        std::filesystem::path sceneToOpen;

        if (ImGui::BeginTable("ContentGrid", columnCount))
        {
            for (const auto& entry : entries)
            {
                const std::filesystem::path& path = entry.path();
                const std::string fileName = path.filename().string();
                const bool isDirectory = entry.is_directory();
                const bool isScene = path.extension() == SaveManager::SceneExtension;

                ImGui::TableNextColumn();
                ImGui::PushID(fileName.c_str());

                ImGui::Button(isDirectory ? "Folder" : isScene ? "Scene" : "File", ImVec2(thumbnailSize, thumbnailSize));
                if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                {
                    if (isDirectory)
                        nextDirectory = path;
                    else if (isScene)
                        sceneToOpen = path;
                }

                ImGui::TextWrapped("%s", fileName.c_str());
                ImGui::PopID();
            }
            ImGui::EndTable();
        }

        if (ImGui::BeginPopupContextWindow(nullptr, ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
        {
            if (ImGui::MenuItem("New Folder"))
                ProjectManager::Get().CreateFolder(m_CurrentDirectory, "New Folder");

            ImGui::EndPopup();
        }

        if (!nextDirectory.empty())
            m_CurrentDirectory = nextDirectory;

        if (!sceneToOpen.empty() && m_OnSceneOpened)
            m_OnSceneOpened(sceneToOpen);

        ImGui::End();
    }
}
