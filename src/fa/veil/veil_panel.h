/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "ui/wrap/vertical_blocks.h"

#include <rpl/producer.h>
#include <QtCore/QString>

class UserData;

namespace Main {
class Session;
} // namespace Main

namespace Ui {
class VerticalLayout;
} // namespace Ui

// Things that only the owner of this computer sees in their own profile.
// Nothing here is sent anywhere and other people see the profile as it is.
namespace Veil::Panel {

struct Item {
	int design = 0;
	int number = 0;
};

[[nodiscard]] bool Allowed(not_null<Main::Session*> session);

[[nodiscard]] QString Phone(not_null<UserData*> user, const QString &real);
[[nodiscard]] rpl::producer<> PhoneChanges();

[[nodiscard]] int DesignsCount();
[[nodiscard]] QString DesignName(int design);
[[nodiscard]] std::vector<Item> Items();
void SetItem(int design, std::optional<int> number);

[[nodiscard]] Ui::VerticalBlocks::Part MakeProfileCard(
	not_null<UserData*> user,
	not_null<Ui::VerticalLayout*> parent);

} // namespace Veil::Panel
