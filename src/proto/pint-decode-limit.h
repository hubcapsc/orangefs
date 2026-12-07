/*
 * (C) 2026 Omnibond Systems, LLC.
 *
 * See COPYING in top-level directory.
 *
 * Shared cursor limit for wire decode. The limit is thread-local so a
 * client and a server can decode at the same time. When no limit is set,
 * the checks stay open and non-network decoders keep their old behavior.
 */
#ifndef PINT_DECODE_LIMIT_H
#define PINT_DECODE_LIMIT_H

#include <stddef.h>
#include <stdint.h>

/* end is one past the last valid byte. Clears any previous failure. */
void PINT_decode_limit_set(const void *start, const void *end);
void PINT_decode_limit_clear(void);

int PINT_decode_failed(void);
void PINT_decode_set_failed(void);

/* 1 if need bytes can be read at ptr. A failure sticks until the limit
 * is set or cleared. With no limit set, this returns 1. */
int PINT_decode_fits(const char *ptr, size_t need);

/* calloc(count, elemsz), or NULL. count 0 is not an error. A negative
 * count, a product that does not fit in a size the decoder can index,
 * or a count larger than the bytes left in a limited message is an error. */
void *PINT_decode_alloc_count(int64_t count, size_t elemsz);

/* Advance *pptr by nbytes. Negative and out-of-range sizes fail. */
int PINT_decode_advance(char **pptr, int64_t nbytes);

/* Length-prefixed string. out receives a pointer into the message when
 * dest is NULL. Otherwise the bytes, including the NUL, are copied to
 * dest and dest_sz is the size of that array. Returns 0, or -1 after
 * marking the decode failed. A limited message must contain the NUL. */
int PINT_decode_lpstring(char **pptr, char **out,
                         char *dest, size_t dest_sz);

#endif
