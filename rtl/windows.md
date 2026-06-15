# Windows

Notes for flashing the FGPA using [Papilio Loader](https://github.com/GadgetFactory/Papilio-Loader).

## Usage

```powershell
papilio-loader.exe "C:\path\to\design.bit" -s -q -x
```

That writes the bitfile to SPI flash, starts immediately, then exits when done.

To load only into the FPGA SRAM instead:

```powershell
papilio-loader.exe "C:\path\to\design.bit" -f -q -x
```

## Command Line Switches

Useful switches:

- `-s`: target SPI flash
- `-f`: target FPGA
- `-q`: execute immediately
- `-x`: exit after the operation
- no `-q`: just opens/populates the GUI with the file selected

The frontend command format is documented in [Java-GUI/help](https://github.com/GadgetFactory/Papilio-Loader/tree/master/Java-GUI/help).

## Headless

For fully headless automation, you can also call the bundled [papilio-prog.exe](https://github.com/GadgetFactory/Papilio-Loader/blob/master/Java-GUI/programmer/win32/papilio-prog.exe) executable directly, but then you must provide the right bscan_spi_*.bit file yourself for
SPI flash:

```powershell
programmer\win32\papilio-prog.exe -v -f "C:\path\to\design.bit" -b "programmer\bscan_spi_xc6slx9.bit" -sa -r
```
