local json = require("src.http.json")

local response = {}

local reasons = {
  [200] = "OK",
  [201] = "Created",
  [400] = "Bad Request",
  [404] = "Not Found",
  [405] = "Method Not Allowed",
  [500] = "Internal Server Error",
  [503] = "Service Unavailable",
}

local function build(status, content_type, body, headers)
  headers = headers or {}
  body = body or ""

  local lines = {
    string.format("HTTP/1.1 %d %s", status, reasons[status] or "OK"),
    "Server: lua-webserver",
    "Connection: close",
    "Content-Type: " .. content_type,
    "Content-Length: " .. #body,
  }

  for key, value in pairs(headers) do
    lines[#lines + 1] = key .. ": " .. value
  end

  lines[#lines + 1] = ""
  lines[#lines + 1] = body
  return table.concat(lines, "\r\n")
end

function response.text(status, body, headers)
  return build(status, "text/plain; charset=utf-8", body, headers)
end

function response.html(status, body, headers)
  return build(status, "text/html; charset=utf-8", body, headers)
end

function response.json(status, body, headers)
  return build(status, "application/json", json.encode(body), headers)
end

return response
