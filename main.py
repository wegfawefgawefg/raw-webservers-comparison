from __future__ import annotations

from datetime import UTC, datetime
import os
import time

from fastapi import FastAPI, Request
from fastapi.responses import HTMLResponse

app = FastAPI()


@app.get("/", response_class=HTMLResponse)
def index() -> str:
    return """<!doctype html>
<html>
  <head>
    <meta charset="utf-8">
    <title>fastapi-webserver</title>
  </head>
  <body>
    <h1>fastapi-webserver</h1>
    <ul>
      <li><a href="/health">/health</a></li>
      <li><a href="/time">/time</a></li>
      <li><a href="/echo?name=vega">/echo?name=vega</a></li>
      <li><a href="/routes">/routes</a></li>
    </ul>
  </body>
</html>
"""


@app.get("/health")
def health() -> dict[str, object]:
    return {"language": "Python", "framework": "FastAPI", "ok": True}


@app.get("/time")
def current_time() -> dict[str, object]:
    return {
        "epoch": int(time.time()),
        "utc": datetime.now(UTC).strftime("%Y-%m-%dT%H:%M:%SZ"),
    }


@app.get("/echo")
def echo(name: str = "somebody") -> dict[str, str]:
    return {"message": f"hello, {name}"}


@app.get("/routes")
def routes(request: Request) -> dict[str, list[str]]:
    route_names = []
    for route in request.app.routes:
        methods = getattr(route, "methods", None)
        path = getattr(route, "path", None)
        if methods and path:
            for method in sorted(methods):
                if method in {"GET", "POST", "PUT", "PATCH", "DELETE"}:
                    route_names.append(f"{method} {path}")
    return {"routes": sorted(route_names)}


if __name__ == "__main__":
    import uvicorn

    uvicorn.run(
        "main:app",
        host=os.getenv("HOST", "127.0.0.1"),
        port=int(os.getenv("PORT", "8080")),
        log_level="warning",
    )
