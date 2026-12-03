#pragma once

#include "Dunix/Core/Core.h"
#include "Dunix/Core/Log.h"
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace Dunix
{
    struct ProjectConfig
    {
        int FormatVersion = 1;
        std::string Name;
        std::string AssetDirectory = "Assets";
        //Relative to the project folder, empty means a new scene on open
        std::string StartScene;
    };

    class DUNIX_API ProjectManager
    {
    public:
        ProjectManager();
        virtual ~ProjectManager();

        static constexpr const char* ProjectsDirectory = "Projects";
        static constexpr const char* ProjectExtension = ".dxprj";

        //Returns paths to every .dxprj inside Projects/<ProjectName>/
        std::vector<std::filesystem::path> FindProjects() const;

        bool CreateProject(const std::string& name, const std::filesystem::path& location = ProjectsDirectory);
        bool OpenProject(const std::filesystem::path& projectFile);
        bool SaveProject();

        bool IsProjectSelected() const {return m_ProjectSelected;}

        ProjectConfig& GetConfig() { return m_Config; }
        const ProjectConfig& GetConfig() const { return m_Config; }

        std::filesystem::path GetProjectDirectory() const { return m_ProjectFile.parent_path(); }
        std::filesystem::path GetAssetDirectory() const { return GetProjectDirectory() / m_Config.AssetDirectory; }
        std::string ToProjectRelativePath(const std::filesystem::path& path) const;

        //Creates "name", or "name (1)", "name (2)"... if it already exists
        std::filesystem::path CreateFolder(const std::filesystem::path& parent, const std::string& name);

        static ProjectManager& Get()
        {
            if (!m_Instance){ DX_CORE_ERROR("Project manager instance is null!");}
            return *m_Instance;
        }

    private:
        static ProjectManager* m_Instance;

        ProjectConfig m_Config;
        std::filesystem::path m_ProjectFile;
        bool m_ProjectSelected = false;
    };

    inline std::unique_ptr<ProjectManager> CreateProjectManager()
    {
        return std::make_unique<ProjectManager>();
    }
}
