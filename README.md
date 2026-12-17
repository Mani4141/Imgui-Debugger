# imgui-starter

Author: <Manvir Sohi>


WHAT I ADDED

New files:
  • Logger.h / Logger.cpp
      - Thread-safe logger used across the project.
      - Writes to both an in-memory ring buffer (for UI) and a timestamped file.
      - API: Logger::Init(), ::Shutdown(), ::Info/::Warn/::Error(channel,msg),
             ::Snapshot(), ::Clear(), ::SetMaxEntries().
      - File output path: ./logs/log_YYYYMMDD_HHMMSS.txt (relative to the EXE).

  • LogPanel.h / LogPanel.cpp
      - Dear ImGui “Game Log” window used during development.
      - Features:
          - Buttons: Options, Clear, Test Info/Warning/Error
          - Level filtering (Info/Warn/Error), search (ImGuiTextFilter),
            Pause (freeze view), Copy Visible, timestamps toggle, auto-scroll
          - Colored lines (info=light, warn=yellow, error=red)
          - Right-click “Copy line” on any log row
      - Safe per-row IDs to avoid ImGui “id != 0” assertion.

Existing files updated:
  • Application.cpp (ClassGame namespace)
      - GameStartUp():
          - Calls Logger::Init() and writes startup messages.
          - (Optional) DockSpaceOverViewport enabled for docking workflows.
      - RenderGame():
          - Draws LogPanel every frame (g_showLog toggleable).
          - Adds a "Game Control" window with three test buttons that log:
              • Logger::Info("GAME", "Player made a move")
              • Logger::Warn("GAME", "Invalid move attempted")
              • Logger::Error("GAME", "Game state corrupted")
          - ImGui::ShowDemoWindow() kept (useful for graders).
      - EndOfTurn():
          - Example turn log: Logger::Info("TURN", "End of turn reached")
      - GameShutdown():
          - Calls Logger::Info("APP", "Shutting down") and Logger::Shutdown().

  • CMakeLists.txt
      - Added sources: Logger.cpp, LogPanel.cpp
      - target_include_directories(demo PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/imgui)
      - Windows links (MinGW): d3d11 d3dcompiler dxgi user32 gdi32 winmm imm32 dwmapi
      - CMAKE_EXPORT_COMPILE_COMMANDS ON for better IntelliSense.

HOW TO USE THE LOGGER (throughout the quarter)
----------------------------------------------
  - Include "Logger.h" and call one of:
        Logger::Info("CHANNEL", "message");
        Logger::Warn("CHANNEL", "message");
        Logger::Error("CHANNEL", "message");
  - Open the "Game Log" window to see live messages with filters/search.
  - All messages are also appended to the current log file in ./logs/.
  - On exit, ensure GameShutdown() is called so the file flushes cleanly.

DESIGN NOTES
------------
  - Chose a single static Logger for simple global usage (no external deps).
  - UI decoupled from logging core (LogPanel consumes Logger::Snapshot()).
  - Ring buffer keeps UI fast; file sink persists the full history.
  - ImGuiTextFilter enables flexible queries (e.g., "net error -timeout").
  - Per-row ImGui::PushID(i) + BeginPopupContextItem("##ctx") avoids zero-ID
    assertions when opening context menus.

QUESTIONS I ASKED / CLARIFICATIONS
----------------------------------
  - Confirmed that a custom in-app console is required (not only demo logging).
  - Verified that logs must also persist to a file across sessions.
  - Confirmed graders will test on the same OS listed here (Windows).
  - Used a little bit of chatgpt as well as a lot of opensourced githubs and google.



## Logger V2 (development)
Original Logger API preserved. Added sequence IDs, revision-aware snapshots, retained/evicted counters, memory-only initialization, nonthrowing directory failure handling, shared case-insensitive message/channel filtering, exact channel filter, pause, copy, timestamps, and per-row context menu. Info filter is now exact Info; Warn+ includes warnings/errors. Clear resets session counts and retained entries, but sequence IDs remain monotonic. File sink remains synchronous, flushed per entry; browser uses memory only. No async logger or throughput claims. Run `c++ -std=c++17 -pthread Logger.cpp tests/logger_test.cpp -I. -o logger-test && ./logger-test`.
