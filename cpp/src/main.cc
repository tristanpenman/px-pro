#include <iostream>
#include <ostream>
#include <string>

#include "bus.h"
#include "cpu.h"
#include "machine.h"
#include "window.h"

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
        g_bus.load(biosPath);
    }

    g_cpu.reset();

    return mainWindow();
}
