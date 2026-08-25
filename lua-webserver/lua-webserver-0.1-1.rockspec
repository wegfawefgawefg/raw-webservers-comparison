package = "lua-webserver"
version = "0.1-1"

source = {
  url = ".",
}

description = {
  summary = "Tiny LuaSocket web service with optional Postgres",
  license = "MIT",
}

dependencies = {
  "lua >= 5.1",
  "luasocket >= 3.1.0",
  "luasql-postgres >= 2.8.0",
}

build = {
  type = "builtin",
  modules = {
    ["src.app"] = "src/app.lua",
    ["src.db"] = "src/db.lua",
    ["src.http.json"] = "src/http/json.lua",
    ["src.http.request"] = "src/http/request.lua",
    ["src.http.response"] = "src/http/response.lua",
    ["src.http.router"] = "src/http/router.lua",
  },
}
