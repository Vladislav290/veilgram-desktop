-- @name Типограф
-- @version 1.0
-- @author Veilgram
-- @about Правит кавычки, тире и лишние пробелы перед отправкой
-- @toggle quotes true Кавычки «ёлочки»
-- @toggle dashes true Длинное тире вместо дефиса между словами
-- @toggle spaces true Убирать лишние пробелы

local function quotes(text)
  local open = true
  return (text:gsub('"', function()
    local mark = open and "«" or "»"
    open = not open
    return mark
  end))
end

tg.on("send", function(msg)
  local text = msg.text
  -- Код и ссылки не трогаем.
  if text:find("`", 1, true) or text:find("://", 1, true) then return end

  if tg.setting("quotes") then
    local _, count = text:gsub('"', "")
    if count > 0 and count % 2 == 0 then text = quotes(text) end
  end
  if tg.setting("dashes") then
    text = text:gsub("(%S) %-%-? (%S)", "%1 — %2")
  end
  if tg.setting("spaces") then
    text = text:gsub("[ \t]+", " "):gsub(" ([,.!?;:])", "%1")
  end
  return text
end)
