#pragma once

#include <memory>

class Bus;

class CPU
{
public:
  CPU(std::shared_ptr<Bus> bus);

  void reset();
  void step();

  enum Status {
    kCarry            = 1 << 0,
    kZero             = 1 << 1,
    kInterruptDisable = 1 << 2,
    kDecimal          = 1 << 3,
    kBreak            = 1 << 4,
    kUnused           = 1 << 5,
    kOverflow         = 1 << 6,
    kNegative         = 1 << 7
  };

private:
  std::shared_ptr<Bus> m_bus;

  // registers
  uint8_t m_a;
  uint8_t m_x;
  uint8_t m_y;

  // stack pointer
  uint8_t m_sp;

  // program counter
  uint16_t m_pc;

  // status register
  uint8_t m_status;
};
