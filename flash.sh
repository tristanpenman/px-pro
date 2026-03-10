#! /bin/bash

sudo /opt/GadgetFactory/papilio-loader/programmer/linux32/papilio-prog \
  -f ./rtl/px_pro.bit \
  -b /opt/GadgetFactory/papilio-loader/programmer/bscan_spi_xc6slx9.bit \
  -r \
  -v
