// ============================================================
//  Multi-Process Customer Service System
//  OS Project – 4th Semester
//  Language : C++  |  GUI : Dear ImGui + SDL2 + OpenGL3
//  OS Calls : fork, wait, exit, getpid, getppid,
//             open, read, write, close
// ============================================================

#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#include <SDL.h>
#include <SDL_opengl.h>

#include "scheduler.h"
#include "process_manager.h"
#include "file_handler.h"
#include "logger.h"

#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <cstring>
#include <sstream>
#include <unistd.h>

// ── Global singletons ────────────────────────────────────────
Scheduler      g_sched;
ProcessManager g_procMgr;
FileHandler    g_file;
Logger         g_log;

std::atomic<bool> g_processRunning{false};

// ── Helper: add a log entry from any thread ──────────────────
void addLog(const std::string& msg, const std::string& type = "system") {
    g_log.log(msg, type);
}

// ── Colour helpers ───────────────────────────────────────────
static const ImVec4 cGreen  {0.20f, 0.85f, 0.45f, 1.0f};
static const ImVec4 cRed    {0.90f, 0.25f, 0.25f, 1.0f};
static const ImVec4 cBlue   {0.30f, 0.65f, 1.00f, 1.0f};
static const ImVec4 cYellow {1.00f, 0.85f, 0.10f, 1.0f};
static const ImVec4 cOrange {1.00f, 0.55f, 0.10f, 1.0f};
static const ImVec4 cPurple {0.75f, 0.35f, 1.00f, 1.0f};
static const ImVec4 cGray   {0.55f, 0.55f, 0.55f, 1.0f};

// ── UI state ─────────────────────────────────────────────────
static char  s_name[128]    = "";
static int   s_priority     = 1;
static int   s_burstTime    = 5;
static int   s_algo         = 0;   // 0=FCFS 1=Priority 2=RoundRobin
static int   s_quantum      = 2;
static std::vector<Customer> s_results;
static std::string           s_fileContent;

// ════════════════════════════════════════════════════════════
int main(int, char**)
{
    // ── SDL2 init ────────────────────────────────────────────
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        printf("SDL Error: %s\n", SDL_GetError());
        return -1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* window = SDL_CreateWindow(
        "Multi-Process Customer Service System  |  OS Project",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1350, 760,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );
    SDL_GLContext glCtx = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, glCtx);
    SDL_GL_SetSwapInterval(1);

    // ── ImGui init ───────────────────────────────────────────
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding  = 8.0f;
    style.FrameRounding   = 5.0f;
    style.GrabRounding    = 4.0f;
    style.TabRounding     = 4.0f;
    style.ItemSpacing     = {8, 7};
    style.FramePadding    = {8, 5};
    style.Colors[ImGuiCol_WindowBg]      = {0.09f, 0.09f, 0.11f, 1.0f};
    style.Colors[ImGuiCol_ChildBg]       = {0.11f, 0.11f, 0.14f, 1.0f};
    style.Colors[ImGuiCol_Button]        = {0.18f, 0.38f, 0.72f, 1.0f};
    style.Colors[ImGuiCol_ButtonHovered] = {0.26f, 0.50f, 0.92f, 1.0f};
    style.Colors[ImGuiCol_ButtonActive]  = {0.14f, 0.30f, 0.60f, 1.0f};
    style.Colors[ImGuiCol_Header]        = {0.18f, 0.38f, 0.72f, 0.55f};
    style.Colors[ImGuiCol_HeaderHovered] = {0.26f, 0.50f, 0.92f, 0.80f};
    style.Colors[ImGuiCol_Tab]           = {0.14f, 0.14f, 0.18f, 1.0f};
    style.Colors[ImGuiCol_TabHovered]    = {0.26f, 0.50f, 0.92f, 0.80f};
    style.Colors[ImGuiCol_TabActive]     = {0.18f, 0.38f, 0.72f, 1.0f};
    style.Colors[ImGuiCol_FrameBg]       = {0.16f, 0.16f, 0.20f, 1.0f};
    style.Colors[ImGuiCol_SliderGrab]    = {0.30f, 0.55f, 1.00f, 1.0f};

    ImGui_ImplSDL2_InitForOpenGL(window, glCtx);
    ImGui_ImplOpenGL3_Init("#version 130");

    // ── Callbacks so sub-systems can log ─────────────────────
    g_procMgr.logCallback = [](const std::string& m, const std::string& t){ addLog(m,t); };
    g_file.logCallback    = [](const std::string& m, const std::string& t){ addLog(m,t); };

    // ── Startup log ──────────────────────────────────────────
    addLog("=== System Started ===", "system");
    addLog("Main process  PID  = " + std::to_string(getpid()),  "system");
    addLog("Parent process PPID = " + std::to_string(getppid()), "system");

    // ════════════════════════════════════════════════════════
    //  MAIN LOOP
    // ════════════════════════════════════════════════════════
    bool running = true;
    while (running)
    {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            ImGui_ImplSDL2_ProcessEvent(&ev);
            if (ev.type == SDL_QUIT) running = false;
            if (ev.type == SDL_WINDOWEVENT &&
                ev.window.event == SDL_WINDOWEVENT_CLOSE &&
                ev.window.windowID == SDL_GetWindowID(window))
                running = false;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // ── Full-screen main window ───────────────────────────
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("##Root", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove     | ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoScrollbar);

        // ── Title bar ────────────────────────────────────────
        ImGui::PushStyleColor(ImGuiCol_Text, cBlue);
        ImGui::SetWindowFontScale(1.45f);
        ImGui::Text("  Multi-Process Customer Service System");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleColor();

        ImGui::SameLine(0, 30);
        ImGui::PushStyleColor(ImGuiCol_Text, cGray);
        ImGui::Text("OS Project  |  PID: %d  |  PPID: %d  |  C++ + ImGui",
            (int)getpid(), (int)getppid());
        ImGui::PopStyleColor();
        ImGui::Separator();
        ImGui::Spacing();

        // ── Layout ───────────────────────────────────────────
        const float leftW  = 310.0f;
        const float rightW = io.DisplaySize.x - leftW - 18.0f;

        // ══════════════════════════════════════════════════════
        //  LEFT PANEL
        // ══════════════════════════════════════════════════════
        ImGui::BeginChild("LeftPanel", {leftW, -1}, true);

        // ── Add Customer ─────────────────────────────────────
        ImGui::PushStyleColor(ImGuiCol_Text, cYellow);
        ImGui::Text("  Add Customer");
        ImGui::PopStyleColor();
        ImGui::Separator(); ImGui::Spacing();

        ImGui::Text("Customer Name:");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##cname", s_name, sizeof(s_name));

        ImGui::Spacing();
        ImGui::Text("Priority  (1 = Highest  |  5 = Lowest):");
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderInt("##pri", &s_priority, 1, 5);

        ImGui::Spacing();
        ImGui::Text("Service Time (units):");
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderInt("##burst", &s_burstTime, 1, 10);

        ImGui::Spacing();
        if (ImGui::Button(" + Add Customer ", {-1, 36})) {
            if (strlen(s_name) > 0) {
                g_sched.addCustomer(s_name, s_priority, s_burstTime);
                addLog("Customer added: " + std::string(s_name) +
                    "  Priority=" + std::to_string(s_priority) +
                    "  BurstTime=" + std::to_string(s_burstTime), "schedule");
                memset(s_name, 0, sizeof(s_name));
            }
        }

        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();

        // ── Scheduling ───────────────────────────────────────
        ImGui::PushStyleColor(ImGuiCol_Text, cYellow);
        ImGui::Text("  Scheduling Algorithm");
        ImGui::PopStyleColor();
        ImGui::Separator(); ImGui::Spacing();

        ImGui::RadioButton("FCFS  (First Come First Serve)", &s_algo, 0);
        ImGui::RadioButton("Priority Scheduling",            &s_algo, 1);
        ImGui::RadioButton("Round Robin",                    &s_algo, 2);

        if (s_algo == 2) {
            ImGui::Spacing();
            ImGui::Text("Time Quantum:");
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("##q", &s_quantum, 1, 5);
        }

        ImGui::Spacing();
        if (ImGui::Button(" Run Scheduling ", {-1, 36})) {
            if (!g_sched.customers.empty()) {
                const char* algoName[] = {"FCFS","Priority","Round Robin"};
                if (s_algo == 0)      s_results = g_sched.runFCFS();
                else if (s_algo == 1) s_results = g_sched.runPriority();
                else                  s_results = g_sched.runRoundRobin(s_quantum);
                addLog(std::string(algoName[s_algo]) + " scheduling executed  (" +
                    std::to_string(s_results.size()) + " customers)", "schedule");
            }
        }

        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();

        // ── OS Process Management ────────────────────────────
        ImGui::PushStyleColor(ImGuiCol_Text, cYellow);
        ImGui::Text("  OS Process Management");
        ImGui::PopStyleColor();
        ImGui::Separator(); ImGui::Spacing();

        if (g_processRunning) {
            ImGui::PushStyleColor(ImGuiCol_Text, cOrange);
            ImGui::Text("  Processing... please wait");
            ImGui::PopStyleColor();
        } else {
            if (ImGui::Button(" Create OS Processes (fork) ", {-1, 36})) {
                if (!g_sched.customers.empty()) {
                    g_processRunning = true;
                    g_procMgr.clear();
                    addLog("── Starting process creation ──", "process");
                    // Run in background thread so GUI stays responsive
                    std::thread([]{
                        for (auto& c : g_sched.customers) {
                            pid_t pid = g_procMgr.createProcess(c.name, c.burstTime);
                            (void)pid;
                        }
                        g_procMgr.waitAll();
                        addLog("── All child processes finished ──", "process");
                        g_processRunning = false;
                    }).detach();
                }
            }
        }

        ImGui::Spacing();
        if (ImGui::Button(" Save Records to File ", {-1, 36})) {
            if (!s_results.empty()) {
                addLog("── Writing records to file ──", "file");
                for (auto& c : s_results) {
                    std::ostringstream oss;
                    oss << "ID:" << c.id
                        << "  Name:" << c.name
                        << "  Priority:P" << c.priority
                        << "  BurstTime:" << c.burstTime
                        << "  WaitTime:" << c.waitingTime
                        << "  Turnaround:" << c.turnaroundTime;
                    g_file.writeRecord(oss.str());
                }
                s_fileContent = g_file.readAll();
            }
        }

        ImGui::Spacing();
        if (ImGui::Button(" Clear Everything ", {-1, 36})) {
            g_sched.clear();
            g_procMgr.clear();
            s_results.clear();
            s_fileContent.clear();
            g_file.clearFile();
            g_log.clear();
            addLog("=== System Reset ===", "system");
            addLog("PID=" + std::to_string(getpid()) +
                   "  PPID=" + std::to_string(getppid()), "system");
        }

        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();

        // ── Live Stats ───────────────────────────────────────
        ImGui::PushStyleColor(ImGuiCol_Text, cYellow);
        ImGui::Text("  Live System Stats");
        ImGui::PopStyleColor();
        ImGui::Separator(); ImGui::Spacing();

        ImGui::PushStyleColor(ImGuiCol_Text, cGreen);
        ImGui::Text("Main PID     : %d", (int)getpid());
        ImGui::Text("Parent PPID  : %d", (int)getppid());
        ImGui::Text("Customers    : %d", (int)g_sched.customers.size());
        ImGui::Text("OS Processes : %d", (int)g_procMgr.processes.size());
        ImGui::Text("Log Entries  : %d", (int)g_log.logs.size());
        ImGui::PopStyleColor();

        ImGui::EndChild();   // LeftPanel
        ImGui::SameLine();

        // ══════════════════════════════════════════════════════
        //  RIGHT PANEL — TAB BAR
        // ══════════════════════════════════════════════════════
        ImGui::BeginChild("RightPanel", {rightW, -1}, true);

        if (ImGui::BeginTabBar("Tabs")) {

            // ─────────────────────────────────────────────────
            //  TAB 1 : Customer Queue
            // ─────────────────────────────────────────────────
            if (ImGui::BeginTabItem(" Customer Queue ")) {
                ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Text, cBlue);
                ImGui::Text("Customers waiting to be served:");
                ImGui::PopStyleColor();
                ImGui::Separator(); ImGui::Spacing();

                if (g_sched.customers.empty()) {
                    ImGui::PushStyleColor(ImGuiCol_Text, cGray);
                    ImGui::Text("No customers yet.  Use the left panel to add customers.");
                    ImGui::PopStyleColor();
                } else {
                    if (ImGui::BeginTable("##qt", 4,
                        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                        ImGuiTableFlags_SizingStretchSame)) {

                        ImGui::TableSetupColumn("ID",           ImGuiTableColumnFlags_WidthFixed, 50);
                        ImGui::TableSetupColumn("Name",         ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Priority",     ImGuiTableColumnFlags_WidthFixed, 90);
                        ImGui::TableSetupColumn("Service Time", ImGuiTableColumnFlags_WidthFixed, 110);
                        ImGui::TableHeadersRow();

                        for (auto& c : g_sched.customers) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0); ImGui::Text("%d", c.id);
                            ImGui::TableSetColumnIndex(1); ImGui::Text("%s", c.name.c_str());
                            ImGui::TableSetColumnIndex(2);
                            ImVec4 pc = c.priority == 1 ? cRed :
                                        c.priority <= 3 ? cYellow : cGreen;
                            ImGui::PushStyleColor(ImGuiCol_Text, pc);
                            ImGui::Text("P%d", c.priority);
                            ImGui::PopStyleColor();
                            ImGui::TableSetColumnIndex(3); ImGui::Text("%d units", c.burstTime);
                        }
                        ImGui::EndTable();
                    }
                }
                ImGui::EndTabItem();
            }

            // ─────────────────────────────────────────────────
            //  TAB 2 : Scheduling Results
            // ─────────────────────────────────────────────────
            if (ImGui::BeginTabItem(" Scheduling Results ")) {
                ImGui::Spacing();

                if (s_results.empty()) {
                    ImGui::PushStyleColor(ImGuiCol_Text, cGray);
                    ImGui::Text("No results yet.  Add customers and click 'Run Scheduling'.");
                    ImGui::PopStyleColor();
                } else {
                    const char* algoLabel[] = {"FCFS","Priority Scheduling","Round Robin"};
                    ImGui::PushStyleColor(ImGuiCol_Text, cGreen);
                    ImGui::Text("Algorithm : %s", algoLabel[s_algo]);
                    ImGui::PopStyleColor();
                    if (s_algo == 2) {
                        ImGui::SameLine();
                        ImGui::PushStyleColor(ImGuiCol_Text, cGray);
                        ImGui::Text("  (Quantum = %d)", s_quantum);
                        ImGui::PopStyleColor();
                    }
                    ImGui::Separator(); ImGui::Spacing();

                    if (ImGui::BeginTable("##rt", 6,
                        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                        ImGuiTableFlags_SizingStretchSame)) {

                        ImGui::TableSetupColumn("Order");
                        ImGui::TableSetupColumn("Name");
                        ImGui::TableSetupColumn("Priority");
                        ImGui::TableSetupColumn("Burst Time");
                        ImGui::TableSetupColumn("Wait Time");
                        ImGui::TableSetupColumn("Turnaround");
                        ImGui::TableHeadersRow();

                        int order = 1;
                        for (auto& c : s_results) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0); ImGui::Text("%d", order++);
                            ImGui::TableSetColumnIndex(1); ImGui::Text("%s", c.name.c_str());
                            ImGui::TableSetColumnIndex(2);
                            ImVec4 pc = c.priority == 1 ? cRed :
                                        c.priority <= 3 ? cYellow : cGreen;
                            ImGui::PushStyleColor(ImGuiCol_Text, pc);
                            ImGui::Text("P%d", c.priority);
                            ImGui::PopStyleColor();
                            ImGui::TableSetColumnIndex(3); ImGui::Text("%d", c.burstTime);
                            ImGui::TableSetColumnIndex(4);
                            ImGui::PushStyleColor(ImGuiCol_Text, c.waitingTime == 0 ? cGreen : cYellow);
                            ImGui::Text("%d", c.waitingTime);
                            ImGui::PopStyleColor();
                            ImGui::TableSetColumnIndex(5); ImGui::Text("%d", c.turnaroundTime);
                        }
                        ImGui::EndTable();
                    }

                    ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
                    float aw = g_sched.avgWaiting(s_results);
                    float at = g_sched.avgTurnaround(s_results);
                    ImGui::PushStyleColor(ImGuiCol_Text, cBlue);
                    ImGui::Text("Performance Metrics:");
                    ImGui::PopStyleColor();
                    ImGui::Text("  Average Waiting Time    = %.2f units", aw);
                    ImGui::Text("  Average Turnaround Time = %.2f units", at);
                }
                ImGui::EndTabItem();
            }

            // ─────────────────────────────────────────────────
            //  TAB 3 : OS Processes
            // ─────────────────────────────────────────────────
            if (ImGui::BeginTabItem(" OS Processes ")) {
                ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Text, cBlue);
                ImGui::Text("Real OS Processes created by fork() system call");
                ImGui::PopStyleColor();
                ImGui::Separator(); ImGui::Spacing();

                ImGui::PushStyleColor(ImGuiCol_Text, cGreen);
                ImGui::Text("Main Process   PID  = %d   (getpid())", (int)getpid());
                ImGui::Text("Parent Process PPID = %d   (getppid())", (int)getppid());
                ImGui::PopStyleColor();
                ImGui::Spacing();

                if (g_procMgr.processes.empty()) {
                    ImGui::PushStyleColor(ImGuiCol_Text, cGray);
                    ImGui::Text("No processes yet.  Click 'Create OS Processes (fork)'.");
                    ImGui::PopStyleColor();
                } else {
                    if (ImGui::BeginTable("##pt", 5,
                        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                        ImGuiTableFlags_SizingStretchSame)) {

                        ImGui::TableSetupColumn("Customer Name");
                        ImGui::TableSetupColumn("PID (Child)");
                        ImGui::TableSetupColumn("PPID (Parent)");
                        ImGui::TableSetupColumn("Status");
                        ImGui::TableSetupColumn("Exit Code");
                        ImGui::TableHeadersRow();

                        for (auto& p : g_procMgr.processes) {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0); ImGui::Text("%s", p.customerName.c_str());
                            ImGui::TableSetColumnIndex(1);
                            ImGui::PushStyleColor(ImGuiCol_Text, cYellow);
                            ImGui::Text("%d", (int)p.pid);
                            ImGui::PopStyleColor();
                            ImGui::TableSetColumnIndex(2); ImGui::Text("%d", (int)p.ppid);
                            ImGui::TableSetColumnIndex(3);
                            bool done = (p.status == "done");
                            ImGui::PushStyleColor(ImGuiCol_Text, done ? cGreen : cOrange);
                            ImGui::Text("%s", p.status.c_str());
                            ImGui::PopStyleColor();
                            ImGui::TableSetColumnIndex(4);
                            ImGui::Text("%s", p.exitCode >= 0 ?
                                std::to_string(p.exitCode).c_str() : "...");
                        }
                        ImGui::EndTable();
                    }
                    ImGui::Spacing();
                    ImGui::PushStyleColor(ImGuiCol_Text, cGray);
                    ImGui::TextWrapped("Each row is a real OS process. "
                        "fork() creates the child, wait() waits for it, exit(0) terminates it.");
                    ImGui::PopStyleColor();
                }
                ImGui::EndTabItem();
            }

            // ─────────────────────────────────────────────────
            //  TAB 4 : File Records
            // ─────────────────────────────────────────────────
            if (ImGui::BeginTabItem(" File Records ")) {
                ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Text, cBlue);
                ImGui::Text("Persistent File Storage using OS System Calls");
                ImGui::PopStyleColor();
                ImGui::PushStyleColor(ImGuiCol_Text, cGray);
                ImGui::Text("open()  →  write()  →  close()  →  open()  →  read()  →  close()");
                ImGui::PopStyleColor();
                ImGui::Separator(); ImGui::Spacing();

                if (ImGui::Button(" Refresh "))
                    s_fileContent = g_file.readAll();
                ImGui::SameLine();
                if (ImGui::Button(" Clear File ")) {
                    g_file.clearFile();
                    s_fileContent.clear();
                }

                ImGui::Spacing();
                ImGui::BeginChild("##fc", {-1, -1}, true);
                if (s_fileContent.empty()) {
                    ImGui::PushStyleColor(ImGuiCol_Text, cGray);
                    ImGui::TextWrapped(
                        "No records saved yet.\n"
                        "Run scheduling → then click 'Save Records to File'.");
                    ImGui::PopStyleColor();
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Text, cGreen);
                    ImGui::TextWrapped("%s", s_fileContent.c_str());
                    ImGui::PopStyleColor();
                }
                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            // ─────────────────────────────────────────────────
            //  TAB 5 : System Call Log
            // ─────────────────────────────────────────────────
            if (ImGui::BeginTabItem(" System Call Log ")) {
                ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Text, cBlue);
                ImGui::Text("Real-time log of every OS system call");
                ImGui::PopStyleColor();
                ImGui::Separator(); ImGui::Spacing();

                if (ImGui::Button(" Clear Log ")) g_log.clear();
                ImGui::SameLine();
                ImGui::PushStyleColor(ImGuiCol_Text, cGray);
                ImGui::Text("  Color code:  ");
                ImGui::PopStyleColor();
                ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, cOrange);
                ImGui::Text("Process  "); ImGui::PopStyleColor();
                ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, cPurple);
                ImGui::Text("File  "); ImGui::PopStyleColor();
                ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, cBlue);
                ImGui::Text("Schedule  "); ImGui::PopStyleColor();
                ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, cGreen);
                ImGui::Text("System"); ImGui::PopStyleColor();

                ImGui::Spacing();
                ImGui::BeginChild("##lc", {-1, -1}, true);

                auto snap = g_log.snapshot();
                for (auto it = snap.rbegin(); it != snap.rend(); ++it) {
                    ImVec4 col = cGreen;
                    if      (it->type == "process")  col = cOrange;
                    else if (it->type == "file")     col = cPurple;
                    else if (it->type == "schedule") col = cBlue;

                    ImGui::PushStyleColor(ImGuiCol_Text, cGray);
                    ImGui::Text("[%s]", it->timestamp.c_str());
                    ImGui::PopStyleColor();
                    ImGui::SameLine();
                    ImGui::PushStyleColor(ImGuiCol_Text, col);
                    ImGui::TextWrapped("%s", it->message.c_str());
                    ImGui::PopStyleColor();
                }
                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }   // TabBar

        ImGui::EndChild();  // RightPanel
        ImGui::End();       // Root

        // ── Render ────────────────────────────────────────────
        ImGui::Render();
        int w, h;
        SDL_GetWindowSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    // ── Cleanup ───────────────────────────────────────────────
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(glCtx);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
