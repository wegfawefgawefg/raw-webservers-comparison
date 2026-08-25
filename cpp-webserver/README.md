# C++ Webserver

Basic C++ equivalent of `~/Coding/Learn/lua-webserver`.

This version intentionally avoids a web framework so the moving parts are visible: POSIX sockets, a small request parser, a route table, response serialization, and an RAII file-descriptor wrapper.

## Build

```bash
./scripts/build.sh
```

## Run

```bash
./scripts/run.sh
```

The script picks a free port starting at `8080`. Useful knobs:

```bash
HOST=0.0.0.0 PORT=9000 ./scripts/run.sh
PORT=9000 ./scripts/dev.sh
```

Open:

```text
http://127.0.0.1:8081/
http://127.0.0.1:8081/health
http://127.0.0.1:8081/echo?name=vega
http://127.0.0.1:8081/routes
```

## Dev

```bash
./scripts/dev.sh
```

The dev script rebuilds and restarts when files under `src/` or `CMakeLists.txt` change. It uses `entr` or `inotifywait` if installed, otherwise it falls back to polling.

## Notes

This is "basic C++", not a production HTTP stack:

- It supports simple HTTP GET requests.
- It closes each connection after one response.
- It does not implement chunked transfer, request bodies, TLS, keep-alive, or concurrent clients.
- RAII handles file descriptors, but protocol correctness is still on the code.

For a serious C++ backend, use a real HTTP library/framework such as Boost.Beast, Drogon, Pistache, oat++, Crow, or Proxygen depending on the level you want.
