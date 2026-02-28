#include <iostream>
#include <memory>
#include <ostream>
#include <string>

#include "bus.h"
#include "cpu.h"
#include "window.h"

auto g_bus = std::make_shared<Bus>();
auto g_cpu = std::make_shared<CPU>(g_bus);

int main(const int argc, char *argv[])
{
    std::string bios_path;

    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--bios" && i + 1 < argc) {
            bios_path = argv[i + 1];
            ++i;
        }
    }

    if (!bios_path.empty()) {
        std::cout << "Loading " << bios_path << std::endl;
        g_bus->load(bios_path);
    }

    g_cpu->reset();

    return main_window();
}
