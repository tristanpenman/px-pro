FROM ubuntu:18.04

ENV DEBIAN_FRONTEND=noninteractive
ENV LANG=C.UTF-8
ENV LC_ALL=C.UTF-8
ENV TERM=xterm-256color

# Basic tools + 32-bit compatibility + X11 libs that ISE wants
RUN dpkg --add-architecture i386 && \
    apt-get update && \
    apt-get upgrade -y && \
    apt-get install -y \
      bc \
      build-essential \
      libfontconfig1 \
      libgtk2.0-0 \
      libice6 \
      libncurses5 \
      libncurses5:i386 \
      libsm6 \
      libstdc++6 \
      libstdc++6:i386 \
      libusb-1.0-0 \
      libusb-1.0-0-dev \
      libx11-6 \
      libxau6 \
      libxdmcp6 \
      libxext6 \
      libxft2 \
      libxi6 \
      libxrender1 \
      libxtst6 \
      vim \
      wget && \
    apt-get clean && \
    rm -rf /var/lib/apt/lists/*

# Install ISE 14.7 (you must provide the tarball)
ADD Xilinx_ISE_DS_Lin_14.7_1015_1.tar /tmp/ise-installer

# Copy install script
ADD headless-install.sh /scripts/headless-install.sh

# Install actual Xilinx software in headless mode
RUN yes | /tmp/ise-installer/Xilinx_ISE_DS_Lin_14.7_1015_1/bin/lin64/batchxsetup \
    --batch /scripts/headless-install.sh && \
    rm -rf /tmp/*

# Environment for ISE tools
ENV XILINX=/opt/Xilinx/14.7/ISE_DS
ENV PATH="$XILINX/ISE/bin/lin64:$XILINX/ISE/bin/lin:$PATH"

# Path to license file
ENV XILINXD_LICENSE_FILE="/workspace/Xilinx.lic"

# Default workdir for your projects
WORKDIR /workspace

# Add entrypoint script
ADD docker-entrypoint.sh /scripts/docker-entrypoint.sh
RUN chmod +x /scripts/docker-entrypoint.sh

# Entrypoint that ensures environment is set correctly
ENTRYPOINT ["/scripts/docker-entrypoint.sh"]

# Default command: interactive bash shell
CMD ["/bin/bash"]
