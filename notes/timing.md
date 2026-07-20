# Timing

PX Pro uses separate logical rates for CPU execution and video output. The emulator should reproduce these rates using a virtual scheduler, while the RTL should keep the components in a single physical clock domain where practical.

## Clock rates

The FPGA board supplies a 32 MHz input clock. The existing PLL configuration produces the main clock as follows:

```text
32 MHz × 22 ÷ 28 = 25.142857 MHz
```

This clock is suitable for the 800 by 525 VGA raster:

```text
25.142857 MHz ÷ (800 × 525) = approximately 59.86 Hz
```

The intended CPU rate is 4 MHz. The ratio between the video and CPU rates is therefore:

```text
25.142857 MHz ÷ 4 MHz = 44/7
```

Equivalently, there are 44 video clocks for every seven CPU cycles.

For comparison, an NTSC NES uses a 21.477272 MHz master clock. Its PPU dot rate is approximately 5.369318 MHz and its CPU rate is approximately 1.789773 MHz, giving three PPU dots per CPU cycle. PX Pro does not need to reproduce this relationship unless NES-compatible raster timing becomes a design goal.

## RTL clocks

The PPU, VGA output, system bus, block RAM, UART, and debugger should continue to use the 25.142857 MHz `clk_main` clock. Reducing `clk_main` to 4 MHz would break VGA timing and require changes to UART timing.

The CPU should also receive `clk_main`, but its state should advance only when a CPU clock-enable is asserted. This avoids introducing another physical clock domain and the associated synchronization logic.

Because the desired ratio is exactly 7/44, a phase accumulator can generate seven CPU enables every 44 main clocks:

```vhdl
signal cpu_phase_s : integer range 0 to 43 := 0;
signal cpu_ce_s    : std_logic := '0';

process(clk_main)
begin
  if rising_edge(clk_main) then
    cpu_ce_s <= '0';

    if cpu_phase_s >= 37 then
      cpu_phase_s <= cpu_phase_s - 37; -- phase + 7 - 44
      cpu_ce_s <= '1';
    else
      cpu_phase_s <= cpu_phase_s + 7;
    end if;
  end if;
end process;
```

The enable intervals alternate between six and seven main clocks. This introduces no separate clock domain and produces an exact long-term CPU rate of 4 MHz.

The T65 `Enable` input should combine this signal with debugger run and step control:

```vhdl
enable_s <= cpu_ce_s and (dbg_run or dbg_step or step_pending_s);
```

Debug stepping must remain pending until a CPU-enabled cycle actually completes. CPU writes should also become one-clock strobes qualified by `cpu_ce_s`; otherwise a T65 write state remains asserted for six or seven main clocks. Debugger memory writes should remain independent of `cpu_ce_s`.

The current alternating `cpu_ready` generation should be revisited as part of this change. With six or seven `clk_main` edges between CPU advances, synchronous block RAM normally has enough time to produce read data before the following CPU cycle. Retaining the existing read wait states would reduce effective CPU throughput below the intended rate.

The resulting RTL clock structure is:

```text
32 MHz input
    |
    +-- PLL --> 25.142857 MHz clk_main
                    |
                    +-- PPU and VGA: every clock
                    +-- UART, debugger, bus and RAM: every clock
                    +-- CPU: enabled seven times per 44 clocks
```

Running the PPU at the VGA pixel rate keeps the design simple and provides substantial rendering bandwidth. It does, however, make raster timing specific to PX Pro rather than NES-compatible. If a separate logical PPU rate is required later, the PPU state machine can use another clock-enable while the VGA counters and line-buffer output continue advancing on every `clk_main` edge.

## Emulator scheduler

The emulator should use elapsed time from `std::chrono::steady_clock`. It should not create a thread for each emulated clock or sleep for individual cycles.

The existing `CPU::step()` method accounts for one CPU cycle. A 4 MHz accumulator can therefore determine how many times it must be called during each pass through the UI loop:

```cpp
class Machine
{
public:
    void runFor(std::chrono::nanoseconds elapsed)
    {
        constexpr std::int64_t kCpuFrequency = 4'000'000;
        constexpr std::int64_t kNanosecondsPerSecond = 1'000'000'000;

        cpuTimeRemainder_ += elapsed.count() * kCpuFrequency;

        const auto cycles =
            cpuTimeRemainder_ / kNanosecondsPerSecond;

        cpuTimeRemainder_ %= kNanosecondsPerSecond;

        for (std::int64_t cycle = 0; cycle < cycles; ++cycle) {
            cpu_.step();
        }
    }

private:
    std::int64_t cpuTimeRemainder_ = 0;
    CPU cpu_;
};
```

At a 60 Hz UI refresh rate, this normally executes approximately 66,667 CPU cycles per frame. The remainder prevents fractional cycles from being lost over time.

The timing origin should be reset when execution starts after a pause. The scheduler should also limit catch-up after a breakpoint, window drag, or system suspension so that a large elapsed interval does not freeze the UI. For example, it could accept at most 100 ms of elapsed time in one update, corresponding to 400,000 CPU cycles.

The framebuffer should continue to be generated once per UI frame. The current PPU is not a clocked state machine: it produces an image directly from memory, so invoking it at 25.142857 MHz would provide no additional accuracy.

The initial emulator model is therefore:

```text
CPU execution:     4 MHz
PPU memory access: immediate
Framebuffer:       generated once per UI frame
VGA raster:        not simulated
```

## Raster-accurate scheduling

If raster position later becomes visible to software, the emulator can schedule CPU and video events against a common virtual timebase. A frequency of 176 MHz expresses both rates as integers:

```text
PPU/VGA tick: every 7 virtual time units
CPU tick:     every 44 virtual time units
```

A cycle-ordered scheduler can then select whichever component has the next event:

```cpp
class Machine
{
public:
    void runUntil(std::uint64_t targetTime)
    {
        while (emulatedTime_ < targetTime) {
            if (nextCpuTime_ <= nextVideoTime_) {
                cpu_.clock();
                nextCpuTime_ += kCpuPeriod;
            } else {
                ppu_.clock();
                vga_.clock();
                nextVideoTime_ += kVideoPeriod;
            }

            emulatedTime_ = std::min(nextCpuTime_, nextVideoTime_);
        }
    }

private:
    static constexpr std::uint64_t kCpuPeriod = 44;
    static constexpr std::uint64_t kVideoPeriod = 7;

    std::uint64_t emulatedTime_ = 0;
    std::uint64_t nextCpuTime_ = 0;
    std::uint64_t nextVideoTime_ = 0;

    CPU cpu_;
    PPU ppu_;
    VGA vga_;
};
```

This preserves the ordering of CPU register accesses and PPU raster activity. Calling a PPU function more than 25 million times per second may be unnecessarily expensive, so the eventual PPU should support advancing to the next significant event or processing multiple inactive cycles at once. Significant events include the end of a scanline, blanking transitions, CPU accesses to PPU registers, frame completion, and interrupt generation.

For cycle-accurate correspondence with synchronous RTL, components should eventually evaluate their inputs and then commit their new state as separate phases:

```cpp
bus_.evaluate();
cpu_.evaluate();
ppu_.evaluate();

cpu_.commit();
ppu_.commit();
bus_.commit();
```

This prevents the result from depending on whether the C++ scheduler happens to call the CPU or PPU first for events occurring at the same virtual time. The current CPU executes an instruction's functional effects at the beginning of its cycle count, so this two-phase model is only necessary if cycle-for-cycle RTL correspondence becomes a goal.

## Applying the timing model to the RTL

The RTL implementation should preserve `clk_main` as the only ordinary internal clock. The CPU divider is a clock-enable generator rather than a second clock generator: all sequential processes continue to use `rising_edge(clk_main)`, and `cpu_ce_s` determines which edges advance the CPU or complete a CPU bus transfer.

This change affects the top level, CPU wrapper, system bus, and reset-vector startup logic. The PPU and VGA datapaths do not need a new clock or clock-enable when they are intended to run at the full pixel rate.

### Generate the CPU enable at the top level

The top-level module should own the frequency relationship because it already owns the PLL and distributes `clk_main`. Add `cpu_phase_s` and `cpu_ce_s` alongside the existing system signals in `px_pro.vhd`, and reset the phase while `reset_n` is low:

```vhdl
signal cpu_phase_s : integer range 0 to 43 := 0;
signal cpu_ce_s    : std_logic := '0';

process(clk_main)
begin
  if rising_edge(clk_main) then
    cpu_ce_s <= '0';

    if reset_n = '0' then
      cpu_phase_s <= 0;
    elsif cpu_phase_s >= 37 then
      cpu_phase_s <= cpu_phase_s - 37;
      cpu_ce_s <= '1';
    else
      cpu_phase_s <= cpu_phase_s + 7;
    end if;
  end if;
end process;
```

Resetting the phase is not required to obtain the correct average frequency, but it makes the first CPU edge and all subsequent simulations deterministic. `cpu_ce_s` must remain a one-`clk_main`-cycle pulse and must not be routed through a clock buffer or used in `rising_edge(cpu_ce_s)`.

Pass the enable explicitly to both the CPU wrapper and system bus:

```vhdl
u_cpu: entity work.cpu_core
  port map(
    clk    => clk_main,
    cpu_ce => cpu_ce_s,
    -- remaining ports
  );

u_bus: entity work.sys_bus
  port map(
    clk    => clk_main,
    cpu_ce => cpu_ce_s,
    -- remaining ports
  );
```

Giving the signal a dedicated port makes the bus-transfer boundary visible and avoids duplicating phase accumulators in different modules.

### Apply the enable to the T65

Add `cpu_ce` as an input to `cpu_core`. The T65 clock remains connected directly to `clk_main`, while its `Enable` input is qualified by `cpu_ce`:

```vhdl
signal run_request_s : std_logic;

run_request_s <= dbg_run or dbg_step or step_pending_s;
enable_s <= cpu_ce and run_request_s;
```

The T65 samples `Rdy` only when `Enable` is active, so its address, read/write state, and registers remain stable between CPU enables. This stability is what gives synchronous memory several main-clock edges to complete each read.

The step-pending state must capture a debugger request even when it does not coincide with `cpu_ce`. It must only clear when an enabled CPU transfer completes:

```vhdl
process(clk)
begin
  if rising_edge(clk) then
    if reset_n = '0' then
      step_pending_s <= '0';
    elsif cpu_ce = '1' and (rdy = '1' or rw_n_s = '0') then
      step_pending_s <= '0';
    elsif dbg_step = '1' then
      step_pending_s <= '1';
    end if;
  end if;
end process;
```

If `dbg_step` is asserted on the same edge as `cpu_ce`, `enable_s` allows that cycle immediately and the completion condition takes priority so it is not repeated. If that enabled read encounters `rdy = '0'`, or if the request arrives between enables, `step_pending_s` holds the request until the next eligible CPU edge. `dbg_step_active` should remain asserted from the request until that transfer completes so the top-level bus continues treating the CPU as active.

The debugger's definition of a step remains one T65 bus cycle, matching its current behavior. An instruction-step command would require continuing to generate CPU enables until the T65 returns to an instruction boundary.

### Adapt synchronous reads

At present, `sys_bus` alternates `cpu_ready` on read cycles because the CPU and block RAM advance on the same clock edge. After adding `cpu_ce`, the timing of a typical read becomes:

```text
CPU-enable edge N:     T65 completes the old read and presents a new address
next clk_main edge:    block RAM captures the new address
following clocks:      block RAM output remains stable
CPU-enable edge N + 1: T65 consumes the stable read data
```

There are either six or seven `clk_main` periods between the two CPU-enable edges. A one-cycle synchronous block RAM therefore has ample time to return data, and normal CPU reads need no alternating wait state. `cpu_ready` can remain asserted for ordinary CPU operation.

If a slower peripheral is introduced later, it can deassert `cpu_ready` until its result is valid. A scheduled CPU enable for which `cpu_ready` is low still represents a 4 MHz CPU clock with a wait state: the T65 observes the edge but does not complete the bus cycle. The next `cpu_ce` retries the same transfer.

Debugger reads are separate transactions on `clk_main` and should retain their existing request/ready handshake. Removing CPU read wait states must not turn `dbg_mem_ready` into a combinational response, because the block RAM used by the debugger remains synchronous.

### Convert CPU writes to strobes

Between CPU enables, the T65 holds `rw_n_s`, its address, and its write data stable. If the existing level-sensitive RAM and PPU write enables are left unchanged, the same CPU write is performed on every intervening `clk_main` edge.

Qualify CPU writes with `cpu_ce` so each bus cycle causes exactly one destination write. The strobe occurs at the CPU-enable edge that completes the write cycle:

```vhdl
cpu_write_strobe_s <= '1'
  when cpu_ce = '1' and dbg_cpu_halted = '0' and rw_n = '0'
  else '0';

debug_write_strobe_s <= '1'
  when dbg_cpu_halted = '1' and dbg_mem_wr = '1'
  else '0';
```

RAM write enable can then distinguish CPU and debugger transfers:

```vhdl
ram_we(0) <= '1'
  when ram_sel = '1' and
       (cpu_write_strobe_s = '1' or debug_write_strobe_s = '1')
  else '0';
```

The PPU should receive an equivalent one-cycle write select. Its read data can remain combinationally selected throughout the CPU bus cycle; only the registered write operation needs the strobe. This distinction matters even though repeated writes to the current RAM and scroll registers appear harmless, because future FIFO, interrupt-acknowledge, DMA, and audio registers may have side effects on every write.

### Preserve startup through the reset vector

The top level currently forces the CPU to run until it observes reads from `$FFFC` and `$FFFD`. With a throttled CPU, merely observing `$FFFD` on an arbitrary `clk_main` edge is not sufficient: the address can be visible several clocks before the CPU-enable edge that completes the read.

Qualify reset-vector progress with completed CPU cycles:

```vhdl
cpu_cycle_complete_s <= cpu_ce_s and
                        (cpu_ready_s or not cpu_rw_n);

if cpu_cycle_complete_s = '1' and
   cpu_rw_n = '1' and cpu_addr = x"FFFC" then
  reset_vec_fffc_seen <= '1';
end if;

if cpu_cycle_complete_s = '1' and
   cpu_rw_n = '1' and cpu_addr = x"FFFD" and
   reset_vec_fffc_seen = '1' then
  reset_vec_fffd_seen <= '1';
end if;
```

This keeps `reset_vector_force_run` asserted until the high reset-vector byte has actually been consumed. Without this qualification, force-run could be removed while the `$FFFD` bus cycle is still waiting for its next CPU enable, leaving the CPU halted partway through reset.

The reset hold counter itself should continue to use `clk_main`. The T65 reset input is independent of `cpu_ce`, so the core remains reset continuously rather than only seeing reset on CPU-enabled edges.

### Leave the PPU and VGA at the pixel rate

No timing divider is needed in `ppu_core`, `ppu_vga`, `ppu_tile_renderer`, or the line buffers for the current design. Their sequential processes continue to use every rising edge of `clk_main`.

The VGA counters advance through all 800 horizontal positions and 525 vertical positions at 25.142857 MHz. The display path reads one 320-pixel line-buffer entry for every two horizontal VGA pixels, while the renderer uses the same raster position to fill the alternate buffer. CPU writes to PPU registers are synchronized by the shared `clk_main` domain and become visible to the renderer after the corresponding registered write edge.

If a future logical PPU state machine needs a rate different from the VGA pixel rate, add a `ppu_ce` signal only to that state machine. Do not apply it to the VGA counters or line-buffer display port. This preserves a stable VGA raster while allowing logical rendering events to follow another console-specific rate.

### Keep UART and debugger timing unchanged

The UART frequency generics should remain set to the actual `clk_main` rate. Since the PLL output does not change, their current baud-rate calculation is unaffected. The debugger controller also remains on `clk_main`, allowing it to receive commands and inspect memory while the CPU is halted or waiting for its next enable.

Run/step controls cross no clock domain because the debugger, phase accumulator, and CPU wrapper all use `clk_main`. They still need pulse-versus-level behavior to be explicit, but they do not require asynchronous synchronizers.

### Verify the RTL timing

The timing change should be accompanied by simulation checks covering the frequency relationship and bus behavior. At minimum, verify that:

- Exactly seven `cpu_ce_s` pulses occur in every 44 `clk_main` cycles after reset.
- The gap between consecutive CPU enables is always six or seven main clocks.
- T65 address and register state change only on enabled, completed CPU cycles.
- Each CPU write produces exactly one RAM or PPU write strobe.
- Debugger memory reads and writes still complete while the CPU is halted.
- A debugger step arriving between CPU enables is retained and completes exactly one T65 bus cycle.
- Reset force-run remains active through completed reads of both `$FFFC` and `$FFFD`.
- VGA horizontal and vertical totals remain 800 and 525 clocks respectively.
- UART baud timing remains derived from 25.142857 MHz rather than 4 MHz.

After simulation, build the ISE project with `scripts/rtl.sh` and confirm that the generated timing report still constrains `clk_main` as the real clock. `cpu_ce_s` should appear as ordinary synchronous data, not as a derived clock. Hardware flashing and visual verification should only be performed when explicitly requested.
