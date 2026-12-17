#include "LogPanel.h"
#include "imgui/imgui.h"
#include <string>
#include <vector>
static ImVec4 ColorFor(LogLevel l){
    switch(l){case LogLevel::Info:return ImVec4(.8f,.8f,.8f,1);case LogLevel::Warn:return ImVec4(1,.85f,.3f,1);case LogLevel::Error:return ImVec4(1,.35f,.35f,1);}
    return ImVec4(1,1,1,1);
}
void LogPanel::Draw(bool* open){
    if(!ImGui::Begin("Game Log",open)){ImGui::End();return;}
    if(ImGui::Button("Clear")){Logger::Clear();m_pause=false;}
    ImGui::SameLine();ImGui::Checkbox("Pause view",&m_pause);
    ImGui::SameLine();ImGui::Checkbox("Auto-scroll",&m_autoScroll);
    ImGui::SameLine();ImGui::Checkbox("Timestamps",&m_timestamps);
    if(ImGui::Button("Test Info"))Logger::Info("GAME","This is a test info message");
    ImGui::SameLine();if(ImGui::Button("Test Warning"))Logger::Warn("GAME","This is a test warning message");
    ImGui::SameLine();if(ImGui::Button("Test Error"))Logger::Error("GAME","This is a test error message");
    bool changed=false;if(!m_pause){changed=Logger::ReadView(m_view,m_revision);if(changed)m_revision=m_view.revision;}
    ImGui::RadioButton("All",&m_filter,0);ImGui::SameLine();ImGui::RadioButton("Info",&m_filter,1);ImGui::SameLine();ImGui::RadioButton("Warn+",&m_filter,2);ImGui::SameLine();ImGui::RadioButton("Error",&m_filter,3);
    ImGui::InputTextWithHint("##search","Search messages or channels",m_search,sizeof(m_search));
    ImGui::InputTextWithHint("##channel","Exact channel (optional)",m_channel,sizeof(m_channel));
    std::vector<const LogEntry*> visible;
    for(const auto& e:m_view.entries)if(Logger::Matches(e,m_filter,m_search,m_channel))visible.push_back(&e);
    ImGui::Text("%zu visible | %zu retained / %zu | %llu evicted",visible.size(),m_view.entries.size(),m_view.capacity,(unsigned long long)m_view.evicted);
    ImGui::TextUnformatted(m_view.fileEnabled?"File sink active":m_view.fileError.empty()?"Memory only":m_view.fileError.c_str());
    if(ImGui::Button("Copy visible")){
        std::string text;for(auto e:visible)text+=Logger::FormatLine(*e,m_timestamps)+"\n";ImGui::SetClipboardText(text.c_str());
    }
    ImGui::Separator();
    ImGui::BeginChild("log_scroller",ImVec2(0,0),ImGuiChildFlags_Border,ImGuiWindowFlags_AlwaysVerticalScrollbar);
    const bool follow=ImGui::GetScrollY()>=ImGui::GetScrollMaxY()-2;
    for(auto e:visible){
        std::string id=std::to_string(e->sequence),line=Logger::FormatLine(*e,m_timestamps);
        ImGui::PushID(id.c_str());ImGui::PushStyleColor(ImGuiCol_Text,ColorFor(e->level));ImGui::TextUnformatted(line.c_str());ImGui::PopStyleColor();
        if(ImGui::BeginPopupContextItem("row")){if(ImGui::MenuItem("Copy line"))ImGui::SetClipboardText(line.c_str());ImGui::EndPopup();}
        ImGui::PopID();
    }
    if(changed&&m_autoScroll&&follow)ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();ImGui::End();
}
