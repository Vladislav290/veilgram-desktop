# Encrypted chats

Both sides open the chat menu, choose Encryption and enter the same phrase. After that the text of new messages is encrypted before it leaves the app. Telegram and people with other clients see a line that starts with `🔐veil1:`.

Compare the code shown in the same window. If the codes differ, the phrases do too.

## Format

    chat key    = scrypt(phrase, "veilgram-chat-v1:" + chat ids, N = 65536, r = 8, p = 1), 32 bytes
    salt        = 16 random bytes, new for each message
    message key = HMAC-SHA256(chat key, "key" + salt)
    nonce       = HMAC-SHA256(chat key, "nonce" + salt), first 12 bytes
    message     = "🔐veil1:" + base64(salt + AES-256-GCM(JSON) + tag)

The salt is also authenticated. The JSON holds the text, the formatting and the id of the author. The phrase is brought to Unicode NFKC first. The code is in [veil_crypt.cpp](../src/fa/veil/veil_crypt.cpp).

## What it does not do

- Files, voice messages and stickers are not encrypted. Files and voice messages are refused in such a chat, stickers are sent as usual.
- Telegram still knows who writes to whom, when and how much.
- There is no forward secrecy: whoever learns the phrase can read the old messages too. Change it from time to time and don't send it through Telegram.
- A short phrase can be guessed. The Make up button gives 120 random bits.
- Messages without encryption that come to such a chat are marked with 🔓.

Nobody has audited this code. Use Signal if your safety depends on it.

Keys are kept with the other local data, encrypted with the local passcode if there is one.