/*
This file is part of Veilgram,
an unofficial fork of FAgram Desktop.

For license and copyright information please follow this link:
https://github.com/fagramdesktop/fadesktop/blob/dev/LEGAL
*/
#pragma once

#include "base/basic_types.h"

#include <rpl/producer.h>
#include <QtCore/QJsonValue>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <vector>

class HistoryItem;

namespace Api {
struct MessageToSend;
} // namespace Api

namespace Ui {
class PopupMenu;
} // namespace Ui

namespace Veil::Plugins {

// Comes from the comments at the top of a plugin, so that nothing has to be
// executed before the user turns the plugin on.
struct Field {
	QString key;
	QString title;
	QJsonValue value;
};

struct Info {
	QString id;
	QString name;
	QString version;
	QString author;
	QString about;
	QString error;
	QStringList hosts;
	QStringList commands;
	std::vector<Field> fields;
	bool enabled = false;
};

void Start();
void Stop();
void Reload();

[[nodiscard]] QString Folder();
[[nodiscard]] std::vector<Info> List();
[[nodiscard]] rpl::producer<> Changes();

void SetEnabled(const QString &id, bool enabled);
void SetField(const QString &id, const QString &key, const QJsonValue &value);

// False if a plugin took the message and it should not be sent.
[[nodiscard]] bool FilterOutgoing(Api::MessageToSend &message);
void FillMessageMenu(not_null<Ui::PopupMenu*> menu, HistoryItem *item);

} // namespace Veil::Plugins
