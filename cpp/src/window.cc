#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <memory>
#include <string>

#include <GLFW/glfw3.h>
#include <nfd.h>

#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl2.h"

#include "bus.h"
#include "cpu.h"
#include "ppu.h"

extern std::shared_ptr<Bus> bus;
extern std::shared_ptr<CPU> cpu;

namespace {

constexpr ImVec4 kClearColor(0.1f, 0.18f, 0.24f, 1.00f);

constexpr const char* kDisassemblyWindowName = "Disassembly";
constexpr const char* kMemoryWindowName = "Raw Memory";
constexpr const char* kFramebufferWindowName = "Framebuffer";
constexpr const char* kCpuWindowName = "CPU Status";

int stepCount = 0;
bool halted = false;
bool running = false;
bool fileDialogAvailable = false;
std::string errorMessage;
std::string statusMessage;

void resetCpuState()
{
    cpu->reset();
    running = false;
    stepCount = 0;
    halted = false;
    errorMessage.clear();
}

void openRom()
{
    if (!fileDialogAvailable) {
        statusMessage = "File chooser is not available";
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
        statusMessage = std::string("Failed to open file chooser: ") + (error ? error : "unknown error");
        return;
    }

    const std::string romPath(path);
    NFD_FreePathU8(path);

    if (bus->load(romPath)) {
        resetCpuState();
        statusMessage = "Loaded ROM: " + romPath;
    } else {
        statusMessage = "Failed to load ROM: " + romPath;
    }
}

void generateMainMenuBar()
{
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Open ROM", nullptr, false, fileDialogAvailable)) {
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

    static bool initialized = false;
    if (!initialized) {
        initialized = true;

        ImGui::DockBuilderRemoveNode(dockId);
        ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockId, viewport->WorkSize);

        // Right side gets fixed starting proportions
        ImGuiID leftNode = dockId;
        constexpr float kDesiredWidth = 680.0f; // in pixels
        const ImGuiDockNode* parentNode = ImGui::DockBuilderGetNode(dockId);
        const float ratio = kDesiredWidth / parentNode->Size.x;
        const ImGuiID rightNode = ImGui::DockBuilderSplitNode(leftNode, ImGuiDir_Right, ratio, nullptr, &leftNode);

        // Left side: disassembly (top) + resizable raw memory (bottom)
        ImGuiID memoryNode = leftNode;
        const ImGuiID disassemblyNode = ImGui::DockBuilderSplitNode(memoryNode, ImGuiDir_Up, 0.62f, nullptr, &memoryNode);

        // Right side: framebuffer (top) + CPU status (bottom)
        ImGuiID cpuNode = rightNode;
        const ImGuiID framebufferNode = ImGui::DockBuilderSplitNode(cpuNode, ImGuiDir_Up, 0.75f, nullptr, &cpuNode);

        ImGui::DockBuilderDockWindow(kDisassemblyWindowName, disassemblyNode);
        ImGui::DockBuilderDockWindow(kMemoryWindowName, memoryNode);
        ImGui::DockBuilderDockWindow(kFramebufferWindowName, framebufferNode);
        ImGui::DockBuilderDockWindow(kCpuWindowName, cpuNode);

        // Optional extra windows can float and be docked by the user.
        ImGui::DockBuilderDockWindow("ROM", memoryNode);
        ImGui::DockBuilderDockWindow("FB", memoryNode);

        ImGui::DockBuilderFinish(dockId);
    }

    ImGui::End();
}

}  // namespace

static void glfwErrorCallback(const int error, const char* description)
{
    std::fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

void generateCpuWindow()
{
    ImGui::Begin(kCpuWindowName);

    bool disabled = false;
    if (halted) {
        ImGui::BeginDisabled();
        disabled = true;
    }

    if (ImGui::Button("Step")) {
        try {
            cpu->step();
            stepCount++;
        } catch (const std::exception& ex) {
            halted = true;
            errorMessage = ex.what();
        } catch (...) {
            halted = true;
            errorMessage = "Unknown error while processing instruction";
        }
    }

    ImGui::SameLine();

    if (ImGui::Button(running ? "Stop" : "Run")) {
        running = !running;
    }

    if (running && !halted) {
        try {
            constexpr int kRunStepsPerFrame = 1000;
            for (int i = 0; i < kRunStepsPerFrame; ++i) {
                cpu->step();
            }
            stepCount += kRunStepsPerFrame;
        } catch (const std::exception& ex) {
            halted = true;
            errorMessage = ex.what();
        } catch (...) {
            halted = true;
            errorMessage = "Unknown error while processing instruction";
        }
    }

    if (disabled) {
        ImGui::EndDisabled();
    }

    ImGui::SameLine();

    if (ImGui::Button("Reset")) {
        resetCpuState();
    }

    ImGui::Text("stepCount = %d", stepCount);

    if (halted) {
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f), "CPU halted due to exception");
        ImGui::TextWrapped("Error: %s", errorMessage.c_str());
        ImGui::TextWrapped("Reset the CPU to continue.");
    }

    {
        const float posY = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(posY + 15.0f);

        // registers
        ImGui::Text("pc = %04x", cpu->getRegPC());
        ImGui::Text("sp = %02x", cpu->getRegSP());
        ImGui::Text("a = %02x", cpu->getRegA());
        ImGui::Text("x = %02x", cpu->getRegX());
        ImGui::Text("y = %02x", cpu->getRegY());
    }

    {
        const float posY = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(posY + 15.0f);

        // status
        ImGui::Text("C = %d", cpu->getStatus() & CPU::kCarry ? 1 : 0);
        ImGui::Text("Z = %d", cpu->getStatus() & CPU::kZero ? 1 : 0);
        ImGui::Text("I = %d", cpu->getStatus() & CPU::kInterruptDisable ? 1 : 0);
        ImGui::Text("D = %d", cpu->getStatus() & CPU::kDecimal ? 1 : 0);
        ImGui::Text("B = %d", cpu->getStatus() & CPU::kBreak ? 1 : 0);
        ImGui::Text("1 = %d", cpu->getStatus() & CPU::kUnused ? 1 : 0);
        ImGui::Text("V = %d", cpu->getStatus() & CPU::kOverflow ? 1 : 0);
        ImGui::Text("N = %d", cpu->getStatus() & CPU::kNegative ? 1 : 0);
    }

    ImGui::End();
}

void generateDisassemblyWindow()
{
    ImGui::Begin(kDisassemblyWindowName);
    ImGui::Text("PC-centric listing (approximate disassembly)");
    ImGui::Separator();

    const uint16_t pc = cpu->getRegPC();
    constexpr uint16_t kLinesBefore = 24;
    constexpr uint16_t kLinesAfter = 64;
    const auto start = static_cast<uint16_t>(pc - kLinesBefore);
    const auto end = static_cast<uint16_t>(pc + kLinesAfter);

    if (ImGui::BeginChild("disassemblyScrollRegion", ImVec2(0, 0), true, ImGuiWindowFlags_HorizontalScrollbar)) {
        for (uint16_t addr = start; addr != end; ++addr) {
            const uint8_t opcode = bus->read(addr);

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

void generateMemoryWindow(const char *name, const uint16_t baseAddr, const size_t byteCount)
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
                const uint8_t value = bus->read(addr);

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

void generateStatusBar(const ImGuiIO &io)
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

    if (ImGui::BeginViewportSideBar("##MainStatusBar", viewport, ImGuiDir_Down, ImGui::GetFrameHeight() * 1.5f, kFlags)) {
        ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
        if (!statusMessage.empty()) {
            ImGui::SameLine();
            ImGui::TextUnformatted(statusMessage.c_str());
        }
        ImGui::End();
    }
}

void generateFramebufferWindow()
{
    static GLuint texture = 0;

    const auto rgbData = bus->ppu().rgbBuffer();

    if (texture == 0) {
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
        glBindTexture(GL_TEXTURE_2D, texture);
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
        glBindTexture(GL_TEXTURE_2D, texture);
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
    ImGui::Image(texture, kSize);
    ImGui::End();
}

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

    // For OpenGL 2.1-style context (works fine with imgui_impl_opengl2)
    // Don't request core profile here; compatibility context is fine.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "PX Pro", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync

    // ---------------------------------------------------------
    // Setup Dear ImGui context
    // ---------------------------------------------------------

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Style
    ImGui::StyleColorsDark();

    // Platform / Renderer bindings
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL2_Init();

    if (NFD_Init() == NFD_OKAY) {
        fileDialogAvailable = true;
    } else {
        const char* error = NFD_GetError();
        statusMessage = std::string("Failed to initialize file chooser: ") + (error ? error : "unknown error");
    }

    // ---------------------------------------------------------
    // Main loop
    // ---------------------------------------------------------

    while (!glfwWindowShouldClose(window)) {
        // Poll events
        glfwPollEvents();

        // Start new ImGui frame
        ImGui_ImplOpenGL2_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        generateMainMenuBar();
        generateStatusBar(io);
        generateDockLayout();
        generateDisassemblyWindow();
        generateMemoryWindow(kMemoryWindowName, 0, 0x0800);
        generateMemoryWindow("ROM", 0x8000, 0x8000);
        generateMemoryWindow("FB", 0x4000, 0x1C200);
        generateFramebufferWindow();
        generateCpuWindow();

        // Rendering
        ImGui::Render();
        int displayWidth, displayHeight;
        glfwGetFramebufferSize(window, &displayWidth, &displayHeight);
        glViewport(0, 0, displayWidth, displayHeight);
        glClearColor(kClearColor.x, kClearColor.y, kClearColor.z, kClearColor.w);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // ---------------------------------------------------------
    // Cleanup
    // ---------------------------------------------------------

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    if (fileDialogAvailable) {
        NFD_Quit();
    }
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
