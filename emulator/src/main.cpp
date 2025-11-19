#include <memory>

#include "bus.h"
#include "cpu.h"

int main()
{
  auto running = true;
  auto bus = std::make_shared<Bus>();;

  CPU cpu(bus);

  // Load program into memory

  cpu.reset();

  while (running) {
    cpu.step();
  }

  return 0;
}
