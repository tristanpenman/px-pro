#include <memory>

#include "bus.h"
#include "cpu.h"
#include "window.h"

auto g_bus = std::make_shared<Bus>();
auto g_cpu = std::make_shared<CPU>(g_bus);

int main()
{
    g_cpu->reset();

    return main_window();
}
