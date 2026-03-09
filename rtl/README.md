# RTL

This directory will contain the Xilinx ISE project files for the PX Pro.

## CPU

This project is based on the 6502 CPU. We've used a [T65](https://github.com/mist-devel/T65) 6502 core, which has been included as a Git Submodule.

## PPU

Start with a simple VGA output module that I wrote for an earlier project.

## Top

Contains top-level RTL files and constraints for Papilio Pro.

## Flashing

Using [Papilio Loader](https://github.com/GadgetFactory/Papilio-Loader):

```
sudo /opt/GadgetFactory/papilio-loader/linux32/papilio-prog \
  -f ~/Workspace/px-pro/rtl/px_pro.bit \
  -b bscan_spi_xc6slx9.bit \
  -v \
  -r
```

Using [xc3sprog](https://xc3sprog.sourceforge.net/):

```
sudo xc3sprog -c ftdi -p 0 ~/Workspace/px-pro/rtl/px_pro.bit
```

## Debugging

A simple RS232 debugging interface has been included. This can be accessed via the Papilio Pro's UART connection.

### Linux

When you connect the USB cable, it may be listed as one of several USB devices:

```
/dev/ttyUSB1
/dev/ttyUSB2
...
```

The easiest way to figure out which one is to check `ls /dev/ttyUSB*` before and after connecting the calb.e

The debug interface expects a baud rate of 9600.

Using `minicom`, you will need to configure the serial port like so, but using the appropriate USB device:

    +-----------------------------------------------------------------------+
    | A -    Serial Device      : /dev/ttyUSB1                              |
    | B - Lockfile Location     : /var/lock                                 |
    | C -   Callin Program      :                                           |
    | D -  Callout Program      :                                           |
    | E -    Bps/Par/Bits       : 9600 8N1                                  |
    | F - Hardware Flow Control : No                                        |
    | G - Software Flow Control : No                                        |
    |                                                                       |
    |    Change which setting?                                              |
    +-----------------------------------------------------------------------+

Alternatively:

    minicom -d /dev/ttyUSB1 -b 9600 -8

For `screen`, you can use:

    screen /dev/ttyUSB1 9600

You may need to run these via `sudo` to gain access to the USB device.

### Windows

On Windows, you can use a terminal emulator such as [putty](https://www.putty.org).

```bash
sudo minicom --baudrate 9600 --device /dev/ttyUSB3 -8
```
