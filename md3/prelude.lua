-- The Lua side of the plugin API. It is compiled into the app.
-- The host table has the functions written in C++, see veil_plugins.cpp.
local host = ...
local setmetatable, tostring, type, error = setmetatable, tostring, type, error

local tg = {}
local events = { message = {}, send = {}, start = {} }
local commands, menu, timers, requests = {}, {}, {}, {}

local function text(value)
  if value == nil then return "" end
  return tostring(value)
end

local function need(value, kind, what)
  if type(value) ~= kind then
    error(what .. ": expected " .. kind .. ", got " .. type(value), 3)
  end
  return value
end

local function chatId(chat)
  if type(chat) == "table" then chat = chat.chat_id or chat.id end
  if math.type(chat) ~= "integer" then
    error("chat: expected an id, a chat or a message", 3)
  end
  return chat
end

local Message = {}
Message.__index = Message

function Message:reply(value)
  return host.send(self.chat_id, text(value), self.id)
end

function Message:delete(only_for_me)
  return host.delete(self.chat_id, self.id, not only_for_me)
end

function Message:copy()
  host.copy(self.text)
end

local function message(raw)
  return setmetatable(raw, Message)
end

-- Events, commands and menu items.

function tg.on(event, handler)
  local list = events[event]
  if not list then error("unknown event: " .. text(event), 2) end
  list[#list + 1] = need(handler, "function", "tg.on")
end

function tg.command(name, about, handler)
  if type(about) == "function" then about, handler = "", about end
  name = text(name):lower()
  if not name:find("^%S+$") then error("bad command name", 2) end
  commands[name] = {
    about = text(about),
    run = need(handler, "function", "tg.command"),
  }
end

function tg.menu(title, handler, filter)
  menu[#menu + 1] = {
    title = text(title),
    run = need(handler, "function", "tg.menu"),
    filter = filter,
  }
end

-- Actions.

function tg.send(chat, value, reply_to)
  return host.send(chatId(chat), text(value), reply_to)
end

function tg.toast(value) host.toast(text(value)) end
function tg.copy(value) host.copy(text(value)) end
function tg.log(value) host.log(text(value)) end
function tg.open(url) host.open(text(url)) end
function tg.open_chat(chat) return host.open_chat(chatId(chat)) end

function tg.me() return host.me() end
function tg.chat(chat) return host.chat(chatId(chat)) end
function tg.current() return host.current() end
function tg.time() return host.time() end

-- Storage. Values are kept between launches.

function tg.get(key, default)
  local value = host.store_get(text(key))
  if value == nil then return default end
  return value
end

function tg.set(key, value) host.store_set(text(key), value) end
function tg.setting(key) return host.setting(text(key)) end

-- Timers, in seconds.

local function timer(seconds, handler, again)
  need(seconds, "number", "timer")
  local id = host.timer(seconds, again)
  timers[id] = { run = need(handler, "function", "timer"), again = again }
  return id
end

function tg.after(seconds, handler) return timer(seconds, handler, false) end
function tg.every(seconds, handler) return timer(seconds, handler, true) end

function tg.cancel(id)
  if timers[id] then
    timers[id] = nil
    host.cancel(id)
  end
end

-- Network. Only https and only the hosts listed in the plugin header.

tg.json = { encode = host.json_encode, decode = host.json_decode }

function tg.http(request, handler)
  if type(request) == "string" then request = { url = request } end
  need(request, "table", "tg.http")
  need(handler, "function", "tg.http")
  local body, headers = request.body, {}
  for name, value in pairs(request.headers or {}) do
    headers[text(name)] = text(value)
  end
  if request.json ~= nil then
    body = host.json_encode(request.json)
    headers["Content-Type"] = headers["Content-Type"] or "application/json"
  end
  local method = request.method or (body and "POST" or "GET")
  local id, problem = host.http(text(request.url), text(method), text(body), headers)
  if not id then return nil, problem end
  requests[id] = handler
  return true
end

print = function(...)
  local parts = table.pack(...)
  for i = 1, parts.n do parts[i] = tostring(parts[i]) end
  host.log(table.concat(parts, "\t"))
end

-- What the app calls.

local api = {}

function api.start()
  for i = 1, #events.start do events.start[i]() end
end

function api.message(raw)
  message(raw)
  for i = 1, #events.message do events.message[i](raw) end
end

-- true: send as is, false: do not send, string: send this instead.
function api.send(raw)
  local was = raw.text
  local name, args = was:match("^%.(%S+)%s*(.-)%s*$")
  local command = name and commands[name:lower()]
  if command then
    local result = command.run(args, raw)
    if type(result) == "string" and result ~= "" then return result end
    return false
  end
  for i = 1, #events.send do
    local result = events.send[i](raw)
    if result == false then return false end
    if type(result) == "string" then raw.text = result end
  end
  if raw.text == was then return true end
  return raw.text
end

function api.menu(raw)
  message(raw)
  local titles = {}
  for i = 1, #menu do
    local shown = not menu[i].filter or menu[i].filter(raw)
    titles[i] = shown and menu[i].title or false
  end
  return titles
end

function api.menu_run(index, raw)
  local item = menu[index]
  if item then item.run(message(raw)) end
end

function api.commands()
  local list = {}
  for name, command in pairs(commands) do
    list[#list + 1] = "." .. name
      .. (command.about ~= "" and (" - " .. command.about) or "")
  end
  table.sort(list)
  return list
end

function api.timer(id)
  local entry = timers[id]
  if not entry then return end
  if not entry.again then timers[id] = nil end
  entry.run()
end

function api.http(id, status, body, problem)
  local handler = requests[id]
  requests[id] = nil
  if not handler then return end
  handler({ ok = status >= 200 and status < 300, status = status, body = body, error = problem })
end

return tg, api
