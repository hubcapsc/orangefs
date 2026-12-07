/*
 * (C) 2007 The University of Chicago.
 *
 * See COPYING in top-level directory.
 */
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <assert.h>
#include <limits.h>
#include <stdint.h>

#define __PINT_REQPROTO_ENCODE_FUNCS_C  /* trigger actual definitions */
#include "endecode-funcs.h"
#include "pvfs2-encode-stubs.h"

#if defined(_WIN32)
#define PINT_THREAD_LOCAL __declspec(thread)
#else
#define PINT_THREAD_LOCAL __thread
#endif

static PINT_THREAD_LOCAL const char *pint_decode_start;
static PINT_THREAD_LOCAL const char *pint_decode_end;
static PINT_THREAD_LOCAL int pint_decode_error;

void PINT_decode_limit_set(const void *start, const void *end)
{
    pint_decode_start = (const char *)start;
    pint_decode_end = (const char *)end;
    pint_decode_error = 0;
}

void PINT_decode_limit_clear(void)
{
    pint_decode_start = NULL;
    pint_decode_end = NULL;
    pint_decode_error = 0;
}

int PINT_decode_failed(void)
{
    return pint_decode_error;
}

void PINT_decode_set_failed(void)
{
    pint_decode_error = 1;
}

int PINT_decode_fits(const char *ptr, size_t need)
{
    const char *end;
    size_t avail;

    if (pint_decode_error)
    {
        return 0;
    }
    end = pint_decode_end;
    if (end == NULL)
    {
        return 1;
    }
    if (ptr == NULL || ptr < pint_decode_start || ptr > end)
    {
        pint_decode_error = 1;
        return 0;
    }
    avail = (size_t)(end - ptr);
    if (avail < need)
    {
        pint_decode_error = 1;
        return 0;
    }
    return 1;
}

void *PINT_decode_alloc_count(int64_t count, size_t elemsz)
{
    void *mem;
    size_t span;

    if (pint_decode_error)
    {
        return NULL;
    }
    if (count == 0)
    {
        return NULL;
    }
    if (count < 0 || elemsz == 0 ||
        count > (int64_t)((INT_MAX - 1) / elemsz))
    {
        pint_decode_error = 1;
        return NULL;
    }
    if (pint_decode_end != NULL && pint_decode_start != NULL &&
        pint_decode_end >= pint_decode_start)
    {
        span = (size_t)(pint_decode_end - pint_decode_start);
        if ((uint64_t)count > (uint64_t)span)
        {
            pint_decode_error = 1;
            return NULL;
        }
    }
    mem = calloc((size_t)count, elemsz);
    if (!mem)
    {
        pint_decode_error = 1;
    }
    return mem;
}

int PINT_decode_advance(char **pptr, int64_t nbytes)
{
    if (pptr == NULL || *pptr == NULL || nbytes < 0 ||
        (uint64_t)nbytes > (uint64_t)SIZE_MAX)
    {
        pint_decode_error = 1;
        return -1;
    }
    if (!PINT_decode_fits(*pptr, (size_t)nbytes))
    {
        return -1;
    }
    *pptr += (size_t)nbytes;
    return 0;
}

int PINT_decode_lpstring(char **pptr, char **out, char *dest, size_t dest_sz)
{
    char *ptr;
    u_int32_t len;
    size_t need;
    size_t aligned;

    if (out)
    {
        *out = NULL;
    }
    if (pint_decode_error || pptr == NULL || *pptr == NULL)
    {
        pint_decode_error = 1;
        return -1;
    }
    if (!PINT_decode_fits(*pptr, 4))
    {
        return -1;
    }

    ptr = *pptr;
    len = bmitoh32(*(u_int32_t *)ptr);
    if ((size_t)len > SIZE_MAX - 5)
    {
        pint_decode_error = 1;
        return -1;
    }
    need = 4u + (size_t)len + 1u;
    aligned = (need + 7u) & ~(size_t)7u;
    if (aligned < need)
    {
        pint_decode_error = 1;
        return -1;
    }

    /* A limited decode must hold the length, the bytes, the NUL, and
     * the roundup8 padding. An unlimited decode keeps the historical
     * pointer advance, but a copy still has to fit in dest. */
    if (pint_decode_end != NULL)
    {
        if (!PINT_decode_fits(ptr, aligned) || ptr[4 + len] != '\0')
        {
            pint_decode_error = 1;
            return -1;
        }
    }

    if (dest)
    {
        if (dest_sz < (size_t)len + 1u)
        {
            pint_decode_error = 1;
            return -1;
        }
        memcpy(dest, ptr + 4, (size_t)len + 1u);
    }
    else if (out)
    {
        *out = ptr + 4;
    }

    *pptr = ptr + aligned;
    return 0;
}

void encode_func_uint64_t(char **pptr, void *x) 
{
    encode_uint64_t(pptr, (uint64_t *)x);
}

void decode_func_uint64_t(char **pptr, void *x)
{
    decode_uint64_t(pptr, (uint64_t *)x);
}

void encode_func_int64_t(char **pptr, void *x)
{
    encode_int64_t(pptr, (int64_t *)x);
}

void decode_func_int64_t(char **pptr, void *x)
{
    decode_int64_t(pptr, (int64_t *)x);
}

void encode_func_uint32_t(char **pptr, void *x)
{
    encode_uint32_t(pptr, (uint32_t *)x);
}

void decode_func_uint32_t(char **pptr, void *x)
{
    decode_uint32_t(pptr, (uint32_t *)x);
}

void encode_func_int32_t(char **pptr, void *x)
{
    encode_int32_t(pptr, (int32_t *)x);
}

void decode_func_int32_t(char **pptr, void *x)
{
    decode_int32_t(pptr, (int32_t *)x);
}

void encode_func_string(char **pptr, void *x)
{
    encode_string(pptr, (char **)x);
}

void decode_func_string(char **pptr, void *x)
{
    decode_string(pptr, (char **)x);
}

/*
 * Local variables:
 *  mode: c
 *  c-indent-level: 4
 *  c-basic-offset: 4
 * End:
 *
 * vim: ft=c ts=8 sts=4 sw=4 expandtab
 */
