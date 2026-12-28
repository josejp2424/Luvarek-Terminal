// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QByteArray>
#include <QHash>
#include <QImage>
#include <QSize>

namespace Konsole {
using GraphicParams = QHash<QByteArray,QByteArray>;
constexpr int MaxGraphicBytes = 16*1024*1024;
constexpr int MaxGraphicPixels = 4*1024*1024;
constexpr int MaxGraphicDimension = 4096;
QImage decodeSixel(const QByteArray& payload);
QImage decodeKitty(const GraphicParams& params,const QByteArray& encoded);
}
