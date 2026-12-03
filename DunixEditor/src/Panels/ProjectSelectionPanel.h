#pragma once

namespace Dunix
{
    enum class EProjectAction { Create, Open };
    
    class ProjectSelectionPanel
    {
    public:
        ProjectSelectionPanel();

        void OnImGuiRender();
        
    private:
        void OpenProjectNamePopup();
        
        EProjectAction m_PendingAction = EProjectAction::Create;
        char m_ProjectName[128] = "";
    };
}
