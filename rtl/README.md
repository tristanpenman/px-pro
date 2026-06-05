# RTL

This directory will contain the Xilinx ISE project files for the PX Pro.

## CPU

This project is based on the 6502 CPU. We've used a [T65](https://github.com/mist-devel/T65) 6502 core, which has been included as a Git Submodule.

## PPU

Start with a simple VGA output module that I wrote for an earlier project.

## Top

Contains top-level RTL files and constraints for Papilio Pro.

## Flashing

### Papilio Loader

To flash the FPGA using [Papilio Loader](https://github.com/GadgetFactory/Papilio-Loader):

```bash
sudo /opt/GadgetFactory/papilio-loader/linux32/papilio-prog \
  -f ~/Workspace/px-pro/rtl/px_pro.bit \
  -b bscan_spi_xc6slx9.bit \
  -v \
  -r
```

Using `-b bscan_spi_xc6slx9.bit` and `-r` will ensure that the SPI flash is updated, and that the FPGA is reconfigured after writing. Omitting `-b` will directly reconfigure the FPGA without updating flash. Omitting `-r` will bypass reconfiguring the FPGA.

### xc3sprog

An alternative is to use [xc3sprog](https://xc3sprog.sourceforge.net/):

```bash
sudo xc3sprog -c ftdi -p 0 ~/Workspace/px-pro/rtl/px_pro.bit
```

## Debugging

This section describes the debugging interface that can be accessed via the Papilio Pro's UART connection.

### Linux

When you connect the USB cable, it may be listed as one of several USB devices:

```
/dev/ttyUSB1
/dev/ttyUSB2
...
```

The easiest way to figure out which one is to check `ls /dev/ttyUSB*` before and after connecting the cable.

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

If `minicom` reports **Offline**, that is a modem-control/carrier status from the USB-UART adapter, not a `debug_ctrl` parser issue. Ensure hardware/software flow control are disabled and, if needed, disable modem/carrier handling for the session.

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

### Commands

Note that `debug_ctrl` is command-based, not a general full-byte echo interface. The currently supported commands are:

* `h` - halt execution
* `r` - resume
* `s` - single step
* `p` - print CPU status register as two hex digits
* `m XXXX` - read memory byte at hexadecimal address `XXXX` and print as two hex digits

More will be added in time.

## Troubleshooting

### No Device

If you experience this With `papilio-prog` (via the `flash.sh` script):

```
Could not access USB device 0403:6010. If this is linux then make sure you can access the device or use sudo.
```

OR with `xc3sprog`:

```
Could not open FTDI device (using libftdi): device not found
Unable to access FTDI device with either libftdi or FTD2XX
```

Then you may need to add a udev rule to automatically assigns the FTDI driver to the Papilio Pro's specific hardware IDs. Add the following to `/etc/udev/rules.d/99-papilio.rules`:

```
SUBSYSTEM=="usb", ATTRS{idVendor}=="0403", ATTRS{idProduct}=="a5f8", MODE="0666", RUN+="/sbin/modprobe ftdi_sio"
```

After saving the file, reload udev:

```bash
sudo udevadm control --reload-rules
```

Now disconnect and reconnect the device.
