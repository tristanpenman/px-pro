# DE10-Nano

This note explores the possibility of an RTL port to the DE10-Nano development board, which is based on a Cyclone-V FPGA. This board has been popularised by the MiSTeR FPGA system.

## Scope

The functional core of the current RTL is largely portable, but the surrounding platform layer is tightly coupled to the Papilio Pro's Spartan-6 FPGA. Supporting the DE10-Nano requires a Quartus/Cyclone V project, replacement clock and memory blocks, an HDMI transmitter interface, new pin and timing constraints, and a new debugger connection.

The CPU, PPU rendering logic, bus decoder, debugger controller, and UART logic should not require fundamental redesign.

## Platform comparison

| Area             | Papilio Pro implementation         | DE10-Nano requirement                         |
|------------------|------------------------------------|-----------------------------------------------|
| FPGA             | Spartan-6 XC6SLX9                  | Cyclone V SoC 5CSEBA6U23I7                    |
| Build tools      | Xilinx ISE 14.7                    | Intel Quartus Prime Lite                      |
| Project format   | XISE                               | QPF, QSF, and SDC                             |
| Input clock      | 32 MHz                             | One of three 50 MHz FPGA clocks               |
| Clock generation | Xilinx `PLL_BASE`                  | Cyclone V PLL IP                              |
| Main memories    | Xilinx Block Memory Generator      | Inferred RAM/ROM or Intel `altsyncram`        |
| Video output     | 12-bit resistor-DAC VGA            | ADV7513 HDMI transmitter                      |
| Debug UART       | FPGA-connected USB UART            | External GPIO UART or an HPS/FPGA integration |
| Programming      | Papilio Loader / Xilinx bitstream  | USB-Blaster II and SOF/RBF/JIC files          |

## Quartus project

The existing ISE project explicitly targets `xc6slx9` and the Spartan-6 family. It cannot be converted merely by changing the device name.

A separate DE10-Nano project should be created under a board-specific directory, for example:

```text
rtl/project/de10_nano/
    px_pro_de10_nano.qpf
    px_pro_de10_nano.qsf
    px_pro_de10_nano.sdc
```

The target device is `5CSEBA6U23I7`. The project should include the portable VHDL sources and new Cyclone V platform files, but not the Xilinx `.xco`, `.xise`, UCF, `unisim`, or `XilinxCoreLib` files.

This can remain a pure FPGA design. Platform Designer and the ARM HPS are not required unless the HPS will provide the debugger transport or configure HDMI.

## Board top level

The current `px_pro` top level exposes a clock, 12-bit RGB VGA output, sync signals, and UART pins. The DE10-Nano instead needs board-facing signals such as:

```text
FPGA_CLK1_50
HDMI_TX_CLK
HDMI_TX_D[23:0]
HDMI_TX_DE
HDMI_TX_HS
HDMI_TX_VS
HDMI_I2C_SCL
HDMI_I2C_SDA
```

Keys, switches, and LEDs can be added for reset, diagnostics, and status indications.

Where practical, `px_pro` should become or remain the board-independent console core. A wrapper such as `rtl/top/de10_nano/px_pro_de10_nano.vhd` should contain the Cyclone V PLL, PLL-lock reset sequencing, HDMI signal adaptation, ADV7513 configuration, board-specific debugger transport, and optional board controls. This keeps FPGA and board details out of the functional RTL.

## Clock generation and reset

The current clock generator uses `IBUFG`, `BUFG`, and `PLL_BASE` from the Xilinx `unisim` library. It accepts 32 MHz and produces approximately 25.143 MHz.

The DE10-Nano provides three 50 MHz FPGA clock sources. The Xilinx block should be replaced with a Quartus-generated Cyclone V PLL. Its output should preferably be approximately 25.175 MHz, the conventional 640 by 480 pixel clock. Retaining 25.143 MHz would preserve the existing implementation's approximately 59.86 Hz refresh rate, but 25.175 MHz is more interoperable with displays.

The new PLL should expose its `locked` output. System reset should remain asserted until the PLL is locked, the generated clock is stable, and a short synchronous hold interval has elapsed. The current design relies on VHDL signal initializers and starts counting immediately after clock edges appear. Quartus normally supports power-up initialization, but an explicit lock-qualified reset is safer and clearer.

The hard-coded `25143000` UART frequency should also become a shared clock-frequency generic or constant. Otherwise a change to the pixel clock silently changes the generated baud timing.

## System RAM and BIOS ROM

`sys_bus` directly instantiates the Xilinx `ram_2k` and `rom_bios` Block Memory Generator wrappers. These wrappers are Xilinx-specific and cannot be synthesized for Cyclone V.

They should be replaced with portable inferred synchronous memories or Quartus `altsyncram` wrappers. Portable inferred memories are preferable because they reduce the amount of vendor-specific RTL.

The replacements must preserve the following behavior:

| Memory   | Depth          | Width | Required behavior                                      |
|----------|----------------|-------|-------------------------------------------------------|
| RAM      | 2,048 entries  | 8 bit | Synchronous read and writable                         |
| BIOS ROM | 32,768 entries | 8 bit | Synchronous read and initialized during configuration |

The one-clock read latency must be preserved. The `sys_bus` ready-state generator explicitly accounts for synchronous block RAM latency, so an asynchronous implementation would alter CPU bus timing.

The ROM must remain mapped at `$8000-$FFFF`, with the CPU reset vectors at ROM offsets `$7FFC` and `$7FFD`.

The existing `rom_bios.mif` is a sequence of binary values rather than an Intel-format MIF. The DE10-Nano build needs an Intel MIF with width, depth, radix, and content declarations, or a VHDL ROM package generated from the BIOS binary. The BIOS build output should be the source of truth for both FPGA targets so their images cannot drift apart.

## HDMI video output

The DE10-Nano does not expose the current resistor-DAC VGA interface. Its HDMI connector is driven through an ADV7513 transmitter. The FPGA supplies the transmitter with parallel video data, horizontal and vertical sync, data enable, and a pixel clock.

The current four-bit channels can be expanded to eight bits by repeating each nibble:

```text
R8 = R4 & R4
G8 = G4 & G4
B8 = B4 & B4
```

The resulting RGB data must be mapped to `HDMI_TX_D[23:0]` according to the selected ADV7513 input mode. The generated pixel clock drives `HDMI_TX_CLK`, and the current sync signals drive `HDMI_TX_HS` and `HDMI_TX_VS` after any required polarity conversion.

The PPU must additionally export a data-enable signal. It should be asserted while both scan counters are within the 640 by 480 visible region and deasserted during blanking. The existing RGB process already performs this visible-region test, so `DE` should be derived from the same condition.

The current sync polarities need to be made deliberate. HSYNC is presently asserted high while VSYNC is asserted low. Conventional 640 by 480 timing uses negative HSYNC and VSYNC. Either both should be corrected in the PPU or the board wrapper should apply the required inversions, with the ADV7513 configured to match.

The ADV7513 must be initialized over I2C before HDMI output works. There are two practical approaches:

- A standalone FPGA I2C state machine containing a fixed configuration-register table.
- HPS/Linux configuration over I2C while the FPGA supplies the video stream.

A small FPGA I2C initializer is the simpler self-contained option for the first port. It avoids requiring an HPS system, bootloader, and Linux solely to obtain video output.

## Pin and timing constraints

The current UCF contains only Papilio Pro pin assignments and must be replaced by Quartus QSF and SDC files.

The QSF must identify the Cyclone V family and exact device and assign at least the following interfaces:

- A 50 MHz FPGA clock.
- All ADV7513 video signals.
- ADV7513 I2C signals.
- Any GPIO UART signals.
- Optional keys, switches, and LEDs.

The assignments should be copied from the current Terasic DE10-Nano System Builder or official board reference files rather than transcribed from an unrelated project. Board revision should be checked before finalizing the complete assignment file.

The SDC should define the 50 MHz input clock, for example:

```tcl
create_clock -name fpga_clk_50 -period 20.000 [get_ports FPGA_CLK1_50]
```

The generated PLL clock must also be constrained, either through automatically derived PLL clocks or explicit generated-clock constraints. The ADV7513 output interface should have output timing constraints relative to the forwarded pixel clock.

## Debugger transport

The onboard DE10-Nano USB-to-UART connection belongs to the HPS and is not connected directly to general FPGA I/O. The existing `RX` and `TX` signals therefore cannot simply be assigned to the onboard UART connector.

The available approaches are:

| Approach                  | RTL impact | Advantages                                      | Disadvantages                                  |
|---------------------------|------------|-------------------------------------------------|------------------------------------------------|
| External GPIO USB UART    | Low        | Retains the existing UART and debugger protocol | Requires an external 3.3 V UART adapter        |
| HPS-to-FPGA transport     | High       | Can use Linux, networking, or the HPS UART      | Requires Platform Designer and HPS software    |
| Intel JTAG UART           | Medium     | Uses the onboard USB-Blaster during development | Requires Intel IP and a byte-stream adaptation |

An external 3.3 V USB-UART adapter connected to a GPIO header is the lowest-risk option for the initial port. It allows `rs232_rx`, `rs232_tx`, `debug_ctrl`, and the host-side debugger to remain unchanged. The adapter must use 3.3 V signalling.

HPS integration can be added later by bridging the existing debugger byte stream or command interface to Avalon registers or FIFOs.

## PPU line buffers

The two PPU line buffers currently use asynchronous reads. Quartus may implement these buffers in logic or MLAB memory rather than Cyclone V M10K block RAM.

This is not necessarily a functional or resource problem because the two buffers total only 7,680 bits. The post-synthesis reports should nevertheless be checked for memory inference, read-during-write behavior, timing at the pixel clock, and warnings about initialized inferred memory.

Changing the buffers to synchronous M10K RAM would introduce a read-cycle delay. The PPU video pipeline would then need to be delayed by one pixel clock to preserve pixel and sync alignment. This conversion should not be made without corresponding simulation tests.

## Build and programming flow

A separate build entry point such as `scripts/rtl-de10-nano.sh` should run Quartus compilation and generate the appropriate programming files:

| File | Purpose                                      |
|------|----------------------------------------------|
| SOF  | Immediate configuration through JTAG         |
| RBF  | Optional loading by the HPS or U-Boot      |
| JIC  | Optional persistent serial-flash programming |

The current ISE Docker build and Papilio programming script cannot build or program the DE10-Nano.

Initial development should use the onboard USB-Blaster II and `quartus_pgm` to load an SOF. Persistent EPCS programming can be added after the design is stable.

## Portable RTL

The following parts should be reusable on Cyclone V with little or no functional modification:

- T65 CPU and `cpu_core`.
- `sys_bus` decoding and ready-state logic after replacing its memories.
- `debug_ctrl`.
- UART receiver and transmitter.
- PPU tile renderer and palette logic.
- VGA counters and scan timing after adding data enable and settling sync polarity.
- The existing 2 KB RAM and 32 KB ROM memory map.

The legacy `std_logic_unsigned` use inside the T65 core is supported by Quartus. Converting it to `numeric_std` would improve portability, but it should be treated as a separate cleanup rather than part of the minimum board port.

## Implementation order

1. Create the Quartus project and DE10-Nano top-level wrapper.
2. Add the 50 MHz to pixel-clock PLL and lock-qualified reset.
3. Replace RAM and ROM and verify CPU reset-vector execution in simulation.
4. Add HDMI parallel signals and a fixed ADV7513 initialization table.
5. Compile and inspect memory inference and timing reports.
6. Add an external GPIO UART and exercise the existing debugger.
7. Program an SOF and manually verify HDMI output on the board.
8. Add persistent flash or HPS-based loading if required.

The minimum viable port does not require DDR3, Platform Designer, or the HPS. The unavoidable changes are the Quartus project, PLL, memories, QSF and SDC constraints, HDMI and ADV7513 interface, and debugger wiring.

## References

- [Intel DE10-Nano development board user manual](https://www.intel.com/content/www/us/en/developer/articles/guide/de10-nano-development-board-user-manual.html)
- [Intel DE10-Nano getting-started guide](https://www.intel.com/content/www/us/en/developer/articles/guide/terasic-de10-nano-get-started-guide.html)
- [Analog Devices ADV7513 DE10-Nano guide](https://analogdevicesinc.github.io/documentation/solutions/reference-designs/adv7513/user-guide.html)
- [Terasic DE10-Nano downloads](https://www.terasic.com.tw/cgi-bin/page/archive.pl?CategoryNo=234&Language=English&No=1046&PartNo=4)
