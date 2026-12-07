// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// avr-libc program-memory API for the native tests: on the desktop there is
// one address space, so flash reads are plain memory reads.
#ifndef MINSHELL_NATIVE_PGMSPACE_H
#define MINSHELL_NATIVE_PGMSPACE_H

#include <string.h>
#include <strings.h>

#define PROGMEM
#define PGM_P const char *
#define PSTR(str) (str)

#define pgm_read_byte(addr) (*(const unsigned char *)(addr))
#define pgm_read_word(addr) (*(const unsigned short *)(addr))
#define pgm_read_ptr(addr) (*(const void *const *)(addr))
#define pgm_read_byte_near(addr) pgm_read_byte(addr)
#define pgm_read_word_near(addr) pgm_read_word(addr)
#define pgm_read_ptr_near(addr) pgm_read_ptr(addr)

#define strlen_P(s) strlen((s))
#define strcmp_P(a, b) strcmp((a), (b))
#define strncmp_P(a, b, n) strncmp((a), (b), (n))
#define strcasecmp_P(a, b) strcasecmp((a), (b))
#define strncasecmp_P(a, b, n) strncasecmp((a), (b), (n))
#define strcpy_P(d, s) strcpy((d), (s))
#define strncpy_P(d, s, n) strncpy((d), (s), (n))
#define memcpy_P(d, s, n) memcpy((d), (s), (n))

#endif // MINSHELL_NATIVE_PGMSPACE_H
