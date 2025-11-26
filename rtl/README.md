# RTL

This directory will contain the Xilinx ISE project files for the PX Pro core.

## CPU

Initial attempt will be to integrate the [T65](https://github.com/mist-devel/T65) 6502 core. T65 has been included as a Git Submodule.

## PPU

Start with a simple VGA output module that I wrote for an earlier project.

## Top

Contains top-level RTL files and constraints for Papilio Pro.

## Flashing

Using [Papilio Loader](https://github.com/GadgetFactory/Papilio-Loader):

```
sudo ./linux32/papilio-prog -f ~/Workspace/px-pro/rtl/px_pro.bit -b bscan_spi_xc6slx9.bit -v -r
```

Using [xc3sprog](https://xc3sprog.sourceforge.net/):

```
sudo xc3sprog -c ftdi -p 0 ~/Workspace/px-pro/rtl/px_pro.bit
```
