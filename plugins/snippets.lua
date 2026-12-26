-- @name Заготовки
-- @version 1.0
-- @author Veilgram
-- @about Сохраняет частые ответы и вставляет их по короткому имени

local function all() return tg.get("list", {}) end

tg.command("save", "имя текст: запомнить заготовку", function(args)
  local name, text = args:match("^(%S+)%s+(.+)$")
  if not name then
    tg.toast("Нужно так: .save имя текст")
    return
  end
  local list = all()
  list[name] = text
  tg.set("list", list)
  tg.toast("Сохранено: " .. name)
end)

tg.command("s", "имя: отправить заготовку", function(args)
  local text = all()[args]
  if text then return text end
  tg.toast("Нет заготовки: " .. args)
end)

tg.command("forget", "имя: удалить заготовку", function(args)
  local list = all()
  list[args] = nil
  tg.set("list", list)
  tg.toast("Удалено: " .. args)
end)

tg.command("list", "показать имена заготовок", function()
  local names = {}
  for name in pairs(all()) do names[#names + 1] = name end
  table.sort(names)
  tg.toast(#names > 0 and table.concat(names, ", ") or "Заготовок пока нет")
end)

tg.menu("Сохранить как заготовку", function(msg)
  local list, number = all(), 1
  while list["t" .. number] do number = number + 1 end
  list["t" .. number] = msg.text
  tg.set("list", list)
  tg.toast("Отправить: .s t" .. number)
end, function(msg) return msg.text ~= "" end)
