// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// Stands in for the Arduino core's WString.h, which Print.h includes. Only the
// F() macro is provided: MinShell does not use the String class, so String is
// declared but not defined (using it fails to compile or link).
#ifndef MINSHELL_NATIVE_WSTRING_H
#define MINSHELL_NATIVE_WSTRING_H

#include "avr/pgmspace.h"

class __FlashStringHelper;
#define F(string_literal) (reinterpret_cast<const __FlashStringHelper *>(PSTR(string_literal)))

class String;

#endif // MINSHELL_NATIVE_WSTRING_H
