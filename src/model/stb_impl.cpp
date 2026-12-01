/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 *
 * Compiles the stb_image implementation. Only JPEG and PNG (the formats used by
 * embedded cover art) are enabled, and file I/O is excluded since covers are
 * always decoded from memory.
 */

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO

#include "stb_image.h"
