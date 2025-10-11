#include "LogPanel.h"
#include "imgui/imgui.h"

static ImVec4 ColorFor(LogLevel l) {
    switch (l) {
        case LogLevel::Info:  return ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
        case LogLevel::Warn:  return ImVec4(1.0f, 0.85f, 0.30f, 1.0f);
        case LogLevel::Error: return ImVec4(1.0f, 0.35f, 0.35f, 1.0f);
    }
    return ImVec4(1,1,1,1);
}

static bool PassesFilter(const LogEntry& e, int filter, const char* search) {
    if (filter == 3 && e.level != LogLevel::Error) return false;
    if (filter == 2 && e.level == LogLevel::Info)  return false;
    if (filter == 1) { /* Info+ is everything */ }
    if (search && *search) {
        std::string s = e.text + " " + e.channel;
        return s.find(search) != std::string::npos;
    }
    return true;
}

void LogPanel::Draw(bool* open) {
    if (!ImGui::Begin("Game Log", open)) {
        ImGui::End();
        return;
    }

    if (ImGui::Button("Options")) ImGui::OpenPopup("options");
    ImGui::SameLine();
    if (ImGui::Button("Clear"))   Logger::Clear();
    ImGui::SameLine();
    if (ImGui::Button("Test Info"))    Logger::Info ("GAME", "This is a test info message");
    ImGui::SameLine();
    if (ImGui::Button("Test Warning")) Logger::Warn ("GAME", "This is a test warning message");
    ImGui::SameLine();
    if (ImGui::Button("Test Error"))   Logger::Error("GAME", "This is a test error message");

    if (ImGui::BeginPopup("options")) {
        ImGui::Checkbox("Auto-scroll", &m_autoScroll);
        ImGui::EndPopup();
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Filter:"); ImGui::SameLine();
    ImGui::RadioButton("All",   &m_filter, 0); ImGui::SameLine();
    ImGui::RadioButton("Info+", &m_filter, 1); ImGui::SameLine();
    ImGui::RadioButton("Warn+", &m_filter, 2); ImGui::SameLine();
    ImGui::RadioButton("Error", &m_filter, 3);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(180.0f);
    ImGui::InputTextWithHint("##search", "search text...", m_search, sizeof(m_search));

    ImGui::Separator();
    ImGui::BeginChild("log_scroller", ImVec2(0, 0), ImGuiChildFlags_Border, ImGuiWindowFlags_AlwaysVerticalScrollbar);

    auto entries = Logger::Snapshot();
    for (const auto& e : entries) {
        if (!PassesFilter(e, m_filter, m_search)) continue;

        // Format time
        using namespace std::chrono;
        auto t  = system_clock::to_time_t(e.time);
        auto ms = duration_cast<milliseconds>(e.time.time_since_epoch()) % 1000;
        std::tm tm{};
    #if defined(_WIN32)
        localtime_s(&tm, &t);
    #else
        localtime_r(&t, &tm);
    #endif
        char timebuf[32];
        std::snprintf(timebuf, sizeof(timebuf), "%02d:%02d:%02d.%03d",
                      tm.tm_hour, tm.tm_min, tm.tm_sec, (int)ms.count());

        ImGui::PushStyleColor(ImGuiCol_Text, ColorFor(e.level));
        ImGui::Text("[%s] [%s] [%s] %s",
                    timebuf,
                    e.level == LogLevel::Info ? "INFO" : e.level == LogLevel::Warn ? "WARN" : "ERROR",
                    e.channel.c_str(),
                    e.text.c_str());
        ImGui::PopStyleColor();
    }

    if (m_autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        ImGui::SetScrollHereY(1.0f);

    ImGui::EndChild();
    ImGui::End();
}
