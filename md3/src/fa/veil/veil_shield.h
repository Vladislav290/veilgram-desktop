/*
This file is part of Veilgram,
an unofficial fork of FAgram Desktop.

For license and copyright information please follow this link:
https://github.com/fagramdesktop/fadesktop/blob/dev/LEGAL
*/
#pragma once

#include "api/api_user_privacy.h"

#include <QtCore/QByteArray>
#include <QtCore/QString>

#include <vector>

class ChannelData;

namespace Main {
class Session;
} // namespace Main

// Closes what lookup bots collect: the phone number, the profile, membership
// and messages in public groups, the hidden data inside pictures.
namespace Veil::Shield {

struct Target {
	Api::UserPrivacy::Key key = Api::UserPrivacy::Key::PhoneNumber;
	Api::UserPrivacy::Option option = Api::UserPrivacy::Option::Nobody;
};

[[nodiscard]] const std::vector<Target> &Targets();

// Emits true while strangers can see more than the target allows.
[[nodiscard]] rpl::producer<bool> OpenValue(
	not_null<Main::Session*> session,
	Target target);

// Never makes a setting weaker and keeps the people the user has chosen.
void Close(not_null<Main::Session*> session, Target target);

[[nodiscard]] std::vector<not_null<ChannelData*>> PublicGroups(
	not_null<Main::Session*> session);
void EraseOwnMessages(not_null<ChannelData*> group, Fn<void(int)> done);

// Shows a toast and returns true if the number should not be sent.
[[nodiscard]] bool RefusesPhone();

// A JPEG or PNG without Exif, GPS, comments and embedded previews.
// Empty if there is nothing to remove or the format is not known.
[[nodiscard]] QByteArray WithoutMetadata(const QByteArray &image);
[[nodiscard]] QByteArray WithoutMetadata(
	const QString &path,
	const QByteArray &content);

} // namespace Veil::Shield
