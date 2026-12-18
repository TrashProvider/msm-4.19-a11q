#!/usr/bin/env bash
set -euo pipefail

insert_before_last_endmenu() {
  local line="$1"
  local file="$2"

  grep -qxF "$line" "$file" && return 0

  local last_line
  last_line=$(grep -n '^[[:space:]]*endmenu[[:space:]]*$' "$file" | tail -n1 | cut -d: -f1 || true)

  if [ -n "$last_line" ]; then
    sed -i "${last_line}i\\${line}" "$file"
  else
    echo "$line" >> "$file"
  fi
}

# local run
if [ -t 0 ] && [ -z "${KSU:-}" ] && [ -z "${NM:-}" ]; then
  read -rp "Integrate KernelSU? [y/N]: " ans_ksu
  [[ "${ans_ksu,,}" == "y" ]] && KSU=1 || KSU=0
  if [ "$KSU" = "1" ] && [ -z "${OVERWRITE_KSU_REPO:-}" ]; then
    read -rp "KSU repo (Leave blank for default RexxSU): " input_ksu_repo
    OVERWRITE_KSU_REPO="${input_ksu_repo:-}"
  fi

  read -rp "Integrate NoMount? [y/N]: " ans_nm
  [[ "${ans_nm,,}" == "y" ]] && NM=1 || NM=0
  if [ "$NM" = "1" ] && [ -z "${OVERWRITE_NM_REPO:-}" ]; then
    read -rp "NoMount repo (Leave blank default): " input_nm_repo
    OVERWRITE_NM_REPO="${input_nm_repo:-}"
  fi
fi

KSU_REPO="${OVERWRITE_KSU_REPO:-https://github.com/RexxSU/KernelSU.git}"
NM_REPO="${OVERWRITE_NM_REPO:-https://github.com/maxsteeel/nomount.git}"

if [ "${KSU:-0}" = "1" ]; then
  echo "=> Integrating KernelSU from: $KSU_REPO"
  rm -rf xxksu
  git clone "$KSU_REPO" xxksu
  ln -sfn "$PWD/xxksu/kernel" drivers/kernelsu

  insert_before_last_endmenu 'source "drivers/kernelsu/Kconfig"' drivers/Kconfig
  grep -qxF 'obj-$(CONFIG_KSU) += kernelsu/' drivers/Makefile || \
    echo 'obj-$(CONFIG_KSU) += kernelsu/' >> drivers/Makefile
fi

if [ "${NM:-0}" = "1" ]; then
  echo "=> Integrating NoMount from: $NM_REPO"
  rm -rf nomount
  git clone "$NM_REPO" nomount
  ln -sfn "$PWD/nomount/kernel/src" fs/nomount

  insert_before_last_endmenu 'source "fs/nomount/Kconfig"' fs/Kconfig
  grep -qxF 'obj-$(CONFIG_NOMOUNT) += nomount/' fs/Makefile || \
    echo 'obj-$(CONFIG_NOMOUNT) += nomount/' >> fs/Makefile
fi
