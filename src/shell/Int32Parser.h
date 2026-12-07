// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
#ifndef MINSHELL_SHELL_INT32_PARSER_H
#define MINSHELL_SHELL_INT32_PARSER_H

#include <Arduino.h>

// Positional numeral with a specified base(radix) 2-36,
// Decimal is an example to this with radix 10.
// exp 0 to 127: a radix point is allowed and the result is scaled by base^exp
// (exp fraction digits are kept, further ones are cut off). exp -128: no radix point.
bool parseFixedPoint32(const char *str, uint32_t *out, uint8_t base, int8_t exp = -128);

bool parseUInt32(const char *str_literal, uint32_t *out, uint8_t base = 0);
bool parseInt32(const char *str_literal, int32_t *out, uint8_t base = 0);
bool parseDecimal32(const char *str_literal, int32_t *out, uint8_t decimal_places);

#endif //MINSHELL_SHELL_INT32_PARSER_H