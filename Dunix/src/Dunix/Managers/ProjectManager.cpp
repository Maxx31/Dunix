#include "dxpch.h"
#include "ProjectManager.h"

#include <algorithm>
#include <nlohmann/json.hpp>

#include "SaveManager.h"

namespace Dunix
{
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ProjectConfig, FormatVersion, Name, AssetDirectory, StartScene)

    static constexpr int CurrentProjectFormatVersion = 1;

    ProjectManager* ProjectManager::m_Instance = nullptr;

    ProjectManager::ProjectManager()
    {
        m_Instance = this;
    }

    ProjectManager::~ProjectManager()
    {
        m_Instance = nullptr;
    }

    std::vector<std::filesystem::path> ProjectManager::FindProjects() const
    {
        std::vector<std::filesystem::path> projects;

        std::error_code error;
        for (const auto& projectFolder : std::filesystem::directory_iterator(ProjectsDirectory, error))
        {
            if (!projectFolder.is_directory(error))
                continue;

            for (const auto& file : std::filesystem::directory_iterator(projectFolder.path(), error))
            {
                if (file.path().extension() == ProjectExtension)
                {
                    projects.push_back(file.path());
                    break;
                }
            }
        }

        std::sort(projects.begin(), projects.end());
        return projects;
    }

    bool ProjectManager::CreateProject(const std::string& name, const std::filesystem::path& location)
    {
        const std::filesystem::path projectDirectory = location / name;
        if (std::filesystem::exists(projectDirectory))
        {
            DX_CORE_ERROR("Project folder {} already exists", projectDirectory.string());
            return false;
        }

        ProjectConfig config;
        config.Name = name;

        std::error_code error;
        std::filesystem::create_directories(projectDirectory / config.AssetDirectory / "Scenes", error);
        if (error)
        {
            DX_CORE_ERROR("Failed to create folders for project {}: {}", name, error.message());
            return false;
        }

        const std::filesystem::path projectFile = projectDirectory / (name + ProjectExtension);
        if (!SaveManager::WriteJsonFile(projectFile, nlohmann::json(config)))
        {
            DX_CORE_ERROR("Failed to write project file {}", projectFile.string());
            return false;
        }

        m_Config = config;
        m_ProjectFile = projectFile;
        m_ProjectSelected = true;
        return true;
    }

    bool ProjectManager::OpenProject(const std::filesystem::path& projectFile)
    {
        std::optional<nlohmann::json> projectJson = SaveManager::ReadJsonFile(projectFile);
        if (!projectJson)
        {
            DX_CORE_ERROR("Can't read project file {}", projectFile.string());
            return false;
        }

        ProjectConfig config;
        try
        {
            config = projectJson->get<ProjectConfig>();
        }
        catch (const nlohmann::json::exception& e)
        {
            DX_CORE_ERROR("Project file {} is broken: {}", projectFile.string(), e.what());
            return false;
        }

        if (config.FormatVersion > CurrentProjectFormatVersion)
        {
            DX_CORE_ERROR("Project {} was saved by a newer version of Dunix", projectFile.string());
            return false;
        }

        m_Config = config;
        m_ProjectFile = projectFile;
        m_ProjectSelected = true;
        return true;
    }

    bool ProjectManager::SaveProject()
    {
        if (!m_ProjectSelected)
            return false;

        m_Config.FormatVersion = CurrentProjectFormatVersion;
        if (!SaveManager::WriteJsonFile(m_ProjectFile, nlohmann::json(m_Config)))
        {
            DX_CORE_ERROR("Failed to save project file {}", m_ProjectFile.string());
            return false;
        }
        return true;
    }

    std::string ProjectManager::ToProjectRelativePath(const std::filesystem::path& path) const
    {
        return path.lexically_relative(GetProjectDirectory()).generic_string();
    }

    std::filesystem::path ProjectManager::CreateFolder(const std::filesystem::path& parent, const std::string& name)
    {
        std::filesystem::path folder = parent / name;
        for (int i = 1; std::filesystem::exists(folder); ++i)
            folder = parent / (name + " (" + std::to_string(i) + ")");

        std::error_code error;
        if (!std::filesystem::create_directory(folder, error))
        {
            DX_CORE_ERROR("Failed to create folder {}: {}", folder.string(), error.message());
            return {};
        }
        return folder;
    }
}
