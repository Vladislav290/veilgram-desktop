# Assistant

Settings > Veilgram Preferences > Assistant: choose a service, paste your API key, load the list of models and pick one that supports function calls. Then open it from the side menu or from the menu of a chat.

It can find chats, read and search messages, send, edit and delete them, mark a chat as read and open it. Sending, editing, deleting and marking as read always show a window with exactly what is going to happen, nothing is done until you press Allow.

- The messages it reads are sent to the service you have chosen. With Ollama they stay on your computer.
- [Encrypted chats](ENCRYPTION.md) are closed for it.
- It can delete only the messages it has read in the same conversation.
- With Tor on, requests go through Tor. Some services refuse such connections.
- The key is stored with the local data of the account, encrypted with the local passcode if there is one.

The address has to start with https, plain http works only for localhost.
