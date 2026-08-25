local Router = require("src.http.router")
local response = require("src.http.response")

local app = {}

local function page()
  return [[
<!doctype html>
<html>
  <head>
    <meta charset="utf-8">
    <title>lua-webserver</title>
    <style>
      body { font: 16px/1.45 system-ui, sans-serif; margin: 40px; max-width: 760px; }
      code { background: #eee; padding: 2px 5px; border-radius: 4px; }
      li { margin: 8px 0; }
    </style>
  </head>
  <body>
    <h1>lua-webserver</h1>
    <p>A small LuaSocket web service with routes, JSON, and optional Postgres.</p>
    <ul>
      <li><a href="/health"><code>/health</code></a></li>
      <li><a href="/time"><code>/time</code></a></li>
      <li><a href="/echo?name=vega"><code>/echo?name=vega</code></a></li>
      <li><a href="/routes"><code>/routes</code></a></li>
      <li><a href="/db/health"><code>/db/health</code></a></li>
      <li><a href="/db/now"><code>/db/now</code></a></li>
    </ul>
  </body>
</html>
]]
end

function app.build_router()
  local router = Router.new()

  router:get("/", function()
    return response.html(200, page())
  end)

  router:get("/health", function(_, context)
    return response.json(200, {
      ok = true,
      runtime = _VERSION,
      db_configured = context.db.available,
    })
  end)

  router:get("/time", function()
    return response.json(200, {
      epoch = os.time(),
      utc = os.date("!%Y-%m-%dT%H:%M:%SZ"),
    })
  end)

  router:get("/echo", function(request)
    return response.json(200, {
      message = "hello, " .. (request.query.name or "somebody"),
      query = request.query,
    })
  end)

  router:get("/routes", function(_, context)
    return response.json(200, {
      routes = context.router:list(),
    })
  end)

  router:get("/db/health", function(_, context)
    if not context.db.available then
      return response.json(503, {
        ok = false,
        error = "DATABASE_URL is not configured",
      })
    end

    local rows, err = context.db:query("select 1 as ok")
    if not rows then
      return response.json(503, {
        ok = false,
        error = err,
      })
    end

    return response.json(200, {
      ok = rows[1].ok == "1",
    })
  end)

  router:get("/db/now", function(_, context)
    local rows, err = context.db:query("select now()::text as now")
    if not rows then
      return response.json(503, {
        error = err,
      })
    end

    return response.json(200, {
      now = rows[1].now,
    })
  end)

  return router
end

return app
