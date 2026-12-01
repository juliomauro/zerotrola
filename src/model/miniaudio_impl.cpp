/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 *
 * Single translation unit that compiles the miniaudio implementation.
 * Everything else includes "miniaudio.h" for declarations only.
 */

#define MINIAUDIO_IMPLEMENTATION

// Trim the parts Zerotrola does not use to keep the build lean. We only ever
// decode and play back local files, so encoding and device capture stay off.
#define MA_NO_ENCODING

#include "miniaudio.h"
