#include <iostream>
#include <memory>
#include <ostream>
#include <string>

#include "bus.h"
#include "cpu.h"
#include "window.h"

auto g_bus = std::make_shared<Bus>();
auto g_cpu = std::make_shared<CPU>(g_bus);

int main(const int argc, char* argv[])
{
    std::string biosPath;

    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--bios" && i + 1 < argc) {
            biosPath = argv[i + 1];
            ++i;
        }
    }

    if (!biosPath.empty()) {
        std::cout << "Loading " << biosPath << std::endl;
        g_bus->load(biosPath);
    }

    g_cpu->reset();

    return mainWindow();
}
