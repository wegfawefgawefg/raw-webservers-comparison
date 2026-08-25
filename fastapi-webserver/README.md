# FastAPI Webserver

Vanilla FastAPI comparison server for the Lua/C++ webserver toy benchmarks.

## Run

```bash
uv sync
PORT=8083 ./scripts/run.sh
```

Routes:

```text
/
/health
/time
/echo?name=vega
/routes
```
