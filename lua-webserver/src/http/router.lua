local response = require("src.http.response")

local Router = {}
Router.__index = Router

function Router.new()
  return setmetatable({ routes = {} }, Router)
end

function Router:add(method, path, handler)
  self.routes[method .. " " .. path] = handler
end

function Router:get(path, handler)
  self:add("GET", path, handler)
end

function Router:dispatch(request, context)
  local handler = self.routes[request.method .. " " .. request.path]
  if not handler then
    return response.json(404, {
      error = "not_found",
      path = request.path,
    })
  end

  local ok, result = pcall(handler, request, context)
  if ok then
    return result
  end

  return response.json(500, {
    error = "internal_error",
    detail = tostring(result),
  })
end

function Router:list()
  local routes = {}
  for key in pairs(self.routes) do
    routes[#routes + 1] = key
  end
  table.sort(routes)
  return routes
end

return Router
