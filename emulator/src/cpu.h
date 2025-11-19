#pragma once

#include <memory>

class Bus;

class CPU
{
public:
  CPU(std::shared_ptr<Bus> bus);
  void reset();
  void step();

private:
  std::shared_ptr<Bus> _bus;
};
