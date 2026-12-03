#pragma once

#include <Dunix.h>

#include "Panels/SceneHierarchyPanel.h"
#include "Panels/ContentBrowserPanel.h"
#include "Panels/ProjectSelectionPanel.h"

#include "Dunix/Core/Timestep.h"
#include "Dunix/Core/Layer.h"

#include "Dunix/Events/KeyEvent.h"
#include "Dunix/Events/MouseEvent.h"

#include "Dunix/Renderer/Shader.h"
#include "Dunix/Renderer/Buffer.h"
#include "Dunix/Renderer/Camera.h"
#include "Dunix/Renderer/RenderCommand.h"

#include <filesystem>
#include <string>

namespace Dunix
{
	class EditorLayer : public Layer
	{
	public:
		EditorLayer();
		~EditorLayer() override;

		void OnAttach() override;
		void OnUpdate(Timestep ts) override;
		void OnEvent(Event& e) override;
		void OnImGuiRender(Timestep ts) override;

	private:
		bool OnWindowClose(WindowCloseEvent& e);
		bool OnKeyPressed(KeyPressedEvent& e);

		bool OnMouseMoved(MouseMovedEvent& e);
		bool OnMousePressed(MouseButtonPressedEvent& e);
		bool OnMouseReleased(MouseButtonReleasedEvent& e);

		void OnProjectOpened();
		void SaveProject();

		void NewScene();
		bool OpenScene(const std::filesystem::path& path);
		void SaveScene();
		bool SaveSceneAs(const std::string& name);

		void CreateDefaultScene();
		void UpdateCameraPosition(float dt);
		void CheckForHoveredEntity();
		void ActivateViewportCamera();
		void DeactivateViewportCamera();

		//ImGui UI related funcs
		void BeginDockspace();
		void DrawProjectSelection();
		void DrawEditorElements();

		void DrawSceneViewport();
		void DrawTopPanel();
		void DrawSaveScenePopup();
		void EndDockspace();

	private:
		SharedPtr<class Camera> m_Camera;
		class VertexArray* m_VA;
		class VertexBuffer* m_VBO;
		class IndexBuffer* m_IBO;

		class Shader* m_Shader;
		SharedPtr<Framebuffer> m_Framebuffer;

		SharedPtr<class Texture3D> m_TestTexture;
		SharedPtr<class Scene> m_ActiveScene;
		std::filesystem::path m_ActiveScenePath;

		Entity m_HoveredEntity;

		bool m_OpenSaveScenePopup = false;
		char m_SceneNameBuffer[128] = "";
		std::string m_SaveSceneError;

		bool  m_ViewportFocused = false;
		bool  m_ViewportHovered = false;
		bool  m_ViewportCameraActive = false;
		bool  m_MousePositionSet = false;

		glm::vec2 m_LastMousePosition = { 0.0f, 0.0f };
		glm::vec2 m_ViewportSize = { 0.0f, 0.0f };
		glm::vec2 m_ViewportBounds[2] = {};

		//Panels
		ProjectSelectionPanel m_ProjectSelectionPanel;
		SceneHierarchyPanel m_SceneHierarchyPanel;
		SharedPtr<ContentBrowserPanel> m_ContentBrowserPanel;
	};
}

