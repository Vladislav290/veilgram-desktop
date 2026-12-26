/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "base/basic_types.h"

#include <rpl/producer.h>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <vector>

class HistoryItem;
class PeerData;

namespace Api {
struct MessageToSend;
} // namespace Api

namespace Ui {
class PopupMenu;
} // namespace Ui

namespace Ui::Menu {
struct MenuCallback;
} // namespace Ui::Menu

namespace Window {
class SessionController;
} // namespace Window

// Plugins in the format of exteraGram: one Python file named *.plugin.
// They run in a separate process, modules/python, see host/host.py.
namespace Veil::Plugins {

struct Info {
	QString id;
	QString name;
	QString version;
	QString author;
	QString about;
	QString error;
	QString androidOnly; // The Java import that can't work here.
	QStringList requirements;
	bool enabled = false;
	bool hasSettings = false;
};

void Start();
void Stop();
void Reload();

[[nodiscard]] QString Folder();
[[nodiscard]] std::vector<Info> List();
[[nodiscard]] rpl::producer<> Changes();
void SetEnabled(const QString &id, bool enabled);

// Asks the user, copies the file to the folder and turns the plugin on.
void Install(
	not_null<Window::SessionController*> controller,
	const QByteArray &code);
void ShowSettings(
	not_null<Window::SessionController*> controller,
	const QString &id,
	std::vector<int> path = {});

// False if a plugin took the message and it should not be sent.
[[nodiscard]] bool FilterOutgoing(Api::MessageToSend &message);

// Names of requests are the ones from exteraGram: TL_messages_setTyping,
// TL_messages_readHistory, TL_account_updateStatus (true means offline).
[[nodiscard]] bool Cancels(const QString &request);

void FillMessageMenu(not_null<Ui::PopupMenu*> menu, HistoryItem *item);
void FillChatMenu(
	const Ui::Menu::MenuCallback &addAction,
	not_null<PeerData*> peer);

struct DrawerItem {
	QString text;
	Fn<void()> clicked;
};
[[nodiscard]] std::vector<DrawerItem> DrawerItems();

} // namespace Veil::Plugins