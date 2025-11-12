# Storage

It should be possible to load ROMs from an SD card.

Ideal scenario is:

* Wire up an SPI-mode SD card to the FPGA via IO pins
* Write a tiny bootloader that understands FAT FS
* Load the ROM into external RAM before handing control to console core

## Boot sequence

* Initialize SD card in SPI mode
* Mount FAT filesystem or scan raw sectors
  * This would probably need to be done in the bootloader or BIOS code
* Enumerate `*.ROM` files
* Draw a text menu (e.g. 40×25 char) listing ROMs
* On selection, read file sectors and copy into a fixed RAM region (e.g. start of SDRAM)
