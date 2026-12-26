-- @name Автоответчик
-- @version 1.0
-- @author Veilgram
-- @about Отвечает в личке, пока ты отошёл. Каждому не чаще раза в час
-- @text reply Текст ответа = Сейчас не у компьютера, отвечу позже

local HOUR = 3600
local answered = {}

tg.command("away", "включить или выключить автоответчик", function(args)
  if args == "off" or (args == "" and tg.get("away")) then
    tg.set("away", nil)
    answered = {}
    tg.toast("Автоответчик выключен")
    return
  end
  tg.set("away", args ~= "" and args or tg.setting("reply"))
  answered = {}
  tg.toast("Автоответчик включён")
end)

tg.on("message", function(msg)
  local reply = tg.get("away")
  if not reply or msg.out or msg.service or msg.chat_type ~= "user" then return end

  local now = tg.time()
  if now - (answered[msg.chat_id] or 0) < HOUR then return end
  answered[msg.chat_id] = now
  msg:reply(reply)
end)
