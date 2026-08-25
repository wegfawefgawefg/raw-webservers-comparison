#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

HOST="${HOST:-127.0.0.1}"
PORT_WAS_SET="${PORT+x}"
server_pid=""

port_is_free() {
  local port="$1"
  ! ss -ltn "sport = :$port" | grep -q LISTEN
}

choose_port() {
  if [[ -n "$PORT_WAS_SET" ]]; then
    return
  fi

  local candidate
  for candidate in $(seq 8080 8120); do
    if port_is_free "$candidate"; then
      PORT="$candidate"
      export PORT
      return
    fi
  done

  printf '[dev] no free port found from 8080 to 8120\n' >&2
  exit 1
}

stop_server() {
  if [[ -n "$server_pid" ]] && kill -0 "$server_pid" 2>/dev/null; then
    kill "$server_pid" 2>/dev/null || true
    wait "$server_pid" 2>/dev/null || true
  fi
  server_pid=""
}

start_server() {
  stop_server
  choose_port
  ./scripts/build.sh
  printf '\n[dev] starting cpp-webserver on http://%s:%s\n' "$HOST" "$PORT"
  HOST="$HOST" PORT="$PORT" ./build/cpp-webserver &
  server_pid="$!"
}

restart_server() {
  printf '\n[dev] change detected, rebuilding\n'
  start_server
}

cleanup() {
  stop_server
}

trap cleanup EXIT INT TERM

watched_files() {
  find CMakeLists.txt src -type f \( -name '*.cpp' -o -name '*.hpp' -o -name '*.h' -o -name 'CMakeLists.txt' \) -print | sort
}

start_server

if command -v entr >/dev/null 2>&1; then
  while true; do
    watched_files | entr -d sh -c 'exit 0'
    restart_server
  done
elif command -v inotifywait >/dev/null 2>&1; then
  while true; do
    inotifywait -qq -r -e close_write,create,delete,move CMakeLists.txt src
    restart_server
  done
else
  last_snapshot="$(watched_files | xargs -r stat -c '%n:%Y:%s' 2>/dev/null || true)"

  while true; do
    sleep 1
    snapshot="$(watched_files | xargs -r stat -c '%n:%Y:%s' 2>/dev/null || true)"
    if [[ "$snapshot" != "$last_snapshot" ]]; then
      last_snapshot="$snapshot"
      restart_server
    fi
  done
fi
