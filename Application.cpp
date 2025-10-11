/*  CMPM 123 — Logging System (Dear ImGui + file)

    Added:
      - Logger.h/.cpp: thread-safe logger; UI ring buffer + logs/log_*.txt file sink
      - LogPanel.h/.cpp: “Game Log” ImGui window (Options/Clear/Test buttons,
        level filters, search, Pause, Copy Visible, timestamps, auto-scroll, colors)

    Integrated:
      - GameStartUp(): Logger::Init() + startup logs
      - RenderGame(): draw LogPanel; “Game Control” window with 3 test log buttons
      - EndOfTurn(): example turn log
      - GameShutdown(): final log + Logger::Shutdown()

    CMake:
      - Added Logger.cpp, LogPanel.cpp; include imgui/; link d3d11 d3dcompiler dxgi
        user32 gdi32 winmm imm32 dwmapi on Windows

    Use anywhere:
      Logger::Info("CHANNEL","msg"); Logger::Warn(...); Logger::Error(...);
*/



// Application.cpp
#include "Application.h"
#include "imgui/imgui.h"

// Logging system (from Step 1)
#include "Logger.h"
#include "LogPanel.h"

namespace {

// Local module state for the log UI
LogPanel g_logPanel;
bool     g_showLog = true;

} // namespace

namespace ClassGame {

    //
    // game starting point
    // called by the main render loop in main.cpp
    //
    void GameStartUp()
    {
        // Initialize file + UI logging
        Logger::Init();                          // creates logs/log_YYYYMMDD_HHMMSS.txt
        Logger::Info("APP",  "Application initialized");
        Logger::Info("GAME", "Game started successfully");

        // Optional: enable docking if not already enabled elsewhere
        // ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    }

    //
    // game render loop
    // called every frame by the main render loop in main.cpp
    //
    void RenderGame()
    {
        // Nice quality-of-life: a full-viewport docking space (optional)
        ImGui::DockSpaceOverViewport();

        // Keep the ImGui demo available for graders/reference (optional)
        ImGui::ShowDemoWindow();

        // --- Your assignment panel: Game Log (UI backed by Logger) ---
        if (g_showLog) g_logPanel.Draw(&g_showLog);

        // --- Simple control panel with test buttons that log to both UI and file ---
        if (ImGui::Begin("Game Control")) {
            ImGui::TextUnformatted("This is the main game control panel.");
            if (ImGui::Button("Log Game Event")) Logger::Info("GAME", "Player made a move");
            ImGui::SameLine();
            if (ImGui::Button("Log Warning"))    Logger::Warn("GAME", "Invalid move attempted");
            ImGui::SameLine();
            if (ImGui::Button("Log Error"))      Logger::Error("GAME", "Game state corrupted");
            ImGui::End();
        }

        // --- (Optional) keep your quick ImGui Log demo window for comparison ---
        ImGui::Begin("ImGui Log Demo");
        ImGui::LogButtons();
        if (ImGui::Button("Copy \"Hello, world!\" to clipboard")) {
            ImGui::LogToClipboard();
            ImGui::LogText("Hello, world!");
            ImGui::LogFinish();
        }
        ImGui::End();
    }

    //
    // end turn is called by the game code at the end of each turn
    // this is where we could check for a winner, etc.
    //
    void EndOfTurn()
    {
        Logger::Info("TURN", "End of turn reached");
    }

    //
    // call this once on program exit (before destroying ImGui / window)
    //
    void GameShutdown()
    {
        Logger::Info("APP", "Shutting down");
        Logger::Shutdown();
    }
} // namespace ClassGame
