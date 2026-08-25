# Lua Webserver

A small LuaSocket web service experiment. This is not what most mainstream web shops use, but Lua server-side work is real in places like OpenResty/Nginx Lua, Kong plugins, Tarantool, game/backend glue, and embedded services.

This repo keeps it plain Lua so the moving parts are visible:

- `main.lua` has `main()` and starts the accept loop.
- `src/http/router.lua` is a tiny method/path router.
- `src/http/request.lua` parses basic HTTP GET requests.
- `src/http/response.lua` builds text, HTML, and JSON responses.
- `src/db.lua` is an optional LuaSQL Postgres connection pool.

## Install

```bash
luarocks --lua-version=5.4 --local install luasocket
luarocks --lua-version=5.4 --local install luasql-postgres PGSQL_INCDIR=/usr/include/postgresql
```

Then load the local LuaRocks paths in your shell:

```bash
eval "$(luarocks --lua-version=5.4 path)"
```

## Run

```bash
lua main.lua
```

Or use the scripts, which load LuaRocks paths and pick a free port starting at `8080`:

```bash
./scripts/run.sh
./scripts/dev.sh
```

Useful knobs:

```bash
HOST=0.0.0.0 PORT=9000 lua main.lua
PORT=9000 ./scripts/dev.sh
```

Open:

```text
http://127.0.0.1:8080/
http://127.0.0.1:8080/health
http://127.0.0.1:8080/echo?name=vega
http://127.0.0.1:8080/routes
```

## Postgres

Set `DATABASE_URL` to enable the DB routes:

```bash
DATABASE_URL='postgres://user:password@127.0.0.1:5432/mydb' lua main.lua
```

Then hit:

```text
http://127.0.0.1:8080/db/health
http://127.0.0.1:8080/db/now
```

The pool is intentionally simple: it checks out a LuaSQL connection for each query, returns it to an in-memory pool, and caps idle connections with `DB_POOL_SIZE`.

This is the shape of raw Lua Postgres code:

```lua
local rows, err = db:query("select now()::text as now")
if not rows then
  return response.json(503, { error = err })
end

return response.json(200, { now = rows[1].now })
```

For a serious production Lua web app, OpenResty plus `lua-resty-postgres` or a framework around OpenResty is usually the more normal route. This repo is deliberately tiny so you can poke all the pieces.
