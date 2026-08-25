local ok, luasql = pcall(require, "luasql.postgres")

local Database = {}
Database.__index = Database

local function parse_database_url(url)
  if not url or url == "" then
    return nil
  end

  local user, password, host, port, database =
    url:match("^postgres://([^:]+):([^@]+)@([^:/]+):?(%d*)/(.+)$")

  return {
    database = database,
    user = user,
    password = password,
    host = host,
    port = port ~= "" and tonumber(port) or 5432,
  }
end

function Database.new(config)
  config = config or parse_database_url(os.getenv("DATABASE_URL")) or {}

  return setmetatable({
    available = ok and config.database ~= nil,
    config = config,
    env = nil,
    pool = {},
    max_connections = tonumber(os.getenv("DB_POOL_SIZE")) or 4,
  }, Database)
end

function Database:connect()
  if not self.available then
    return nil, "DATABASE_URL is not set or luasql.postgres is unavailable"
  end

  self.env = self.env or luasql.postgres()
  return self.env:connect(
    self.config.database,
    self.config.user,
    self.config.password,
    self.config.host,
    self.config.port
  )
end

function Database:checkout()
  local conn = table.remove(self.pool)
  if conn then
    return conn
  end

  return self:connect()
end

function Database:release(conn)
  if not conn then
    return
  end

  if #self.pool < self.max_connections then
    self.pool[#self.pool + 1] = conn
  else
    conn:close()
  end
end

function Database:query(sql)
  local conn, err = self:checkout()
  if not conn then
    return nil, err
  end

  local cursor, query_err = conn:execute(sql)
  if not cursor then
    self:release(conn)
    return nil, query_err
  end

  if type(cursor) == "number" then
    self:release(conn)
    return { affected = cursor }
  end

  local rows = {}
  while true do
    local row = cursor:fetch({}, "a")
    if not row then
      break
    end
    rows[#rows + 1] = row
  end

  cursor:close()
  self:release(conn)
  return rows
end

function Database:close()
  for _, conn in ipairs(self.pool) do
    conn:close()
  end
  self.pool = {}

  if self.env then
    self.env:close()
    self.env = nil
  end
end

return Database
