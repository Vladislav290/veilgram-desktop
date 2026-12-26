# Plugins

A plugin is one Python file in the format of [exteraGram](https://plugins.exteragram.app/docs). Open a `.plugin` file in a chat to install it, or use Settings > Veilgram Preferences > Plugins.

Plugins run in a separate process with Python 3.14 from `modules/python`. If one of them hangs, that process is restarted without it and the app keeps working.

**There is no sandbox.** A plugin can read messages, send them and open files, like any other program. Install only what you trust.

## Works

- Metadata, settings (`Header`, `Divider`, `Switch`, `Selector`, `Input`, `EditText`, `Text` with sub-pages)
- `on_send_message_hook`
- `on_update_hook` and `on_updates_hook` for new messages
- `pre_request_hook` for `TL_messages_setTyping`, `TL_messages_readHistory` and `TL_account_updateStatus`
- Menu items: message, chat, profile, drawer
- `client_utils`: `send_text`, `send_photo`, `send_document`, `send_video`, `send_audio`, `send_message`, `edit_message` (text), `run_on_queue`, `get_user_config`
- `android_utils`, `ui.bulletin`, `ui.alert`, `markdown_utils`, `file_utils`
- `__requirements__`: pure Python packages and wheels for Windows, from pypi.org
- `requests`, `bs4` and `socks` are already there

## Doesn't work

Anything that needs Java: `org.telegram.ui`, `android.*`, Xposed hooks, `hook_utils`, custom views, raw `TLRPC` requests. The app warns about such imports before installing.

A plugin can send 20 messages a minute.

With Tor on, plugins get its address in `HTTPS_PROXY`. `requests` uses it, a plugin that opens sockets by itself doesn't.

## Tests

    python tests/test_host.py