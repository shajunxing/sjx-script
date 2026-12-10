/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef SJX_ALGO_H
#define SJX_ALGO_H

#ifdef _MSC_VER
    #define _CRT_SECURE_NO_WARNINGS
    #pragma warning(disable : 4996)
    #define __attribute__(x) /* ignore gcc keyword */
#else
    #define _GNU_SOURCE /* fcloseall qsort_r */
#endif
#include <ctype.h> /* is**() */
#include <errno.h>
#include <float.h>
#include <inttypes.h> /* also include stdint.h */
#include <limits.h> /* XXX_MAX */
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h> /* offsetof */
#include <stdio.h>
#include <stdlib.h> /* abort() *alloc() EXIT_SUCCESS */
#include <string.h> /* strerror() */
#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h> /* put before lmcons.h to prevent "'PASCAL': macro redefinition" */
#else
    #include <unistd.h>
#endif

#ifndef shared
    #ifdef DLL
        #if defined(_WIN32) || defined(__CYGWIN__)
            #ifdef EXPORT
                #define shared __declspec(dllexport)
            #else
                #define shared __declspec(dllimport)
            #endif
        #elif defined(__GNUC__) && __GNUC__ >= 4
            #define shared extern __attribute__((visibility("default")))
        #else
            #define shared extern
        #endif
    #else
        #define shared extern
    #endif
#endif

#ifndef countof
    #define countof(__arg_array) (sizeof(__arg_array) / sizeof((__arg_array)[0]))
#endif

/* 包含在 stddef.h 里面 */
// #ifndef offsetof
// #define offsetof(__arg_type, __arg_member) ((size_t)&(((__arg_type *)0)->__arg_member))
// #endif

#define containerof(__arg_ptr, __arg_type, __arg_member) \
    (__arg_type *)((char *)(__arg_ptr) - offsetof(__arg_type, __arg_member))

#ifndef max // unsafe, have side effect, be careful
    #define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

#ifndef min
    #define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

// struct time_str {
// char str[256]; /* long enough to prevent gcc warning for %02d does not restrict max width */
// };
// shared struct time_str localtime_str(); /* it's thread safe */
#define trace(__arg_format, ...) \
    printf("%s:%d: " __arg_format "\n", __FILE__, __LINE__, ##__VA_ARGS__)
#define trace_expr(__arg_format, ...) \
    trace(#__VA_ARGS__ " = " __arg_format, ##__VA_ARGS__)

shared char *posix_error_string(int en);

#ifdef _WIN32
    shared char *windows_error_string(DWORD en);
    extern void winerr_to_errno(DWORD e);
#endif

#define posix_die(__arg_errno) \
    do { \
        errno = __arg_errno; \
        trace("%s", posix_error_string(errno)); \
        exit(EXIT_FAILURE); \
    } while (0)

shared void fprintm(FILE *fp, const void *base, size_t length);
#define printm(...) fprintm(stdout, ##__VA_ARGS__)

#define max_of_type(__arg_v) \
    _Generic((__arg_v), \
        unsigned char: UCHAR_MAX, \
        unsigned short: USHRT_MAX, \
        unsigned int: UINT_MAX, \
        unsigned long: ULONG_MAX, \
        unsigned long long: ULLONG_MAX)

/* since signed unsigned comparation is complicated and not used in this project, so remove signed types and min value comparation */

#define safe_cast(__arg_dst, __arg_src) \
    do { \
        typeof(__arg_src) __src = __arg_src; \
        if (__src > max_of_type(__arg_dst)) { \
            posix_die(ERANGE); \
        } \
        __arg_dst = (typeof(__arg_dst))__src; \
    } while (0)

#define is_same_type(__arg_a, __arg_b) _Generic(__arg_a, typeof(__arg_b): true, default: false)

extern uint8_t np2m1_u8(uint8_t n);
extern uint16_t np2m1_u16(uint16_t n);
extern uint32_t np2m1_u32(uint32_t n);
extern uint64_t np2m1_u64(uint64_t n);

#define np2m1(__arg_n) _Generic((__arg_n), \
    uint8_t: np2m1_u8, \
    uint16_t: np2m1_u16, \
    uint32_t: np2m1_u32, \
    uint64_t: np2m1_u64)(__arg_n)

/* to allow max length reach max value of it's type (not original half), change capacity to (pow of 2) - 1 */
extern bool alloc_list_p2m1(/* if failed, will setup errno */
    void **pbase, /* in, out, base address */
    size_t elem_size, /* in, number of bytes of each element */
    size_t *pcap, /* in, out, current capacity */
    size_t req_cap /* in, required capacity */
);

#define alloc_list(__arg_struct_ptr, __arg_req_cap) \
    do { \
        typeof(__arg_struct_ptr) __st_1 = __arg_struct_ptr; \
        size_t __cap = __st_1->capacity; \
        /* cast (void *) to prevent 'differs...' 'mismatch...' warning */ \
        if (!alloc_list_p2m1((void **)&(__st_1->base), sizeof(*(__st_1->base)), \
                &__cap, __arg_req_cap)) { \
            posix_die(errno); \
        } \
        safe_cast(__st_1->capacity, __cap); \
    } while (0)

#define clear_list(__arg_struct_ptr) \
    do { \
        typeof(__arg_struct_ptr) __st = __arg_struct_ptr; \
        memset(__st->base, 0, __st->length * sizeof(__st->base[0])); \
        __st->length = 0; \
    } while (0)

#define trim_list(__arg_struct_ptr) \
    do { \
        typeof(__arg_struct_ptr) __st = __arg_struct_ptr; \
        typeof(__st->capacity) __ncap = np2m1(__st->length); \
        if (__ncap < __st->capacity) { \
            /* if size == 0, realloc equals to free and returns NULL */ \
            __st->base = realloc(__st->base, __ncap * sizeof(*(__st->base))); \
            if (__ncap && !__st->base) { \
                posix_die(ENOMEM); \
            } \
            __st->capacity = __ncap; \
        } \
    } while (0)

#define free_list(__arg_struct_ptr) \
    do { \
        typeof(__arg_struct_ptr) __st = __arg_struct_ptr; \
        free(__st->base); \
        __st->base = NULL; \
        __st->length = 0; \
        __st->capacity = 0; \
    } while (0)

#define put_n_values_to_list(__arg_struct_ptr, __arg_idx, __arg_pv, __arg_n) \
    do { \
        typeof(__arg_struct_ptr) __st_2 = __arg_struct_ptr; \
        typeof(__arg_idx) __idx = __arg_idx; \
        /* prevent 'initialization requires a brace-enclosed initializer list' error */ \
        typeof(&((__arg_pv)[0])) __pv = __arg_pv; \
        typeof(__arg_n) __numv = __arg_n; \
        if (sizeof(__st_2->base[0]) != sizeof(__pv[0])) { \
            posix_die(EINVAL); \
        } \
        typeof(__st_2->length) __idx_end; \
        safe_cast(__idx_end, (size_t)__idx + __numv); \
        if (__idx_end > __st_2->length) { \
            alloc_list(__st_2, __idx_end); \
            __st_2->length = __idx_end; \
        } \
        memcpy(__st_2->base + __idx, __pv, __numv * sizeof(*__pv)); \
    } while (0)

#define put_values_to_list(__arg_struct_ptr, __arg_idx, __arg_values) \
    put_n_values_to_list(__arg_struct_ptr, __arg_idx, __arg_values, countof(__arg_values))

#define put_to_list(__arg_struct_ptr, __arg_idx, __arg_pv) \
    put_n_values_to_list(__arg_struct_ptr, __arg_idx, __arg_pv, 1)

#define push_n_values_to_list(__arg_struct_ptr, __arg_pv, __arg_n) \
    do { \
        typeof(__arg_struct_ptr) __st_3 = __arg_struct_ptr; \
        put_n_values_to_list(__st_3, __st_3->length, __arg_pv, __arg_n); \
    } while (0)

#define push_values_to_list(__arg_struct_ptr, __arg_values) \
    push_n_values_to_list(__arg_struct_ptr, __arg_values, countof(__arg_values))

#define push_to_list(__arg_struct_ptr, __arg_pv) \
    push_n_values_to_list(__arg_struct_ptr, __arg_pv, 1)

#define get_list_element(__arg_struct_ptr, __arg_idx, __arg_pe) \
    do { \
        typeof(__arg_struct_ptr) __st = __arg_struct_ptr; \
        typeof(__arg_idx) __idx = __arg_idx; \
        __arg_pe = (__idx < 0 || __idx >= __st->length) ? NULL : __st->base + __idx; \
    } while (0)

#define get_last_list_element(__arg_struct_ptr, __arg_pe) \
    do { \
        typeof(__arg_struct_ptr) __st = __arg_struct_ptr; \
        __arg_pe = __st->length == 0 ? NULL : __st->base + (__st->length - 1); \
    } while (0)

#define for_each_list_element(__arg_struct_ptr, __arg_i, __arg_pe, __arg_statement) \
    do { \
        typeof(__arg_struct_ptr) __st = __arg_struct_ptr; \
        typeof(__st->length) __len = __st->length; /* may be changed by push/pop */ \
        for (typeof(__len) __arg_i = 0; __arg_i < __len; __arg_i++) { \
            typeof(__st->base) __arg_pe = __st->base + __arg_i; \
            __arg_statement; \
        } \
    } while (0)

#define is_list_empty(__arg_struct_ptr) ((__arg_struct_ptr)->length == 0)

#define for_each_list_element_reverse(__arg_struct_ptr, __arg_i, __arg_pe, __arg_statement) \
    do { \
        typeof(__arg_struct_ptr) __st = __arg_struct_ptr; \
        typeof(__st->length) __len = __st->length; /* may be changed by push/pop */ \
        for (typeof(__len) __arg_i = 0; __arg_i < __len; __arg_i++) { \
            typeof(__st->base) __arg_pe = __st->base + (__len - 1 - __arg_i); \
            __arg_statement; \
        } \
    } while (0)

#pragma pack(push, 1)
struct hash {
    void *base;
    size_t length;
    size_t capacity;
};
#pragma pack(pop)

struct hash_config {
    size_t payload_size; /* number of bytes of each payload */
    size_t (*hash_code)(void *ppayload); /* hash_code function */
    bool (*equals)(void *pl, void *pr); /* equals function */
};

enum hash_entry_state {
    empty,
    deleted,
    active
};

#pragma pack(push, 1)
struct hash_entry_head {
    char state;
    char payload[0];
};
#pragma pack(pop)

#define hash_entry_size(__arg_pconfig) (sizeof(struct hash_entry_head) + (__arg_pconfig)->payload_size)

#define hash_entry_at(__arg_phash, __arg_pconfig, __arg_idx) \
    ((struct hash_entry_head *)((char *)(__arg_phash)->base + hash_entry_size(__arg_pconfig) * (__arg_idx)))

extern bool put_to_hash(struct hash *hash, const struct hash_config *config, void *payload, void *porigin);
extern void delete_from_hash(struct hash *hash, const struct hash_config *config, void *payload, void *porigin);
extern void *get_from_hash(struct hash *hash, const struct hash_config *config, void *payload);

#define for_each_hash_entry(__arg_phash, __arg_pconfig, __arg_p, __arg_statement) \
    do { \
        struct hash *__phash = __arg_phash; \
        for (size_t __i = 0; __i < __phash->capacity; __i++) { \
            struct hash_entry_head *__pe = hash_entry_at(__phash, __arg_pconfig, __i); \
            if (__pe->state == active) { \
                void *__arg_p = __pe->payload; \
                __arg_statement; \
            } \
        } \
    } while (0)

/*
双向链表，非环形
*/

#pragma pack(push, 1)
struct link {
    struct link *previous;
    struct link *next;
    // union {
    // struct link *owner;
    // int count;
    // };
};
#pragma pack(pop)

extern void add_to_link(struct link *head, struct link *node);
extern void delete_from_link(struct link *node);

#define str(s) #s
#define xstr(s) str(s)
#define concat(a, b) a##b
#define xconcat(a, b) concat(a, b)

#define for_each_link_node(__arg_head_ptr, __arg_pn, __arg_statement) \
    do { \
        struct link *__tmp = (__arg_head_ptr)->next; \
        while (__tmp != NULL) { \
            struct link *__arg_pn = __tmp; \
            __tmp = __tmp->next; /* must before statement, so for(;;) can't be used */ \
            __arg_statement; \
        } \
    } while (0)

// #ifdef _WIN32
// extern char *strndup(const char *src, size_t maxlen);
// #endif

extern char *memesc(const char *str, size_t len);
// extern char *stresc(const char *str);
extern char *memuesc(const char *str, size_t len, size_t *outlen);
// extern char *struesc(const char *str, size_t *outlen);

#if defined(_MSC_VER)
    #include <malloc.h>
    #define memlen _msize
#elif defined(__GNUC__)
    #include <malloc.h>
    #define memlen malloc_usable_size
#elif defined(__APPLE_CC__)
    #include <malloc/malloc.h>
    #define memlen malloc_size
#else
    #error Looking up allocated memory block size is not supported in this platform.
#endif

// 参考linux内核的实现，暂时没用到 strcat怎么办？用strscpy的返回值累加？
extern int strscpy(char *dest, const char *src, size_t count);
// extern double strntod(const char *str, size_t maxlen, const char **endptr);
// extern int memncmp(const void *lptr, size_t llen, const void *rptr, size_t rlen); /* useless, string ending \0 will affect result */
shared int strcmp_nat(const char *lstr, const char *rstr);

/*
dynamic string, ensure null terminated
*/

struct string {
    char *base;
    size_t length;
    size_t capacity;
};

/* TODO: 把所有 = {} 的改为 alloc_empty_string ，杜绝潜在的读取到 NULL 问题 */
extern struct string alloc_empty_string(size_t init_cap);
shared size_t write_to_string(struct string *pstring, const char *str, size_t len);
extern size_t puts_to_string(struct string *pstring, const char *sz);
shared int printf_to_string(struct string *pstring, const char *fmt, ...);
extern size_t fread_to_string(struct string *pstring, FILE *fp);
/* there is also getline() in posix stdio.h, but it's returned length contains '\n' */
extern int freadline_to_string(struct string *pstring, FILE *fp);

// extern void set_utf8_locale();


#endif