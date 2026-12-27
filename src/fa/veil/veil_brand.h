/*
This file is part of Veilgram,
an unofficial Telegram client.

For license and copyright information please follow this link:
https://github.com/Vladislav290/veilgram-desktop/blob/main/LEGAL
*/
#pragma once

#include "base/basic_types.h"

#include <QtCore/QRectF>
#include <QtGui/QImage>

class QPainter;

namespace Veil {

// The logo: a circle for avatars or a rounded square.
void PaintLogo(QPainter &p, const QRectF &rect, bool round);

// Black dots of a QR code on white become violet. They stay dark enough
// for every scanner.
[[nodiscard]] QImage ColorizeQr(QImage image);
void PaintQrCard(QPainter &p, const QRect &rect);

// The badge of the owner or of an administrator.
[[nodiscard]] QSize BadgeSize(bool owner);
void PaintBadge(QPainter &p, const QRectF &rect, bool owner);

// Replaces the drawings of the icons with our own ones. Call once, after
// the styles start and before the first widget.
void ApplyIcons();

} // namespace Veil
