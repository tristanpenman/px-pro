#include <cstdio>

#include <GLFW/glfw3.h>

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl2.h"

#include "bus.h"
#include "cpu.h"

extern std::shared_ptr<CPU> g_cpu;

const ImVec4 clear_color(0.1f, 0.18f, 0.24f, 1.00f);

static void glfw_error_callback(int error, const char* description)
{
    std::fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

void generate_ui(ImGuiIO& io)
{
    static float f = 0.0f;
    static int counter = 0;

    ImGui::Begin("PX Pro");

    if (ImGui::Button("Step")) {
        g_cpu->step();
        counter++;
    }

    ImGui::SameLine();

    if (ImGui::Button("Reset")) {
        g_cpu->reset();
        counter = 0;
    }

    ImGui::Text("counter = %d", counter);

    ImGui::Text("pc = %04x", g_cpu->pc());
    ImGui::Text("sp = %02x", g_cpu->sp());

    ImGui::Text("a = %02x", g_cpu->a());
    ImGui::Text("x = %02x", g_cpu->x());
    ImGui::Text("y = %02x", g_cpu->y());

    ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);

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
    ImGuiIO& io = ImGui::GetIO(); (void)io;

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

        generate_ui(io);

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
