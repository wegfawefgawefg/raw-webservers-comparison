package.path = "./?.lua;./?/init.lua;./src/?.lua;" .. package.path

local socket = require("socket")
local app = require("src.app")
local Database = require("src.db")
local request_reader = require("src.http.request")
local response = require("src.http.response")

local function serve_client(client, router, context)
  local request, err = request_reader.read(client)
  if not request then
    client:send(response.json(400, {
      error = "bad_request",
      detail = err or "empty request",
    }))
    return
  end

  if request.method ~= "GET" then
    client:send(response.json(405, {
      error = "method_not_allowed",
      method = request.method,
    }))
    return
  end

  client:send(router:dispatch(request, context))
end

local function main()
  local host = os.getenv("HOST") or "127.0.0.1"
  local port = tonumber(os.getenv("PORT")) or 8080
  local router = app.build_router()
  local db = Database.new()
  local context = {
    router = router,
    db = db,
  }

  local server, bind_err = socket.bind(host, port)
  if not server then
    io.stderr:write(string.format("error: could not listen on %s:%d: %s\n", host, port, bind_err))
    io.stderr:write("hint: set PORT=9000 or run scripts/dev.sh to auto-pick a free port\n")
    os.exit(1)
  end

  server:settimeout(0.2)

  print(string.format("lua-webserver listening on http://%s:%d", host, port))
  print("press Ctrl-C to stop")

  while true do
    local client = server:accept()
    if client then
      serve_client(client, router, context)
      client:close()
    end
  end
end

main()
