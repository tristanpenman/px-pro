#include <cstdio>
#include <cstdint>
#include <exception>
#include <string>

#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl2.h"

#include "bus.h"
#include "cpu.h"
#include "ppu.h"

extern std::shared_ptr<Bus> g_bus;
extern std::shared_ptr<CPU> g_cpu;

namespace {

constexpr ImVec4 clear_color(0.1f, 0.18f, 0.24f, 1.00f);

constexpr const char* kDisassemblyWindowName = "Disassembly";
constexpr const char* kMemoryWindowName = "Raw Memory";
constexpr const char* kFramebufferWindowName = "Framebuffer";
constexpr const char* kCpuWindowName = "CPU Status";

void generate_dock_layout()
{
    const ImGuiWindowFlags hostWindowFlags =
          ImGuiWindowFlags_NoDocking
        | ImGuiWindowFlags_NoTitleBar
        | ImGuiWindowFlags_NoCollapse
        | ImGuiWindowFlags_NoResize
        | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoBringToFrontOnFocus
        | ImGuiWindowFlags_NoNavFocus;

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);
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
        ImGui::DockBuilderSetNodeSize(dockId, viewport->Size);

        // Right side gets fixed starting proportions
        ImGuiID leftNode = dockId;
        constexpr float desiredWidth = 680.0f; // in pixels
        const ImGuiDockNode* parentNode = ImGui::DockBuilderGetNode(dockId);
        const float ratio = desiredWidth / parentNode->Size.x;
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

} // namespace

static void glfw_error_callback(const int error, const char* description)
{
    std::fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

void generate_cpu_window()
{
    static int step = 0;
    static bool halted = false;
    static bool running = false;
    static std::string error_message;

    ImGui::Begin(kCpuWindowName);

    bool disabled = false;
    if (halted) {
        ImGui::BeginDisabled();
        disabled = true;
    }

    if (ImGui::Button("Step")) {
        try {
            g_cpu->step();
            step++;
        } catch (const std::exception& ex) {
            halted = true;
            error_message = ex.what();
        } catch (...) {
            halted = true;
            error_message = "Unknown error while processing instruction";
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
                g_cpu->step();
            }
            step += kRunStepsPerFrame;
        } catch (const std::exception& ex) {
            halted = true;
            error_message = ex.what();
        } catch (...) {
            halted = true;
            error_message = "Unknown error while processing instruction";
        }
    }

    if (disabled) {
        ImGui::EndDisabled();
    }

    ImGui::SameLine();

    if (ImGui::Button("Reset")) {
        g_cpu->reset();
        running = false;
        step = 0;
        halted = false;
        error_message.clear();
    }

    ImGui::Text("step = %d", step);

    if (halted) {
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f), "CPU halted due to exception");
        ImGui::TextWrapped("Error: %s", error_message.c_str());
        ImGui::TextWrapped("Reset the CPU to continue.");
    }

    {
        const float pY = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(pY + 15.0f);

        // registers
        ImGui::Text("pc = %04x", g_cpu->pc());
        ImGui::Text("sp = %02x", g_cpu->sp());
        ImGui::Text("a = %02x", g_cpu->a());
        ImGui::Text("x = %02x", g_cpu->x());
        ImGui::Text("y = %02x", g_cpu->y());
    }

    {
        const float pY = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(pY + 15.0f);

        // status
        ImGui::Text("C = %d", g_cpu->status() & CPU::kCarry ? 1 : 0);
        ImGui::Text("Z = %d", g_cpu->status() & CPU::kZero ? 1 : 0);
        ImGui::Text("I = %d", g_cpu->status() & CPU::kInterruptDisable ? 1 : 0);
        ImGui::Text("D = %d", g_cpu->status() & CPU::kDecimal ? 1 : 0);
        ImGui::Text("B = %d", g_cpu->status() & CPU::kBreak ? 1 : 0);
        ImGui::Text("1 = %d", g_cpu->status() & CPU::kUnused ? 1 : 0);
        ImGui::Text("V = %d", g_cpu->status() & CPU::kOverflow ? 1 : 0);
        ImGui::Text("N = %d", g_cpu->status() & CPU::kNegative ? 1 : 0);
    }

    ImGui::End();
}

void generate_disassembly_window()
{
    ImGui::Begin(kDisassemblyWindowName);
    ImGui::Text("PC-centric listing (approximate disassembly)");
    ImGui::Separator();

    const uint16_t pc = g_cpu->pc();
    constexpr uint16_t kLinesBefore = 24;
    constexpr uint16_t kLinesAfter = 64;
    const auto start = static_cast<uint16_t>(pc - kLinesBefore);
    const auto end = static_cast<uint16_t>(pc + kLinesAfter);

    if (ImGui::BeginChild("disassembly_scroll_region", ImVec2(0, 0), true, ImGuiWindowFlags_HorizontalScrollbar)) {
        for (uint16_t addr = start; addr != end; ++addr) {
            const uint8_t opcode = g_bus->read(addr);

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

void generate_memory_window(const char *name, const uint16_t base_addr, const size_t byte_count)
{
    ImGui::Begin(name);
    ImGui::Text("Range: %04X - %04X", base_addr, static_cast<uint16_t>(base_addr + byte_count - 1));
    ImGui::Separator();

    constexpr auto flags = ImGuiWindowFlags_HorizontalScrollbar;

    // Scrollable region
    if (ImGui::BeginChild("memory_scroll_region", ImVec2(0, 0), true, flags)) {
        constexpr int bytes_per_row = 16;
        const size_t row_count = (byte_count + bytes_per_row - 1) / bytes_per_row;

        for (size_t row = 0; row < row_count; ++row) {
            const auto row_addr = static_cast<uint16_t>(base_addr + row * bytes_per_row);

            ImGui::Text("%04X:", row_addr);
            ImGui::SameLine();

            for (int col = 0; col < bytes_per_row; ++col) {
                const size_t index = row * bytes_per_row + col;
                if (index >= byte_count) {
                    break;
                }

                const auto addr = static_cast<uint16_t>(base_addr + index);
                const uint8_t value = g_bus->read(addr);

                ImGui::Text("%02X", value);
                if (col < bytes_per_row - 1) {
                    ImGui::SameLine();
                }
            }
        }
    }
    ImGui::EndChild();
    ImGui::End();
}

void generate_status_bar(const ImGuiIO& io)
{
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    if (!viewport) {
        return;
    }

    constexpr auto flags =
          ImGuiWindowFlags_NoScrollbar
        | ImGuiWindowFlags_NoScrollWithMouse
        | ImGuiWindowFlags_NoSavedSettings
        | ImGuiWindowFlags_NoNavFocus;

    if (ImGui::BeginViewportSideBar("##MainStatusBar", viewport, ImGuiDir_Down, ImGui::GetFrameHeight() * 1.5f, flags)) {
        ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
        ImGui::End();
    }
}

void generate_framebuffer_window()
{
    static GLuint texture = 0;

    const auto rgb_data = g_bus->ppu().rgb_buffer();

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
            rgb_data.data());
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
            rgb_data.data());
    }

    ImGui::Begin(kFramebufferWindowName);
    ImGui::Text("Source range: 0x4000 - 0x201FF (12bpp, RGB444)");
    ImGui::Separator();

    constexpr float kDisplayScale = 2.0f;
    constexpr ImVec2 size(
        static_cast<float>(PPU::kFramebufferWidth) * kDisplayScale,
        static_cast<float>(PPU::kFramebufferHeight) * kDisplayScale);
    ImGui::Image(texture, size);
    ImGui::End();
}

int main_window()
{
    glfwSetErrorCallback(glfw_error_callback);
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

        generate_dock_layout();
        generate_disassembly_window();
        generate_memory_window(kMemoryWindowName, 0, 0x0800);
        generate_memory_window("ROM", 0x8000, 0x8000);
        generate_memory_window("FB", 0x4000, 0x1C200);
        generate_framebuffer_window();
        generate_cpu_window();
        generate_status_bar(io);

        // Rendering
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(clear_color.x, clear_color.y, clear_color.z, clear_color.w);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // ---------------------------------------------------------
    // Cleanup
    // ---------------------------------------------------------

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
