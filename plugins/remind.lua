-- @name Напоминания
-- @version 1.0
-- @author Veilgram
-- @about Напоминает через нужное время и присылает текст в Избранное
-- @toggle saved true Присылать в Избранное

local UNITS = { s = 1, m = 60, h = 3600, d = 86400, ["с"] = 1, ["м"] = 60, ["ч"] = 3600, ["д"] = 86400 }
local list = {}

local function save() tg.set("list", list) end

local function check()
  local now, left = tg.time(), {}
  for _, entry in ipairs(list) do
    if entry.at <= now then
      tg.toast("Напоминание: " .. entry.text)
      if tg.setting("saved") then tg.send(tg.me(), "Напоминание: " .. entry.text) end
    else
      left[#left + 1] = entry
    end
  end
  if #left ~= #list then
    list = left
    save()
  end
end

local function add(args)
  local count, unit, text = args:match("^(%d+)%s*([^%s%d]+)%s+(.+)$")
  local seconds = count and UNITS[unit] and tonumber(count) * UNITS[unit]
  if not seconds then
    tg.toast("Нужно так: .remind 10m текст (s, m, h, d)")
    return
  end
  list[#list + 1] = { at = tg.time() + seconds, text = text }
  save()
  tg.toast("Напомню через " .. count .. unit)
end

tg.command("remind", "10m текст: напомнить через время", add)

tg.menu("Напомнить через час", function(msg)
  add("1h " .. (msg.text ~= "" and msg.text or "сообщение от " .. msg.sender_name))
end)

tg.on("start", function()
  list = tg.get("list", {})
  check()
  tg.every(5, check)
end)
