#include "window.h"

#include <algorithm>
#include <cstdio>
#include <exception>
#include <string>

#include <GLFW/glfw3.h>
#if !defined(PX_EMSCRIPTEN)
#include <nfd.h>
#endif

#if defined(PX_EMSCRIPTEN)
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_glfw.h"
#if defined(PX_EMSCRIPTEN)
#include "backends/imgui_impl_opengl3.h"
#else
#include "backends/imgui_impl_opengl2.h"
#endif

#include "bus.h"
#include "cpu.h"
#include "machine.h"
#include "ppu.h"

Bus g_bus;
CPU g_cpu(g_bus);
Machine g_machine(g_cpu);

namespace {

constexpr ImVec4 kClearColor(0.1f, 0.18f, 0.24f, 1.00f);

constexpr auto kDisassemblyWindowName = "Disassembly";
constexpr auto kMemoryWindowName = "Raw Memory";
constexpr auto kFramebufferWindowName = "Framebuffer";
constexpr auto kCpuWindowName = "CPU Status";

struct WindowState
{
    std::uint64_t cycleCount = 0;
    bool halted = false;
    bool running = false;
    bool fileDialogAvailable = false;
    int dockLayoutMode = -1;
    GLuint framebufferTexture = 0;
    std::string errorMessage;
    std::string statusMessage;
};

WindowState g_windowState;

void resetCpuState()
{
    g_cpu.reset();
    g_machine.resetTiming();
    g_windowState.running = false;
    g_windowState.cycleCount = 0;
    g_windowState.halted = false;
    g_windowState.errorMessage.clear();
}

void haltCpu(const char* errorMessage)
{
    g_machine.stop();
    g_windowState.halted = true;
    g_windowState.errorMessage = errorMessage;

    char statusMessage[32];
    std::snprintf(statusMessage, sizeof(statusMessage), "CPU halted at $%04X", g_cpu.getRegPC());
    g_windowState.statusMessage = std::string(statusMessage) + ": " + errorMessage;
}

void openRom()
{
#if defined(PX_EMSCRIPTEN)
    EM_ASM({
        const input = document.getElementById("rom-file-input");
        if (input) {
            input.click();
        }
    });
#else
    if (!g_windowState.fileDialogAvailable) {
        g_windowState.statusMessage = "File chooser is not available";
        return;
    }

    nfdu8char_t* path = nullptr;
    nfdu8filteritem_t filters[] = { { "ROM files", "rom,bin" } };

    nfdopendialogu8args_t args = {};
    args.filterList = filters;
    args.filterCount = 1;

    const nfdresult_t result = NFD_OpenDialogU8_With(&path, &args);
    if (result == NFD_CANCEL) {
        return;
    }

    if (result != NFD_OKAY) {
        const char* error = NFD_GetError();
        g_windowState.statusMessage =
            std::string("Failed to open file chooser: ") + (error ? error : "unknown error");
        return;
    }

    const std::string romPath(path);
    NFD_FreePathU8(path);

    if (g_bus.load(romPath)) {
        resetCpuState();
        g_windowState.statusMessage = "Loaded ROM: " + romPath;
    } else {
        g_windowState.statusMessage = "Failed to load ROM: " + romPath;
    }
#endif
}

void generateMainMenuBar()
{
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
#if defined(PX_EMSCRIPTEN)
            constexpr bool kOpenRomEnabled = true;
#else
            const bool kOpenRomEnabled = g_windowState.fileDialogAvailable;
#endif
            if (ImGui::MenuItem("Open ROM", nullptr, false, kOpenRomEnabled)) {
                openRom();
            }
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }
}

void generateDockLayout()
{
    constexpr ImGuiWindowFlags hostWindowFlags =
          ImGuiWindowFlags_NoDocking
        | ImGuiWindowFlags_NoTitleBar
        | ImGuiWindowFlags_NoCollapse
        | ImGuiWindowFlags_NoResize
        | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoBringToFrontOnFocus
        | ImGuiWindowFlags_NoNavFocus;

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("MainDockHost", nullptr, hostWindowFlags);
    ImGui::PopStyleVar(3);

    const ImGuiID dockId = ImGui::GetID("MainDock");
    ImGui::DockSpace(dockId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);

    const bool narrowLayout = viewport->WorkSize.x < 900.0f;
    const int layoutMode = narrowLayout ? 0 : 1;
    if (g_windowState.dockLayoutMode != layoutMode) {
        g_windowState.dockLayoutMode = layoutMode;

        ImGui::DockBuilderRemoveNode(dockId);
        ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockId, viewport->WorkSize);

        if (narrowLayout) {
            // Tabs keep each tool usable when the viewport is too narrow for columns.
            ImGui::DockBuilderDockWindow(kDisassemblyWindowName, dockId);
            ImGui::DockBuilderDockWindow(kMemoryWindowName, dockId);
            ImGui::DockBuilderDockWindow(kFramebufferWindowName, dockId);
            ImGui::DockBuilderDockWindow(kCpuWindowName, dockId);
            ImGui::DockBuilderDockWindow("ROM", dockId);
            ImGui::DockBuilderDockWindow("FB", dockId);
        } else {
            ImGuiID leftNode = dockId;
            const ImGuiDockNode* parentNode = ImGui::DockBuilderGetNode(dockId);
            const float desiredRightWidth = std::min(680.0f, parentNode->Size.x * 0.45f);
            const float ratio = std::max(0.30f, desiredRightWidth / parentNode->Size.x);
            const ImGuiID rightNode = ImGui::DockBuilderSplitNode(
                leftNode,
                ImGuiDir_Right,
                ratio,
                nullptr,
                &leftNode);

            ImGuiID memoryNode = leftNode;
            const ImGuiID disassemblyNode = ImGui::DockBuilderSplitNode(
                memoryNode,
                ImGuiDir_Up,
                0.62f,
                nullptr,
                &memoryNode);

            ImGuiID cpuNode = rightNode;
            const ImGuiID framebufferNode = ImGui::DockBuilderSplitNode(
                cpuNode,
                ImGuiDir_Up,
                0.75f,
                nullptr,
                &cpuNode);

            ImGui::DockBuilderDockWindow(kDisassemblyWindowName, disassemblyNode);
            ImGui::DockBuilderDockWindow(kMemoryWindowName, memoryNode);
            ImGui::DockBuilderDockWindow(kFramebufferWindowName, framebufferNode);
            ImGui::DockBuilderDockWindow(kCpuWindowName, cpuNode);
            ImGui::DockBuilderDockWindow("ROM", memoryNode);
            ImGui::DockBuilderDockWindow("FB", memoryNode);
        }

        ImGui::DockBuilderFinish(dockId);
    }

    ImGui::End();
}

void glfwErrorCallback(const int error, const char* description)
{
    std::fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

#if defined(PX_EMSCRIPTEN)
EM_BOOL resizeCanvas(int, const EmscriptenUiEvent*, void* userData)
{
    double width = 0.0;
    double height = 0.0;
    if (emscripten_get_element_css_size("#canvas", &width, &height) == EMSCRIPTEN_RESULT_SUCCESS) {
        glfwSetWindowSize(
            static_cast<GLFWwindow*>(userData),
            std::max(1, static_cast<int>(width)),
            std::max(1, static_cast<int>(height)));
    }

    return EM_FALSE;
}
#endif

void generateMainMenuBar();
void generateStatusBar(const ImGuiIO& io);
void generateDockLayout();
void generateDisassemblyWindow();
void generateMemoryWindow(const char* name, uint16_t baseAddr, size_t byteCount);
void generateCpuWindow();
void generateFramebufferWindow();

void renderFrame(GLFWwindow* window)
{
    glfwPollEvents();

#if defined(PX_EMSCRIPTEN)
    ImGui_ImplOpenGL3_NewFrame();
#else
    ImGui_ImplOpenGL2_NewFrame();
#endif
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGuiIO& io = ImGui::GetIO();
    generateMainMenuBar();
    generateStatusBar(io);
    generateDockLayout();
    generateDisassemblyWindow();
    generateMemoryWindow(kMemoryWindowName, 0, 0x0800);
    generateMemoryWindow("ROM", 0x8000, 0x8000);
    generateMemoryWindow("FB", 0x4000, 0x1C200);
    generateCpuWindow();
    generateFramebufferWindow();

    ImGui::Render();
    int displayWidth = 0;
    int displayHeight = 0;
    glfwGetFramebufferSize(window, &displayWidth, &displayHeight);
    glViewport(0, 0, displayWidth, displayHeight);
    glClearColor(kClearColor.x, kClearColor.y, kClearColor.z, kClearColor.w);
    glClear(GL_COLOR_BUFFER_BIT);
#if defined(PX_EMSCRIPTEN)
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
#else
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
#endif
    glfwSwapBuffers(window);
}

void generateCpuWindow()
{
    ImGui::Begin(kCpuWindowName);

    bool disabled = false;
    if (g_windowState.halted) {
        ImGui::BeginDisabled();
        disabled = true;
    }

    if (ImGui::Button("Step")) {
        try {
            g_cpu.step();
            g_windowState.cycleCount++;
        } catch (const std::exception& ex) {
            haltCpu(ex.what());
        } catch (...) {
            haltCpu("Unknown error while processing instruction");
        }
    }

    ImGui::SameLine();

    if (ImGui::Button(g_windowState.running ? "Stop" : "Run")) {
        g_windowState.running = !g_windowState.running;
        if (g_windowState.running) {
            g_machine.start(Machine::Clock::now());
        } else {
            g_machine.stop();
        }
    }

    if (g_windowState.running && !g_windowState.halted) {
        try {
            g_windowState.cycleCount += static_cast<std::uint64_t>(g_machine.update(Machine::Clock::now()));
        } catch (const std::exception& ex) {
            haltCpu(ex.what());
        } catch (...) {
            haltCpu("Unknown error while processing instruction");
        }
    }

    if (disabled) {
        ImGui::EndDisabled();
    }

    ImGui::SameLine();

    if (ImGui::Button("Reset")) {
        resetCpuState();
    }

    ImGui::Text("cycleCount = %llu", static_cast<unsigned long long>(g_windowState.cycleCount));

    if (g_windowState.halted) {
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f), "CPU halted due to exception");
        ImGui::TextWrapped("Error: %s", g_windowState.errorMessage.c_str());
        ImGui::TextWrapped("Reset the CPU to continue.");
    }

    {
        const float posY = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(posY + 15.0f);

        // registers
        ImGui::Text("pc = %04x", g_cpu.getRegPC());
        ImGui::Text("sp = %02x", g_cpu.getRegSP());
        ImGui::Text("a = %02x", g_cpu.getRegA());
        ImGui::Text("x = %02x", g_cpu.getRegX());
        ImGui::Text("y = %02x", g_cpu.getRegY());
    }

    {
        const float posY = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(posY + 15.0f);

        // status
        ImGui::Text("C = %d", g_cpu.getStatus() & CPU::kCarry ? 1 : 0);
        ImGui::Text("Z = %d", g_cpu.getStatus() & CPU::kZero ? 1 : 0);
        ImGui::Text("I = %d", g_cpu.getStatus() & CPU::kInterruptDisable ? 1 : 0);
        ImGui::Text("D = %d", g_cpu.getStatus() & CPU::kDecimal ? 1 : 0);
        ImGui::Text("B = %d", g_cpu.getStatus() & CPU::kBreak ? 1 : 0);
        ImGui::Text("1 = %d", g_cpu.getStatus() & CPU::kUnused ? 1 : 0);
        ImGui::Text("V = %d", g_cpu.getStatus() & CPU::kOverflow ? 1 : 0);
        ImGui::Text("N = %d", g_cpu.getStatus() & CPU::kNegative ? 1 : 0);
    }

    ImGui::End();
}

void generateDisassemblyWindow()
{
    ImGui::Begin(kDisassemblyWindowName);
    ImGui::Text("PC-centric listing (approximate disassembly)");
    ImGui::Separator();

    const uint16_t pc = g_cpu.getRegPC();
    constexpr uint16_t kLinesBefore = 24;
    constexpr uint16_t kLinesAfter = 64;
    const auto start = static_cast<uint16_t>(pc - kLinesBefore);
    const auto end = static_cast<uint16_t>(pc + kLinesAfter);

    if (ImGui::BeginChild("disassemblyScrollRegion", ImVec2(0, 0), true, ImGuiWindowFlags_HorizontalScrollbar)) {
        for (uint16_t addr = start; addr != end; ++addr) {
            const uint8_t opcode = g_bus.read(addr);

            if (addr == pc) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.85f, 1.0f, 1.0f));
                ImGui::Text("> %04X   %02X   db", addr, opcode);
                ImGui::PopStyleColor();
            } else {
                ImGui::Text("  %04X   %02X   db", addr, opcode);
            }
        }
    }

    ImGui::EndChild();
    ImGui::End();
}

void generateMemoryWindow(const char* name, const uint16_t baseAddr, const size_t byteCount)
{
    ImGui::Begin(name);
    ImGui::Text("Range: %04X - %04X", baseAddr, static_cast<uint16_t>(baseAddr + byteCount - 1));
    ImGui::Separator();

    constexpr auto kFlags = ImGuiWindowFlags_HorizontalScrollbar;

    // Scrollable region
    if (ImGui::BeginChild("memoryScrollRegion", ImVec2(0, 0), true, kFlags)) {
        constexpr int kBytesPerRow = 16;
        const size_t rowCount = (byteCount + kBytesPerRow - 1) / kBytesPerRow;

        for (size_t row = 0; row < rowCount; ++row) {
            const auto rowAddr = static_cast<uint16_t>(baseAddr + row * kBytesPerRow);

            ImGui::Text("%04X:", rowAddr);
            ImGui::SameLine();

            for (int col = 0; col < kBytesPerRow; ++col) {
                const size_t index = row * kBytesPerRow + col;
                if (index >= byteCount) {
                    break;
                }

                const auto addr = static_cast<uint16_t>(baseAddr + index);
                const uint8_t value = g_bus.read(addr);

                ImGui::Text("%02X", value);
                if (col < kBytesPerRow - 1) {
                    ImGui::SameLine();
                }
            }
        }
    }
    ImGui::EndChild();
    ImGui::End();
}

void generateStatusBar(const ImGuiIO& io)
{
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    if (!viewport) {
        return;
    }

    constexpr auto kFlags =
          ImGuiWindowFlags_NoScrollbar
        | ImGuiWindowFlags_NoScrollWithMouse
        | ImGuiWindowFlags_NoSavedSettings
        | ImGuiWindowFlags_NoNavFocus;

    if (ImGui::BeginViewportSideBar(
            "##MainStatusBar",
            viewport,
            ImGuiDir_Down,
            ImGui::GetFrameHeight() * 1.5f,
            kFlags))
    {
        ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
        if (!g_windowState.statusMessage.empty()) {
            ImGui::SameLine();
            ImGui::TextUnformatted(g_windowState.statusMessage.c_str());
        }
        ImGui::End();
    }
}

void generateFramebufferWindow()
{
    const auto rgbData = g_bus.ppu().rgbBuffer();

    if (g_windowState.framebufferTexture == 0) {
        glGenTextures(1, &g_windowState.framebufferTexture);
        glBindTexture(GL_TEXTURE_2D, g_windowState.framebufferTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
#if defined(PX_EMSCRIPTEN)
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
#else
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
#endif
        glBindTexture(GL_TEXTURE_2D, g_windowState.framebufferTexture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGB,
            PPU::kFramebufferWidth,
            PPU::kFramebufferHeight,
            0,
            GL_RGB,
            GL_UNSIGNED_BYTE,
            rgbData.data());
    } else {
        glBindTexture(GL_TEXTURE_2D, g_windowState.framebufferTexture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(
            GL_TEXTURE_2D,
            0,
            0,
            0,
            PPU::kFramebufferWidth,
            PPU::kFramebufferHeight,
            GL_RGB,
            GL_UNSIGNED_BYTE,
            rgbData.data());
    }

    ImGui::Begin(kFramebufferWindowName);
    ImGui::Text("Source range: 0x4000 - 0x201FF (12bpp, RGB444)");
    ImGui::Separator();

    constexpr float kDisplayScale = 2.0f;
    constexpr ImVec2 kSize(
        static_cast<float>(PPU::kFramebufferWidth) * kDisplayScale,
        static_cast<float>(PPU::kFramebufferHeight) * kDisplayScale);
    ImGui::Image(g_windowState.framebufferTexture, kSize);
    ImGui::End();
}

}  // namespace

#if defined(PX_EMSCRIPTEN)
extern "C" EMSCRIPTEN_KEEPALIVE int pxLoadUploadedRom()
{
    if (!g_bus.load("/tmp/px-pro-upload.rom")) {
        g_windowState.statusMessage = "Failed to load uploaded ROM";
        return 0;
    }

    resetCpuState();
    g_windowState.statusMessage = "Loaded uploaded ROM";
    return 1;
}
#endif

int mainWindow()
{
    glfwSetErrorCallback(glfwErrorCallback);
#if defined(__linux__)
    if (std::getenv("DISPLAY") != nullptr) {
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
    }
#endif
    if (!glfwInit()) {
        return 1;
    }

    // Desktop uses OpenGL 2.1; Emscripten provides a WebGL 1 context.
#if defined(PX_EMSCRIPTEN)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#else
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
#endif

#if defined(PX_EMSCRIPTEN)
    int windowWidth = 1280;
    int windowHeight = 720;
    double canvasWidth = 0.0;
    double canvasHeight = 0.0;
    if (emscripten_get_element_css_size("#canvas", &canvasWidth, &canvasHeight) == EMSCRIPTEN_RESULT_SUCCESS) {
        windowWidth = std::max(1, static_cast<int>(canvasWidth));
        windowHeight = std::max(1, static_cast<int>(canvasHeight));
    }
#else
    constexpr int windowWidth = 1280;
    constexpr int windowHeight = 720;
#endif

    GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "PX Pro", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
#if !defined(PX_EMSCRIPTEN)
    glfwSwapInterval(1); // Enable vsync
#endif

    // ---------------------------------------------------------
    // Setup Dear ImGui context
    // ---------------------------------------------------------

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Style
    ImGui::StyleColorsDark();

    // Platform / Renderer bindings
    ImGui_ImplGlfw_InitForOpenGL(window, true);
#if defined(PX_EMSCRIPTEN)
    ImGui_ImplOpenGL3_Init("#version 100");
#else
    ImGui_ImplOpenGL2_Init();
#endif

#if !defined(PX_EMSCRIPTEN)
    // TODO: Find an alternative that works with Emscripten
    if (NFD_Init() == NFD_OKAY) {
        g_windowState.fileDialogAvailable = true;
    } else {
        const char* error = NFD_GetError();
        g_windowState.statusMessage =
            std::string("Failed to initialize file chooser: ") + (error ? error : "unknown error");
    }
#endif

    // ---------------------------------------------------------
    // Main loop
    // ---------------------------------------------------------

#if defined(PX_EMSCRIPTEN)
    emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, window, EM_TRUE, resizeCanvas);
    emscripten_set_main_loop_arg(
        [](void* context) {
            renderFrame(static_cast<GLFWwindow*>(context));
        },
        window,
        0,
        true);
#else
    while (!glfwWindowShouldClose(window)) {
        renderFrame(window);
    }
#endif

    // ---------------------------------------------------------
    // Cleanup
    // ---------------------------------------------------------

#if defined(PX_EMSCRIPTEN)
    ImGui_ImplOpenGL3_Shutdown();
#else
    ImGui_ImplOpenGL2_Shutdown();
#endif
    ImGui_ImplGlfw_Shutdown();
#if !defined(PX_EMSCRIPTEN)
    if (g_windowState.fileDialogAvailable) {
        NFD_Quit();
    }
#endif
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
