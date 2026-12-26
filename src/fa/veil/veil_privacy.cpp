/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#include "fa/veil/veil_privacy.h"

#include "fa_lang_auto.h"
#include "fa/settings/fa_settings.h"

#include <QtCore/QEvent>
#include <QtCore/QRegularExpression>
#include <QtGui/QGuiApplication>
#include <QtGui/QWindow>

#include <windows.h>

namespace Veil {
namespace {

[[nodiscard]] FASettings::FASettings &Options() {
	return FASettings::FASettings::getInstance();
}

void Guard(not_null<QWindow*> window) {
	if (!window->handle()) {
		return;
	}
	constexpr auto kExcludeFromCapture = DWORD(0x11); // Windows 10 2004.
	const auto handle = reinterpret_cast<HWND>(window->winId());
	if (!Options().hideFromCapture()) {
		SetWindowDisplayAffinity(handle, WDA_NONE);
	} else if (!SetWindowDisplayAffinity(handle, kExcludeFromCapture)) {
		// Older systems show a black rectangle instead.
		SetWindowDisplayAffinity(handle, WDA_MONITOR);
	}
}

class CaptureFilter final : public QObject {
public:
	using QObject::QObject;

protected:
	bool eventFilter(QObject *object, QEvent *event) override {
		if (event->type() == QEvent::Expose
			&& object->isWindowType()
			&& Options().hideFromCapture()) {
			const auto window = static_cast<QWindow*>(object);
			if (window->isExposed()) {
				Guard(window);
			}
		}
		return false;
	}

};

// Plain words are looked for in any case, /between slashes/ is a regular
// expression.
[[nodiscard]] std::vector<QRegularExpression> ParseWords(const QString &list) {
	auto result = std::vector<QRegularExpression>();
	for (const auto &part : list.split(',', Qt::SkipEmptyParts)) {
		const auto word = part.trimmed();
		if (word.isEmpty()) {
			continue;
		}
		const auto pattern = (word.size() > 2)
			&& word.startsWith('/')
			&& word.endsWith('/');
		auto expression = QRegularExpression(
			(pattern
				? word.mid(1, word.size() - 2)
				: QRegularExpression::escape(word)),
			(QRegularExpression::CaseInsensitiveOption
				| QRegularExpression::UseUnicodePropertiesOption));
		if (expression.isValid()) {
			result.push_back(std::move(expression));
		}
	}
	return result;
}

[[nodiscard]] bool HasMutedWords(const QString &text) {
	static auto Source = QString();
	static auto Words = std::vector<QRegularExpression>();
	const auto now = Options().mutedWords();
	if (Source != now) {
		Source = now;
		Words = ParseWords(now);
	}
	return ranges::any_of(Words, [&](const QRegularExpression &word) {
		return word.match(text).hasMatch();
	});
}

} // namespace

void StartCaptureGuard(rpl::lifetime &lifetime) {
	const auto filter = lifetime.make_state<CaptureFilter>();
	qApp->installEventFilter(filter);

	Options().hideFromCaptureValue(
	) | rpl::skip(1) | rpl::on_next([](bool) {
		for (const auto window : QGuiApplication::allWindows()) {
			Guard(window);
		}
	}, lifetime);
}

TextWithEntities CoverMutedWords(TextWithEntities text) {
	if (text.text.isEmpty() || !HasMutedWords(text.text)) {
		return text;
	}
	const auto label = fatr::veil_words_label(fatr::now) + '\n';
	const auto length = int(text.text.size());
	for (auto &entity : text.entities) {
		entity.shiftRight(int(label.size()));
	}
	text.entities.insert(
		text.entities.begin(),
		EntityInText(EntityType::Spoiler, int(label.size()), length));
	text.entities.insert(
		text.entities.begin(),
		EntityInText(EntityType::Italic, 0, int(label.size()) - 1));
	text.text = label + text.text;
	return text;
}

} // namespace Veil
