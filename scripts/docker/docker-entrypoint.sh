#!/usr/bin/env bash
set -e

ENV_FILE=/opt/Xilinx/14.7/ISE_DS/settings64.sh

if [[ -f "$ENV_FILE" ]]; then
  set -o allexport
  source "$ENV_FILE"
  set +o allexport
fi

/bin/bash -c "$@"
