# Raw Webserver Comparison

Small webservers implementing the same basic routes in three different stacks:

- `cpp-webserver/`: C++20 with POSIX sockets and no HTTP framework.
- `lua-webserver/`: Lua 5.4 with LuaSocket and an optional PostgreSQL adapter.
- `fastapi-webserver/`: Python with FastAPI as a concise framework baseline.

All three expose `/`, `/health`, `/time`, `/echo?name=vega`, and `/routes`.
They are learning and benchmarking implementations, not production HTTP
servers. The C++ and Lua versions deliberately expose lower-level networking
and protocol machinery; FastAPI shows the equivalent application surface on a
mainstream framework.

Each subdirectory retains its original Git history and has its own setup and
run instructions:

- [C++ instructions](cpp-webserver/README.md)
- [Lua instructions](lua-webserver/README.md)
- [FastAPI instructions](fastapi-webserver/README.md)

Run each server on a different port when comparing them. Their helper scripts
accept a `PORT` environment variable.
