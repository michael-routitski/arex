#!/usr/bin/env bash
set -euo pipefail

GLOBAL_PATH="/usr/local/bin/arex"

resolve_invoking_home() {
  if [[ -n "${SUDO_USER:-}" && "${SUDO_USER}" != "root" ]]; then
    if command -v getent >/dev/null 2>&1; then
      local invoking_home
      invoking_home="$(getent passwd "$SUDO_USER" | cut -d: -f6)"
      if [[ -n "$invoking_home" ]]; then
        printf '%s\n' "$invoking_home"
        return
      fi
    fi
  fi

  if [[ -n "${SUDO_UID:-}" && "${SUDO_UID}" != "0" ]] &&
     command -v getent >/dev/null 2>&1; then
    local invoking_home
    invoking_home="$(getent passwd "$SUDO_UID" | cut -d: -f6)"
    if [[ -n "$invoking_home" ]]; then
      printf '%s\n' "$invoking_home"
      return
    fi
  fi

  if [[ -n "${HOME:-}" ]]; then
    printf '%s\n' "$HOME"
    return
  fi

  printf 'Error: unable to determine the invoking user HOME directory.\n' >&2
  return 1
}

INVOKING_HOME="$(resolve_invoking_home)"
LOCAL_PATH="${INVOKING_HOME}/.local/bin/arex"


if [[ -e "$LOCAL_PATH" || -L "$LOCAL_PATH" || -e "${LOCAL_PATH}-bin" || -L "${LOCAL_PATH}-bin" ]]; then
  rm -f "${LOCAL_PATH}-bin"
  rm -f "$LOCAL_PATH"
  printf 'Removed local installation: %s\n' "$LOCAL_PATH"
else
  printf 'No local installation found at %s\n' "$LOCAL_PATH"
fi

if [[ -e "$GLOBAL_PATH" || -L "$GLOBAL_PATH" || -e "${GLOBAL_PATH}-bin" || -L "${GLOBAL_PATH}-bin" ]]; then
  if [[ "$EUID" -eq 0 ]]; then
    rm -f "$GLOBAL_PATH"
    rm -f "${GLOBAL_PATH}-bin"
  else
    if ! command -v sudo >/dev/null 2>&1; then
      printf 'Error: elevated permissions are required to remove %s.\n' "$GLOBAL_PATH" >&2
      exit 1
    fi
    sudo -A rm -f "$GLOBAL_PATH"
    sudo -A rm -f "${GLOBAL_PATH}-bin"
  fi
  printf 'Removed global installation: %s\n' "$GLOBAL_PATH"
else
  printf 'No global installation found at %s\n' "$GLOBAL_PATH"
fi
