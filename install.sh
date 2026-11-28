#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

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

MODE=""
for arg in "$@"; do
  case "$arg" in
    --local)
      if [[ -n "$MODE" && "$MODE" != "local" ]]; then
        printf 'Error: --local and --global cannot be used together.\n' >&2
        exit 1
      fi
      MODE="local"
      ;;
    --global)
      if [[ -n "$MODE" && "$MODE" != "global" ]]; then
        printf 'Error: --local and --global cannot be used together.\n' >&2
        exit 1
      fi
      MODE="global"
      ;;
    *)
      printf 'Error: unknown install flag: %s\n' "$arg" >&2
      printf 'Usage: ./install.sh [--local|--global]\n' >&2
      exit 1
      ;;
  esac
done

if [[ -z "$MODE" ]]; then
  while true; do
    printf '\n[1] Local-only install in %s (Default / Enter)\n' "$LOCAL_PATH"
    printf '[2] Install globally in %s\n' "$GLOBAL_PATH"
    printf 'Choose 1 or 2 [1]: '

    choice=""
    if [[ -r /dev/tty ]]; then
      read -r -n 1 choice < /dev/tty || true
    else
      read -r -n 1 choice || true
    fi
    printf '\n'

    case "$choice" in
      ""|"1")
        MODE="local"
        break
        ;;
      "2")
        MODE="global"
        break
        ;;
      *)
        printf 'Invalid choice: %s\n' "$choice"
        ;;
    esac
  done
fi

if [[ "$EUID" -eq 0 &&
      -n "${SUDO_USER:-}" &&
      "${SUDO_USER}" != "root" ]]; then
  if ! command -v runuser >/dev/null 2>&1; then
    printf 'Error: unable to switch the build back to user %s.\n' "$SUDO_USER" >&2
    exit 1
  fi
  exec runuser -u "$SUDO_USER" -- \
    env HOME="$INVOKING_HOME" \
    "$SCRIPT_DIR/install.sh" \
    "--$MODE"
fi

./bt.sh -p -r

if [[ "$MODE" == "local" ]]; then
  mkdir -p "$(dirname "$LOCAL_PATH")"
  install -m 755 build/dev/arex "$LOCAL_PATH"
  printf '\nInstalled arex locally at %s\n\n' "$LOCAL_PATH"
else
  mkdir -p "$(dirname "$GLOBAL_PATH")"
  if [[ "$EUID" -eq 0 ]]; then
    install -m 755 build/dev/arex "$GLOBAL_PATH"
  else
    if ! command -v sudo >/dev/null 2>&1; then
      printf 'Error: elevated permissions are required for a global install.\n' >&2
      exit 1
    fi
    printf '\nElevated permissions are required for a global install.\n'
    sudo -A install -m 755 build/dev/arex "$GLOBAL_PATH"
  fi
  printf '\nInstalled arex globally at %s\n\n' "$GLOBAL_PATH"
fi
