#!/usr/bin/env bash
set -e

ENV_FILE=/opt/Xilinx/14.7/ISE_DS/settings64.sh

if [[ -f "$ENV_FILE" ]]; then
  had_nounset=0
  [[ $- == *u* ]] && had_nounset=1 && set +u
  set -o allexport
  source "$ENV_FILE"
  set +o allexport
  [[ $had_nounset -eq 1 ]] && set -u
fi

/bin/bash -c "$@"
