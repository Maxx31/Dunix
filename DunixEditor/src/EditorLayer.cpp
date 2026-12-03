#include "dxpch.h"
#include "EditorLayer.h"

#include "Dunix/Events/EventDispatcher.h"
#include "Dunix/Renderer/Texture.h"
#include "Dunix/Core/Input.h"
#include "Dunix/Assets/AssetManager.h"
#include "Dunix/Scene/Components.h"
#include "Dunix/Scene/Entity.h"
#include "Dunix/Scene/Scene.h"

#include <GLFW/include/GLFW/glfw3.h>
#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

#include <algorithm>
#include <json/single_include/nlohmann/json.hpp>

#include "Dunix/Managers/ProjectManager.h"
#include "Dunix/Managers/SaveManager.h"

#define DX_BIND_EVENT_FN(fn) std::bind(&fn, this, std::placeholders::_1)

namespace Dunix {
    EditorLayer::EditorLayer()
        : Layer()
    {
        m_Camera = std::make_shared<Camera>(45.0f, 16.0f / 9.0f, 0.1f, 1000.0f);

        m_Camera->SetPosition(glm::vec3(0.0f, 0.0f, 3.0f));
        m_Camera->SetRotation(glm::vec3(0.0f, 30.0f, 0.0f)); // looking along -Z

        m_ContentBrowserPanel = std::make_shared<ContentBrowserPanel>();
        m_ContentBrowserPanel->SetOnSceneOpened([this](const std::filesystem::path& path) { OpenScene(path); });

        m_ProjectSelectionPanel.SetOnProjectOpened([this]() { OnProjectOpened(); });
    }

    EditorLayer::~EditorLayer()
    {
    }

    void EditorLayer::OnAttach()
    {
        //Test values for now, in the future need to get vieport size
        FramebufferSpecification fbSpec;
        fbSpec.Width = 1280;
        fbSpec.Height = 720;
        fbSpec.Attachments = {
            FramebufferTextureFormat::RGBA8,
            FramebufferTextureFormat::RED_INTEGER,
            FramebufferTextureFormat::Depth
        };

        m_Framebuffer = Framebuffer::Create(fbSpec);

        //Empty until a project is opened
        m_ActiveScene = std::make_shared<Scene>();
        m_SceneHierarchyPanel.SetNewContext(m_ActiveScene);
    }

    void EditorLayer::OnProjectOpened()
    {
        ProjectManager& projectManager = ProjectManager::Get();
        m_ContentBrowserPanel->SetRootDirectory(projectManager.GetAssetDirectory());

        const std::string& startScene = projectManager.GetConfig().StartScene;
        if (startScene.empty() || !OpenScene(projectManager.GetProjectDirectory() / startScene))
            NewScene();
    }

    void EditorLayer::SaveProject()
    {
        ProjectManager& projectManager = ProjectManager::Get();

        if (!m_ActiveScenePath.empty())
        {
            SaveManager::Get().SaveScene(m_ActiveScene, m_ActiveScenePath);
            projectManager.GetConfig().StartScene = projectManager.ToProjectRelativePath(m_ActiveScenePath);
        }

        projectManager.SaveProject();
    }

    void EditorLayer::NewScene()
    {
        m_ActiveScene = std::make_shared<Scene>();
        m_ActiveScenePath.clear();
        m_HoveredEntity = {};
        m_SceneHierarchyPanel.SetNewContext(m_ActiveScene);

        CreateDefaultScene();
    }

    bool EditorLayer::OpenScene(const std::filesystem::path& path)
    {
        SharedPtr<Scene> scene = SaveManager::Get().LoadScene(path);
        if (!scene)
            return false;

        m_ActiveScene = scene;
        m_ActiveScenePath = path;
        m_HoveredEntity = {};
        m_SceneHierarchyPanel.SetNewContext(m_ActiveScene);
        return true;
    }

    void EditorLayer::SaveScene()
    {
        //Scene was never saved, ask for a name first
        if (m_ActiveScenePath.empty())
        {
            m_OpenSaveScenePopup = true;
            return;
        }

        SaveManager::Get().SaveScene(m_ActiveScene, m_ActiveScenePath);
    }

    bool EditorLayer::SaveSceneAs(const std::string& name)
    {
        ProjectManager& projectManager = ProjectManager::Get();

        if (name.find_first_of("\\/:*?\"<>|") != std::string::npos)
        {
            m_SaveSceneError = "Name can't contain \\ / : * ? \" < > |";
            return false;
        }

        const std::filesystem::path scenesDirectory = projectManager.GetAssetDirectory() / "Scenes";
        const std::filesystem::path path = scenesDirectory / (name + SaveManager::SceneExtension);

        if (std::filesystem::exists(path))
        {
            m_SaveSceneError = "Scene with this name already exists";
            return false;
        }

        std::error_code error;
        std::filesystem::create_directories(scenesDirectory, error);

        if (!SaveManager::Get().SaveScene(m_ActiveScene, path))
        {
            m_SaveSceneError = "Failed to save scene, check the log";
            return false;
        }

        m_ActiveScenePath = path;

        //First saved scene becomes the one that opens with the project
        if (projectManager.GetConfig().StartScene.empty())
        {
            projectManager.GetConfig().StartScene = projectManager.ToProjectRelativePath(path);
            projectManager.SaveProject();
        }
        return true;
    }

    void EditorLayer::CreateDefaultScene()
    {
        Entity sky = m_ActiveScene->CreateEntity("Sky");
        auto& skyTransform = sky.GetComponent<TransformComponent>();
        skyTransform.Position = glm::vec3(0.0f, 8.0f, 0.0f);
        skyTransform.Scale = glm::vec3(15.0f, 1.0f, 15.0f);
        sky.AddComponent<CubeRendererComponent>(glm::vec4{ 0.4f, 0.7f, 1.0f, 1.0f });

        Entity grass = m_ActiveScene->CreateEntity("Grass");
        auto& grassTransform = grass.GetComponent<TransformComponent>();
        grassTransform.Position = glm::vec3(0.0f, -8.0f, 0.0f);
        grassTransform.Rotation = glm::vec3(0.0f);
        grassTransform.Scale = glm::vec3(15.0f, 1.0f, 15.0f);
        grass.AddComponent<CubeRendererComponent>(glm::vec4{ 0.145f, 0.710f, 0.082f, 1.0f });

        const std::string testModelPath = "assets/models/HumanMesh.obj";
        SharedPtr<Model> testModel = AssetManager::LoadModel(testModelPath);
        if (testModel)
        {
            Entity importedModel = m_ActiveScene->CreateEntity("HumanMesh");
            auto& modelTransform = importedModel.GetComponent<TransformComponent>();
            modelTransform.Position = glm::vec3(-5.0f, 0.0f, 0.0f);
            modelTransform.Rotation = glm::vec3(0.0f);
            modelTransform.Scale = glm::vec3(0.2f);
            importedModel.AddComponent<MeshRendererComponent>(testModel, testModelPath, glm::vec4{ 1.0f, 0.85f, 0.25f, 1.0f });
        }
    }

    void EditorLayer::OnUpdate(Timestep ts)
    {
        m_ActiveScene->OnUpdate(ts);

        FramebufferSpecification spec = m_Framebuffer->GetSpecification();
        if (m_ViewportSize.x > 0.0f && m_ViewportSize.y > 0.0f &&
            (spec.Width != static_cast<uint32_t>(m_ViewportSize.x) || spec.Height != static_cast<uint32_t>(m_ViewportSize.y)))
        {
            m_Framebuffer->Resize(static_cast<uint32_t>(m_ViewportSize.x), static_cast<uint32_t>(m_ViewportSize.y));
        }

        // If we have depth testing in RendererAPI, need to clear depth here.
        m_Framebuffer->Bind();

        RenderCommand::SetClearColor({ 0.137f, 0.137f, 0.137f, 1.0f });
        RenderCommand::Clear();
        m_Framebuffer->ClearAttachment(1, -1);

        UpdateCameraPosition(ts);

        m_ActiveScene->OnRender(*m_Camera);
        CheckForHoveredEntity();

        m_Framebuffer->Unbind();
    }

    void EditorLayer::OnEvent(Event& event)
    {
        EventDispatcher dispatcher(event);
        dispatcher.Dispatch<MouseMovedEvent>(std::bind(&EditorLayer::OnMouseMoved, this, std::placeholders::_1));
        dispatcher.Dispatch<KeyPressedEvent>(std::bind(&EditorLayer::OnKeyPressed, this, std::placeholders::_1));
        dispatcher.Dispatch<MouseButtonPressedEvent>(std::bind(&EditorLayer::OnMousePressed, this, std::placeholders::_1));
        dispatcher.Dispatch<MouseButtonReleasedEvent>(std::bind(&EditorLayer::OnMouseReleased, this, std::placeholders::_1));
    }

    void EditorLayer::OnImGuiRender(Timestep ts)
    {
        Layer::OnImGuiRender(ts);
        
        BeginDockspace();
        
        if (ProjectManager::Get().IsProjectSelected())
        {
            if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_S))
                SaveScene();
            if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_N))
                NewScene();

            DrawEditorElements();
        }
        else
        {
            DrawProjectSelection();
        }

        EndDockspace();
    }

    bool EditorLayer::OnWindowClose(WindowCloseEvent& e)
    {
        return true;
    }

    bool EditorLayer::OnMouseMoved(MouseMovedEvent& e)
    {
        if (!m_ViewportCameraActive)
            return false;

        float xpos = e.GetPosX();
        float ypos = e.GetPosY();

        if (!m_MousePositionSet)
        {
            m_LastMousePosition = { xpos, ypos };
            m_MousePositionSet = true;
            return false;
        }

        float xoffset = xpos - m_LastMousePosition.x;
        float yoffset = m_LastMousePosition.y - ypos;
        m_LastMousePosition = { xpos, ypos };

        const float sensitivity = 0.1f;
        xoffset *= sensitivity;
        yoffset *= sensitivity;

        glm::vec3 rot = m_Camera->GetRotation();
        rot.x += yoffset;
        rot.y -= xoffset;

        rot.x = std::clamp(rot.x, -89.0f, 89.0f);
        if (rot.y > 180.0f)
            rot.y -= 360.0f;
        else if (rot.y < -180.0f)
            rot.y += 360.0f;

        m_Camera->SetRotation(rot);
        return false;
    }

    bool EditorLayer::OnKeyPressed(KeyPressedEvent& e)
    {
        if (e.GetKeyCode() == GLFW_KEY_ESCAPE)
        {
            DeactivateViewportCamera();
            return true;
        }
        return false;
    }

    bool EditorLayer::OnMousePressed(MouseButtonPressedEvent& e)
    {
        if (e.GetButtonCode() == GLFW_MOUSE_BUTTON_RIGHT && m_ViewportHovered)
        {
            ActivateViewportCamera();
            return true;
        }

        if (e.GetButtonCode() == GLFW_MOUSE_BUTTON_LEFT && m_ViewportHovered)
        {
            m_SceneHierarchyPanel.SetSelectedEntity(m_HoveredEntity);
            return true;
        }
        return false;
    }

    bool EditorLayer::OnMouseReleased(MouseButtonReleasedEvent& e)
    {
        if (e.GetButtonCode() == GLFW_MOUSE_BUTTON_RIGHT && m_ViewportCameraActive)
        {
            DeactivateViewportCamera();
            return true;
        }
        return false;
    }

    void EditorLayer::ActivateViewportCamera()
    {
        if (m_ViewportCameraActive)
            return;

        m_ViewportCameraActive = true;
        m_MousePositionSet = false;
        Application::Get().GetWindow().SetCursorLocked(true);
    }

    void EditorLayer::DeactivateViewportCamera()
    {
        if (!m_ViewportCameraActive)
            return;

        m_ViewportCameraActive = false;
        m_MousePositionSet = false;
        Application::Get().GetWindow().SetCursorLocked(false);
    }

    void EditorLayer::UpdateCameraPosition(float dt)
    {
        if (!m_ViewportCameraActive)
            return;

        //TODO: Make it as a parameter that user can set up
        const float DefaultCameraSpeed = 5.0f;

        float speed = DefaultCameraSpeed * dt;
        glm::vec3 pos = m_Camera->GetPosition();
        bool moved = false;

        const bool wPressed = Input::IsKeyPressed(GLFW_KEY_W);
        const bool sPressed = Input::IsKeyPressed(GLFW_KEY_S);
        const bool aPressed = Input::IsKeyPressed(GLFW_KEY_A);
        const bool dPressed = Input::IsKeyPressed(GLFW_KEY_D);

        if (wPressed) { pos += m_Camera->GetForward() * speed; moved = true; }
        if (sPressed) { pos -= m_Camera->GetForward() * speed; moved = true; }
        if (aPressed) { pos -= m_Camera->GetRight() * speed; moved = true; }
        if (dPressed) { pos += m_Camera->GetRight() * speed; moved = true; }

        if (moved)
        {
            m_Camera->SetPosition(pos);
        }
    }

    void EditorLayer::CheckForHoveredEntity()
    {
        auto[mx, my] = ImGui::GetMousePos();
        mx -= m_ViewportBounds[0].x;
        my -= m_ViewportBounds[0].y;
        glm::vec2 viewportSize = m_ViewportBounds[1] - m_ViewportBounds[0];
        my = viewportSize.y - my;
        int mouseX = (int)mx;
        int mouseY = (int)my;

        if (mouseX >= 0 && mouseY >= 0 && mouseX < (int)viewportSize.x && mouseY < (int)viewportSize.y)
        {
            int pixelData = m_Framebuffer->ReadPixel(1, mouseX, mouseY);
            m_HoveredEntity = pixelData == -1 ? Entity() : Entity((entt::entity)pixelData, m_ActiveScene.get());
        }
        else
        {
            m_HoveredEntity = {};
        }
    }

    void EditorLayer::BeginDockspace()
    {
        static bool dockspaceOpen = true;
        static bool firstTime = true;

        ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDocking;
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(viewport->Size);
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoBackground;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("Editor Dockspace", &dockspaceOpen, window_flags);
        ImGui::PopStyleVar(3);

        ImGuiID dockspaceID = ImGui::GetID("EditorDockspace");
        ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_None;

        bool buildDefaultLayout = firstTime && ImGui::DockBuilderGetNode(dockspaceID) == nullptr;
        firstTime = false;

        if (buildDefaultLayout)
        {
            ImGui::DockBuilderRemoveNode(dockspaceID);
            ImGui::DockBuilderAddNode(dockspaceID, dockspaceFlags | ImGuiDockNodeFlags_DockSpace);
            ImGui::DockBuilderSetNodeSize(dockspaceID, viewport->Size);

            ImGuiID dockMainID = dockspaceID;
            ImGuiID dockTopID = 0;
            ImGuiID dockBottomID = 0;
            ImGuiID dockRightID = 0;
            ImGuiID dockRightTopID = 0;
            ImGuiID dockRightBottomID = 0;

            ImGui::DockBuilderSplitNode(dockMainID, ImGuiDir_Up, 0.08f, &dockTopID, &dockMainID);
            ImGui::DockBuilderSplitNode(dockMainID, ImGuiDir_Down, 0.25f, &dockBottomID, &dockMainID);
            ImGui::DockBuilderSplitNode(dockMainID, ImGuiDir_Right, 0.25f, &dockRightID, &dockMainID);
            ImGui::DockBuilderSplitNode(dockRightID, ImGuiDir_Down, 0.45f, &dockRightBottomID, &dockRightTopID);

            ImGui::DockBuilderDockWindow("Top Panel", dockTopID);
            ImGui::DockBuilderDockWindow("Viewport", dockMainID);
            ImGui::DockBuilderDockWindow("Scene Hierarchy", dockRightTopID);
            ImGui::DockBuilderDockWindow("Settings", dockRightBottomID);
            ImGui::DockBuilderDockWindow("Content Browser", dockBottomID);
            ImGui::DockBuilderFinish(dockspaceID);
        }

        ImGui::DockSpace(dockspaceID, ImVec2(0.0f, 0.0f), dockspaceFlags);
    }

    void EditorLayer::DrawProjectSelection()
    {
        //Need a callback from project selection when everything is set and ready
        m_ProjectSelectionPanel.OnImGuiRender();
    }

    void EditorLayer::DrawEditorElements()
    {
        DrawTopPanel();  
        DrawSceneViewport();
        m_SceneHierarchyPanel.OnImGuiRender();
        
        m_ContentBrowserPanel->OnImGuiRender();

        DrawSaveScenePopup();
    }

    void EditorLayer::DrawSceneViewport()
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        auto viewportMinRegion = ImGui::GetWindowContentRegionMin();
        auto viewportMaxRegion = ImGui::GetWindowContentRegionMax();

        auto viewportOffset = ImGui::GetWindowPos();
        m_ViewportBounds[0] = { viewportMinRegion.x + viewportOffset.x, viewportMinRegion.y + viewportOffset.y };
        m_ViewportBounds[1] = { viewportMaxRegion.x + viewportOffset.x, viewportMaxRegion.y + viewportOffset.y };

        m_ViewportFocused = ImGui::IsWindowFocused();
        m_ViewportHovered = ImGui::IsWindowHovered();

        ImVec2 viewportPanelSize = ImGui::GetContentRegionAvail();
        m_ViewportSize = { viewportPanelSize.x, viewportPanelSize.y };

        uint32_t textureID = m_Framebuffer->GetColorAttachmentRendererID();
        ImGui::Image(
            reinterpret_cast<void*>(static_cast<uintptr_t>(textureID)),
            viewportPanelSize,
            ImVec2{ 0, 1 },
            ImVec2{ 1, 0 }
        );

        Application::Get().GetImGuiLayer()->BlockEvents(!(m_ViewportHovered || m_ViewportCameraActive));

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void EditorLayer::DrawTopPanel()
    {
        ImGuiWindowClass windowClass;
        windowClass.DockNodeFlagsOverrideSet = ImGuiDockNodeFlags_NoTabBar;
        ImGui::SetNextWindowClass(&windowClass);
        
        ImGui::Begin("Top Panel", nullptr, ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoTitleBar);

        if (ImGui::BeginMenuBar())
        {
            if (ImGui::BeginMenu("File"))
            {
                if (ImGui::MenuItem("New Scene", "Ctrl+N"))
                    NewScene();
                if (ImGui::MenuItem("Save Scene", "Ctrl+S"))
                    SaveScene();
                if (ImGui::MenuItem("Save Scene As..."))
                    m_OpenSaveScenePopup = true;

                ImGui::Separator();

                if (ImGui::MenuItem("Save Project"))
                    SaveProject();

                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }

        const std::string sceneName = m_ActiveScenePath.empty() ? "Untitled" : m_ActiveScenePath.stem().string();
        ImGui::Text("%s - %s", ProjectManager::Get().GetConfig().Name.c_str(), sceneName.c_str());

        ImGui::End();
    }

    void EditorLayer::DrawSaveScenePopup()
    {
        //OpenPopup has to be called from the same window as BeginPopupModal, not from the menu
        if (m_OpenSaveScenePopup)
        {
            m_OpenSaveScenePopup = false;
            m_SaveSceneError.clear();
            ImGui::OpenPopup("Save Scene");
        }

        if (ImGui::BeginPopupModal("Save Scene", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::InputText("Scene Name", m_SceneNameBuffer, sizeof(m_SceneNameBuffer));

            if (!m_SaveSceneError.empty())
                ImGui::TextColored(ImVec4(0.9f, 0.3f, 0.3f, 1.0f), "%s", m_SaveSceneError.c_str());

            if (ImGui::Button("Save") && m_SceneNameBuffer[0] != '\0')
            {
                if (SaveSceneAs(m_SceneNameBuffer))
                {
                    m_SceneNameBuffer[0] = '\0';
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
                ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }
    }

    void EditorLayer::EndDockspace()
    {
        ImGui::End();
    }
}
