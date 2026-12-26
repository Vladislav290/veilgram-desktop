# Плагины Veilgram

Плагин это один файл `имя.lua` (Lua 5.4, UTF-8) в папке плагинов. Имя файла: латиница, цифры, `-` и `_`.

Папка: Настройки > Настройки Veilgram > Плагины > «Открыть папку плагинов». Положил файл, нажал «Перечитать», включил переключатель. Новый плагин всегда выключен.

## Шапка

Читается без запуска кода, до первой строки, которая не комментарий.

```lua
-- @name Название
-- @version 1.0
-- @author Кто сделал
-- @about Одна строка о том, что делает
-- @toggle key true Переключатель в настройках
-- @text key Поле с текстом = значение по умолчанию
-- @host api.example.com
```

`@host` нужен для каждого сервера, куда плагин ходит. При включении клиент покажет список и спросит разрешение.

## События

```lua
tg.on("start", function() end)         -- плагин запущен
tg.on("message", function(msg) end)    -- новое сообщение, своё или чужое
tg.on("send", function(msg) end)       -- перед отправкой текста
```

В `send` верни строку, чтобы отправить её вместо исходной, `false`, чтобы не отправлять, или ничего, чтобы оставить как есть. Новая строка уходит без форматирования.

## Команды и меню

```lua
tg.command("имя", "описание", function(args, msg) end)  -- набрал ".имя что-то"
tg.menu("Пункт", function(msg) end, function(msg) return true end)
```

Сама команда не отправляется. Если функция вернула строку, отправится эта строка. Третий аргумент `tg.menu` решает, показывать ли пункт в меню сообщения.

## Сообщение

`id`, `chat_id`, `chat_title`, `chat_type` (`user`, `bot`, `group`, `channel`), `sender_id`, `sender_name`, `sender_type`, `text`, `date`, `reply_to_id`, `out`, `media`, `service`.

В `send` и командах есть только `text`, `chat_id`, `chat_title`, `chat_type`, `reply_to_id`.

```lua
msg:reply("текст")
msg:delete()        -- своё, у всех; msg:delete(true) только у себя
msg:copy()
```

## Действия

| Вызов | Что делает |
|---|---|
| `tg.send(chat, text, reply_to)` | отправить; `chat` это id, чат или сообщение |
| `tg.toast(text)` | показать уведомление внизу окна |
| `tg.copy(text)` | в буфер обмена |
| `tg.open(url)` | открыть ссылку, блокировка чужих ссылок действует |
| `tg.open_chat(chat)` | открыть чат |
| `tg.me()`, `tg.chat(chat)`, `tg.current()` | `id`, `title`, `username`, `type`, `self` |
| `tg.time()` | время в секундах |
| `tg.log(text)`, `print(...)` | в лог клиента |

`tg.send` и `tg.http` при ошибке возвращают `nil` и текст ошибки.

## Хранилище, настройки, таймеры

```lua
tg.set("key", value)          -- строка, число, флаг или таблица; nil удаляет
tg.get("key", default)
tg.setting("key")             -- значение из @toggle или @text

local id = tg.after(5, function() end)   -- через 5 секунд
local id = tg.every(60, function() end)  -- каждую минуту
tg.cancel(id)
```

## Сеть

```lua
local ok, problem = tg.http({
  url = "https://api.example.com/v1",
  method = "POST",
  headers = { Authorization = "..." },
  json = { text = "привет" },     -- или body = "..."
}, function(r)
  if r.ok then local data = tg.json.decode(r.body) end
end)
```

Только `https` и только серверы из `@host`. Перенаправления не выполняются, cookies нет. Сервер увидит IP.

## Ограничения

- нет `io`, `os`, `require`, `load`: к файлам и программам доступа нет
- один вызов до 0,3 секунды, запуск до 2 секунд
- 32 МБ памяти, файл до 512 КБ, ответ сервера до 1 МБ
- до 20 сообщений в минуту, до 100 таймеров
- удалять можно только свои сообщения
- после 10 ошибок плагин останавливается, текст ошибки виден в настройках

Каждый плагин живёт отдельно и других не видит.

## Пример

```lua
-- @name Эхо
-- @about Команда .echo показывает текст внизу окна

tg.command("echo", "текст: показать его", function(args)
  tg.toast(args)
end)
```

Готовые примеры рядом: `typograf.lua`, `away.lua`, `snippets.lua`, `remind.lua`.
