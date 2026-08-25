local request = {}

local function url_decode(value)
  value = value:gsub("+", " ")
  return value:gsub("%%(%x%x)", function(hex)
    return string.char(tonumber(hex, 16))
  end)
end

local function parse_query(query)
  local params = {}
  if not query or query == "" then
    return params
  end

  for pair in query:gmatch("[^&]+") do
    local key, value = pair:match("^([^=]*)=?(.*)$")
    params[url_decode(key)] = url_decode(value)
  end

  return params
end

local function split_path(target)
  local path, query = target:match("^([^?]*)%??(.*)$")
  return path, parse_query(query)
end

function request.read(client)
  client:settimeout(2)

  local request_line = client:receive("*l")
  if not request_line then
    return nil
  end

  local method, target = request_line:match("^(%S+)%s+(%S+)%s+HTTP/%d%.%d$")
  if not method then
    return nil, "bad request line"
  end

  local headers = {}
  while true do
    local line = client:receive("*l")
    if not line or line == "" then
      break
    end

    local key, value = line:match("^([^:]+):%s*(.*)$")
    if key then
      headers[key:lower()] = value
    end
  end

  local path, query = split_path(target)
  return {
    method = method,
    target = target,
    path = path,
    query = query,
    headers = headers,
  }
end

return request
