/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "algo.h"

// struct time_str localtime_str() {
// struct timespec ts;
// timespec_get(&ts, TIME_UTC);
// struct tm tm;
// #ifdef _WIN32
// localtime_s(&tm, &ts.tv_sec);
// #else
// localtime_r(&ts.tv_sec, &tm);
// #endif
// struct time_str wrapper = {};
// snprintf(wrapper.str, sizeof(wrapper.str), "%04d-%02d-%02d %02d:%02d:%02d.%03ld",
// tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, ts.tv_nsec / 1000000);
// return wrapper;
// }

char *posix_error_string(int e) {
    static char es[256];
    memset(es, 0, sizeof es);
    int written = snprintf(es, sizeof es, "(%d) %s", e, strerror(e));
    if (written < 0) {
        trace("snprintf failed: %d: %s", e, strerror(e));
        exit(EXIT_FAILURE);
    }
    return es;
}

#ifdef _WIN32
/*
https://learn.microsoft.com/en-us/windows/win32/debug/retrieving-the-last-error-code
https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-formatmessage
*/
char *windows_error_string(DWORD e) {
    static char es[256];
    memset(es, 0, sizeof es);
    int written = snprintf(es, sizeof es, "(%lu) ", e);
    if (written < 0) {
        trace("snprintf failed: %d: %s", errno, strerror(errno));
        exit(EXIT_FAILURE);
    }
    char *p = es + written;
    DWORD len = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL, e, 1033, p, sizeof(es) - written, NULL);
    if (len == 0) {
        trace("FormatMessageA failed with error %lu", e);
        exit(EXIT_FAILURE);
    }
    while (len && (p[len - 1] == '\r' || p[len - 1] == '\n')) p[--len] = 0;
    return es;
}
/* Convert a Windows error code to errno. */
void winerr_to_errno(DWORD e) {
    switch (e) {
        case ERROR_INVALID_PARAMETER:
        case ERROR_INVALID_NAME:
            errno = EINVAL;
            break;
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
        case ERROR_INVALID_DRIVE:
        case ERROR_BAD_PATHNAME:
        case ERROR_BAD_NETPATH:
        case ERROR_BAD_NET_NAME:
            errno = ENOENT;
            break;
        case ERROR_ACCESS_DENIED:
        case ERROR_SHARING_VIOLATION:
        case ERROR_LOCK_VIOLATION:
            errno = EACCES;
            break;
        case ERROR_DIRECTORY:
            errno = ENOTDIR;
            break;
        case ERROR_ALREADY_EXISTS:
        case ERROR_FILE_EXISTS:
            errno = EEXIST;
            break;
        case ERROR_DIR_NOT_EMPTY:
            errno = ENOTEMPTY;
            break;
        case ERROR_CURRENT_DIRECTORY:
            errno = EBUSY;
            break;
        case ERROR_FILENAME_EXCED_RANGE:
        case ERROR_INSUFFICIENT_BUFFER:
        case ERROR_BUFFER_OVERFLOW:
            errno = ENAMETOOLONG;
            break;
        case ERROR_TOO_MANY_LINKS:
        case ERROR_CANT_RESOLVE_FILENAME:
            errno = ELOOP;
            break;
        case ERROR_NOT_ENOUGH_MEMORY:
        case ERROR_OUTOFMEMORY:
            errno = ENOMEM;
            break;
        case ERROR_NO_UNICODE_TRANSLATION:
            errno = EILSEQ;
            break;
        default:
            errno = EIO;
            break;
    }
}
#endif

void fprintm(FILE *fp, const void *base, size_t length) {
    if (length == 0) {
        fprintf(fp, "%8zu:  \n", (size_t)0);
        return;
    }
    static const size_t segs_per_line = 2;
    static const size_t bytes_per_seg = 8;
    size_t bytes_per_line = segs_per_line * bytes_per_seg;
    unsigned char *p = (unsigned char *)base;
    for (size_t loffs = 0; loffs < length; loffs += bytes_per_line) {
        fprintf(fp, "%8zu:  ", loffs);
        for (int what = 0; what <= 1; what++) {
            for (size_t seg = 0; seg < segs_per_line; seg++) {
                for (size_t boffs = 0; boffs < bytes_per_seg; boffs++) {
                    size_t offs = loffs + seg * bytes_per_seg + boffs;
                    if (offs < length) {
                        if (what == 0) {
                            unsigned char ch = p[offs];
                            if (ch == 0) {
                                fprintf(fp, ".. ");
                            } else {
                                fprintf(fp, "%02x ", ch);
                            }
                        } else {
                            /* isprint include space, which include '\t' is harmful */
                            fprintf(fp, "%c", isgraph(p[offs]) ? p[offs] : ' ');
                        }
                    } else {
                        fprintf(fp, what == 0 ? "   " : " ");
                    }
                }
                fprintf(fp, what == 0 ? " " : "");
            }
            fprintf(fp, " ");
        }
        fprintf(fp, "\n");
    }
}

uint8_t np2m1_u8(uint8_t n) {
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    return n;
}

uint16_t np2m1_u16(uint16_t n) {
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    return n;
}

uint32_t np2m1_u32(uint32_t n) {
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    return n;
}

uint64_t np2m1_u64(uint64_t n) {
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    n |= n >> 32;
    return n;
}

bool alloc_list_p2m1(void **pbase, size_t elem_size, size_t *pcap, size_t req_cap) {
    // printf("elem_size=%zu\n", elem_size);
    size_t old_cap = *pcap;
    if (req_cap > old_cap) {
        /* to allow max length reach max value of it's type (not original half), change pcap to (pow of 2) - 1 */
        // size_t new_cap = 0;
        // while (new_cap < req_cap) {
        // size_t next_cap = (new_cap << 1) | 1;
        // if (next_cap == new_cap) {
        // errno = ENOMEM;
        // return false;
        // }
        // new_cap = next_cap;
        // }
        size_t new_cap = np2m1(req_cap);
        /* posix said *alloc must set errno to ENOMEM if failed, but c standard does not */
        if (*pbase) {
            *pbase = realloc(*pbase, new_cap * elem_size);
            if (*pbase == NULL) {
                errno = ENOMEM;
                return false;
            }
            memset((char *)*pbase + old_cap * elem_size,
                0, (new_cap - old_cap) * elem_size);
        } else {
            *pbase = calloc(new_cap, elem_size);
            if (*pbase == NULL) {
                errno = ENOMEM;
                return false;
            }
        }
        *pcap = new_cap;
    }
    return true;
}

static bool alloc_list_p2(void **pbase, size_t elem_size, size_t *pcap, size_t req_cap) {
    // printf("elem_size=%zu\n", elem_size);
    size_t old_cap = *pcap;
    if (req_cap > old_cap) {
        size_t new_cap;
        for (new_cap = old_cap == 0 ? 1 : old_cap;
            new_cap < req_cap; new_cap <<= 1) {
            if (new_cap == 0) {
                errno = ENOMEM;
                return false;
            }
        }
        /* posix said *alloc must set errno to ENOMEM if failed, but c standard does not */
        if (*pbase) {
            *pbase = realloc(*pbase, new_cap * elem_size);
            if (*pbase == NULL) {
                errno = ENOMEM;
                return false;
            }
            memset((char *)*pbase + old_cap * elem_size,
                0, (new_cap - old_cap) * elem_size);
        } else {
            *pbase = calloc(new_cap, elem_size);
            if (*pbase == NULL) {
                errno = ENOMEM;
                return false;
            }
        }
        *pcap = new_cap;
    }
    return true;
}

static void add_entry(struct hash_entry_head *pentry, struct hash *phash, const struct hash_config *pconfig, void *ppayload) {
    memcpy(pentry->payload, ppayload, pconfig->payload_size);
    pentry->state = active;
    phash->length++;
}

static bool put(struct hash *phash, const struct hash_config *pconfig, void *ppayload, void *porigin) {
    /* cautions: capacity is pow2, not pow 2 - 1, or cannot use mask, for example, capacity = 255, max index can only be 254, so mask 255 cannot be used, can only use % operator, too slow */
    size_t mask = phash->capacity - 1;
    size_t digest = pconfig->hash_code(ppayload) & mask;
    size_t index = digest;
    bool done = false;
    struct hash_entry_head *pr = NULL;
    do {
        // trace("index=%zu", index);
        struct hash_entry_head *pe = hash_entry_at(phash, pconfig, index);
        enum hash_entry_state state = pe->state;
        if (state == empty) {
            if (pr) {
                add_entry(pr, phash, pconfig, ppayload);
            } else {
                add_entry(pe, phash, pconfig, ppayload);
            }
            done = true;
            break;
        } else if (state == deleted) {
            /* assume a b c have same digest, after put into hash, memory will be "a b c", if delete b, memory will be "a deleted c", if put c again, and if c is stored into deleted position, memory will be "a c c", cause duplicated error. so first deleted position is recorded for future deternimation */
            if (!pr) {
                pr = pe;
            }
        } else if (pconfig->equals(pe->payload, ppayload)) { /* hashmap needs to update value, so overwrite here */
            if (porigin) {
                memcpy(porigin, pe->payload, pconfig->payload_size);
            }
            memcpy(pe->payload, ppayload, pconfig->payload_size);
            done = true;
            break;
        }
        index = (index + 1) & mask; /* circular loop */
    } while (index != digest);
    if (!done) {
        if (pr) {
            add_entry(pr, phash, pconfig, ppayload);
            return true;
        }
        // puts("Whole loop ended, this shouldn't happen");
        errno = EFAULT;
        return false;
    }
    return true;
}

bool put_to_hash(struct hash *phash, const struct hash_config *pconfig, void *ppayload, void *porigin) {
    size_t entry_size = sizeof(struct hash_entry_head) + pconfig->payload_size;
    if (!phash->base) { /* initial allocation */
        if (!alloc_list_p2(&phash->base, entry_size, &phash->capacity, 2)) {
            return false;
        }
    }
    if (!put(phash, pconfig, ppayload, porigin)) {
        return false;
    }
    if ((phash->length << 1) > phash->capacity) { /* rehash */
        struct hash new_hash = {};
        if (!alloc_list_p2(&new_hash.base, entry_size, &new_hash.capacity, (phash->capacity << 1))) {
            return false;
        }
        for (size_t index = 0; index < phash->capacity; index++) {
            struct hash_entry_head *pe = hash_entry_at(phash, pconfig, index);
            enum hash_entry_state state = pe->state;
            if (state == active) {
                if (!put(&new_hash, pconfig, &pe->payload, NULL)) {
                    return false;
                }
            }
        }
        free_list(phash);
        *phash = new_hash;
        // trace("rehash new_length= %zu, new_capacity= %zu", new_length, new_capacity);
    }
    // printm(phash->base, phash->capacity);
    return true;
}

void delete_from_hash(struct hash *phash, const struct hash_config *pconfig, void *ppayload, void *porigin) {
    if (!phash->base) {
        return;
    }
    size_t mask = phash->capacity - 1;
    size_t digest = pconfig->hash_code(ppayload) & mask;
    size_t index = digest;
    do {
        struct hash_entry_head *pe = hash_entry_at(phash, pconfig, index);
        if (pe->state == empty) {
            break;
        } else if (pe->state == active && pconfig->equals(pe->payload, ppayload)) {
            if (porigin) {
                memcpy(porigin, pe->payload, pconfig->payload_size);
            }
            memset(pe->payload, 0, pconfig->payload_size); /* more human readable under printm() */
            pe->state = deleted;
            phash->length--;
            break;
        }
        index = (index + 1) & mask; /* circular loop */
    } while (index != digest);
}

void *get_from_hash(struct hash *phash, const struct hash_config *pconfig, void *ppayload) {
    if (!phash->base) {
        return NULL;
    }
    size_t mask = phash->capacity - 1;
    size_t digest = pconfig->hash_code(ppayload) & mask;
    size_t index = digest;
    do {
        struct hash_entry_head *pe = hash_entry_at(phash, pconfig, index);
        if (pe->state == empty) {
            return NULL;
        } else if (pe->state == active && pconfig->equals(pe->payload, ppayload)) {
            return pe->payload;
        }
        index = (index + 1) & mask; /* circular loop */
    } while (index != digest);
    return NULL;
}

// bool add_to_link(struct link *head, struct link *node) {
// if (node->owner == head) {
// return false; /* already in link */
// }
// node->owner = head;
// node->next = head->next;
// head->next = node;
// node->previous = head;
// if (node->next) {
// node->next->previous = node;
// }
// head->count++;
// return true;
// }

// bool delete_from_link(struct link *head, struct link *node) {
// if (node->owner != head) {
// return false; /* not in this link */
// }
// node->owner = NULL;
// node->previous->next = node->next;
// node->previous = NULL;
// if (node->next) {
// node->next->previous = node->previous;
// node->next = NULL;
// }
// head->count--;
// return true;
// }

void add_to_link(struct link *head, struct link *node) {
    if (node->previous) { /* unlink old */
        node->previous->next = node->next;
        if (node->next) {
            node->next->previous = node->previous;
        }
    }
    /* link new */
    if (head->next) {
        head->next->previous = node;
    }
    node->previous = head;
    node->next = head->next;
    head->next = node;
}

void delete_from_link(struct link *node) {
    if (node->previous) {
        node->previous->next = node->next;
        if (node->next) {
            node->next->previous = node->previous;
            node->next = NULL;
        }
        node->previous = NULL;
    }
}

// #ifdef _WIN32
// char *strndup(const char *src, size_t maxlen) {
// size_t slen = strnlen(src, maxlen);
// char *dup = (char *)calloc(slen + 1, 1);
// if (dup) {
// memcpy(dup, src, slen);
// }
// return dup;
// }
// #endif

/* ensure output string will not include '\0' at middle */
char *memesc(const char *str, size_t len) {
    char *esc = (char *)calloc(len * 2 + 1, 1);
    if (!esc) {
        return NULL;
    }
    char *p = esc;
    for (size_t i = 0; i < len; i++) {
        switch (str[i]) {
            case '\'':
                *p++ = '\\';
                *p++ = '\'';
                break;
            case '\"':
                *p++ = '\\';
                *p++ = '\"';
                break;
            case '\?':
                *p++ = '\\';
                *p++ = '\?';
                break;
            case '\\':
                *p++ = '\\';
                *p++ = '\\';
                break;
            case '\a':
                *p++ = '\\';
                *p++ = 'a';
                break;
            case '\b':
                *p++ = '\\';
                *p++ = 'b';
                break;
            case '\x1b':
                *p++ = '\\';
                *p++ = 'e';
                break;
            case '\f':
                *p++ = '\\';
                *p++ = 'f';
                break;
            case '\n':
                *p++ = '\\';
                *p++ = 'n';
                break;
            case '\r':
                *p++ = '\\';
                *p++ = 'r';
                break;
            case '\t':
                *p++ = '\\';
                *p++ = 't';
                break;
            case '\v':
                *p++ = '\\';
                *p++ = 'v';
                break;
            case '\0':
                *p++ = '\\';
                *p++ = '0';
                break;
            default:
                *p++ = str[i];
        }
    }
    return esc;
}

// char *stresc(const char *str) {
// return memesc(str, strlen(str));
// }

/* both input and output string may include '\0' at middle*/
char *memuesc(const char *str, size_t len, size_t *outlen) {
    char *uesc = calloc(len + 1, 1);
    if (!uesc) {
        if (outlen) {
            *outlen = 0;
        }
        return NULL;
    }
    char *p = uesc;
    for (size_t i = 0; i < len; i++) {
        if (str[i] == '\\' && (i + 1) < len) {
            i++;
            switch (str[i]) {
                case '\'':
                    *p++ = '\'';
                    break;
                case '\"':
                    *p++ = '\"';
                    break;
                case '\?':
                    *p++ = '\?';
                    break;
                case '\\':
                    *p++ = '\\';
                    break;
                case 'a':
                    *p++ = '\a';
                    break;
                case 'b':
                    *p++ = '\b';
                    break;
                case 'e':
                    *p++ = '\x1b';
                    break;
                case 'f':
                    *p++ = '\f';
                    break;
                case 'n':
                    *p++ = '\n';
                    break;
                case 'r':
                    *p++ = '\r';
                    break;
                case 't':
                    *p++ = '\t';
                    break;
                case 'v':
                    *p++ = '\v';
                    break;
                case '0':
                    *p++ = '\0';
                    break;
                default:
                    // *p++ = '\\'; /* 2026-10-26 修复 */
                    *p++ = str[i];
            }
        } else {
            *p++ = str[i];
        }
    }
    if (outlen) {
        *outlen = p - uesc;
    }
    return uesc;
}

// char *struesc(const char *str, size_t *outlen) {
// return memuesc(str, strlen(str), outlen);
// }

/* deprecated for full support of numeric literal format such as 0x.., use strtod instead */
// double strntod(const char *str, size_t maxlen, const char **endptr) {
// char *sz = strndup(str, maxlen);
// char *szend = NULL;
// double num = strtod(sz, &szend);
// if (endptr) {
// *endptr = (char *)str + (szend - sz);
// }
// free(sz);
// return num;
////////////////////////////////////////////////
// const char *p = str;
// const char *end = str + maxlen;
// while (p < end && isspace(*p)) {
// p++;
// }
// int sign = 1;
// if (p < end) {
// if (*p == '-') {
// sign = -1;
// p++;
// } else if (*p == '+')
// p++;
// }
// double value = 0.0;
// bool digits = false;
// while (p < end && isdigit(*p)) {
// value = value * 10.0 + (*p - '0');
// p++;
// digits = true;
// }
// if (p < end && *p == '.') {
// p++;
// double scale = 0.1;
// while (p < end && isdigit(*p)) {
// value += (*p - '0') * scale;
// scale *= 0.1;
// p++;
// digits = true;
// }
// }
// if (!digits) {
// if (endptr) {
// *endptr = str;
// }
// return 0.0;
// }
// if (p < end && (*p == 'e' || *p == 'E')) {
// const char *exp_start = p;
// p++;
// int exp_sign = 1;
// if (p < end) {
// if (*p == '-') {
// exp_sign = -1;
// p++;
// } else if (*p == '+')
// p++;
// }
// int exp = 0;
// bool exp_digits = false;
// while (p < end && isdigit(*p)) {
// exp = exp * 10 + (*p - '0');
// p++;
// exp_digits = true;
// }
// if (exp_digits) {
// value *= pow(10.0, exp_sign * exp);
// } else {
// p = exp_start; /* rollback if exponent invalid */
// }
// }
// if (endptr) {
// *endptr = p;
// }
// return sign * value;
// }

int strscpy(char *dest, const char *src, size_t count) {
    int i;
    if (!count || count > INT_MAX)
        return -E2BIG;
    for (i = 0; i < count - 1; i++) {
        dest[i] = src[i];
        if (!src[i])
            return i;
    }
    dest[i] = '\0';
    return src[i] ? -E2BIG : i;
}

// int memncmp(const void *lptr, size_t llen, const void *rptr, size_t rlen) {
// int minret = memcmp(lptr, rptr, min(llen, rlen));
// if (minret != 0) {
// return minret;
// } else {
// return (int)llen - (int)rlen;
// }
// }

/*
自然排序，已经用在所有字符串比较的地方，包括对象的键比较
所以务必注意：字符串不等的，绝对不能相等，比如 File != file 、 001 != 1
*/
// int strcmp_nat(const char *lstr, const char *rstr) {
// if (lstr == NULL && rstr == NULL) return 0;
// if (lstr == NULL) return -1;
// if (rstr == NULL) return 1;
// size_t llen = strlen(lstr), rlen = strlen(rstr);
// for (size_t ml = 0, mr = 0; ml < llen && mr < rlen; ml++, mr++) {
// if (isdigit((unsigned char)lstr[ml]) && isdigit((unsigned char)rstr[mr])) {
// long vl = 0, vr = 0;
// for (; ml < llen && isdigit(lstr[ml]); ml++)
// vl = vl * 10 + lstr[ml] - '0';
// for (; mr < rlen && isdigit(rstr[mr]); mr++)
// vr = vr * 10 + rstr[mr] - '0';
// if (vl != vr) return vl > vr ? 1 : -1;
// }
// if (ml < llen && mr < rlen) {
// int diff = lstr[ml] - rstr[mr];
// if (diff != 0) return diff;
// }
// }
// return llen == rlen ? 0 : (llen > rlen ? 1 : -1);
// }

/* generated by chatgpt */
/*
 * strcmp_nat - 自然顺序比较两个 UTF-8 字符串。
 *
 * 比较规则：
 * 1. NULL 小于任何非 NULL 字符串，两个 NULL 相等。
 * 2. 双方当前位置均为 ASCII 数字时，将连续数字段作为整体比较：
 *    a. 去除前导零后，比较有效数字位数；
 *    b. 位数相同，比较数字内容；
 *    c. 数值相同，比较数字段总长度，较短者优先。
 * 3. 其他情况逐个字符比较：
 *    a. ASCII 英文字母忽略大小写；
 *    b. 字母相同时，小写排在大写之前；
 *    c. 其他字符按 Unicode codepoint 比较。
 * 4. 非法 UTF-8 字节按独立字节处理。
 *
 * 返回值：
 *   < 0：左字符串排在前面
 *   = 0：两个字符串完全相同
 *   > 0：右字符串排在前面
 *
 * 不依赖 locale，不进行 Unicode 规范化或语言相关排序。
 */
static int is_digit(unsigned char c) {
    return c >= '0' && c <= '9';
}

static int is_cont(unsigned char c) {
    return (c & 0xC0) == 0x80;
}

/* 解码一个 UTF-8 字符；非法字节映射为 0x110000 + byte。 */
static uint32_t utf8_next(const unsigned char **ps) {
    const unsigned char *s = *ps;
    unsigned char c = *s++;
    unsigned char b1, b2, b3;
    if (c < 0x80) {
        *ps = s;
        return c;
    }
    if (c >= 0xC2 && c <= 0xDF) {
        b1 = s[0];
        if (b1 && is_cont(b1)) {
            *ps = s + 1;
            return ((uint32_t)(c & 0x1F) << 6) | (b1 & 0x3F);
        }
    } else if (c >= 0xE0 && c <= 0xEF) {
        b1 = s[0];
        if (b1 && is_cont(b1)) {
            b2 = s[1];
            if (b2 && is_cont(b2) &&
                !(c == 0xE0 && b1 < 0xA0) &&
                !(c == 0xED && b1 >= 0xA0)) {
                *ps = s + 2;
                return ((uint32_t)(c & 0x0F) << 12) |
                    ((uint32_t)(b1 & 0x3F) << 6) |
                    (b2 & 0x3F);
            }
        }
    } else if (c >= 0xF0 && c <= 0xF4) {
        b1 = s[0];
        if (b1 && is_cont(b1)) {
            b2 = s[1];
            if (b2 && is_cont(b2)) {
                b3 = s[2];
                if (b3 && is_cont(b3) &&
                    !(c == 0xF0 && b1 < 0x90) &&
                    !(c == 0xF4 && b1 >= 0x90)) {
                    *ps = s + 3;
                    return ((uint32_t)(c & 0x07) << 18) |
                        ((uint32_t)(b1 & 0x3F) << 12) |
                        ((uint32_t)(b2 & 0x3F) << 6) |
                        (b3 & 0x3F);
                }
            }
        }
    }
    *ps = *ps + 1;
    return 0x110000u + c;
}

int strcmp_nat(const char *lstr, const char *rstr) {
    const unsigned char *l, *r;
    if (!lstr || !rstr)
        return (lstr != NULL) - (rstr != NULL);
    l = (const unsigned char *)lstr;
    r = (const unsigned char *)rstr;
    while (*l && *r) {
        if (is_digit(*l) && is_digit(*r)) {
            const unsigned char *le = l, *re = r;
            const unsigned char *lz, *rz;
            size_t ln, rn;
            int diff;
            while (is_digit(*le)) ++le;
            while (is_digit(*re)) ++re;
            lz = l;
            rz = r;
            while (lz < le && *lz == '0') ++lz;
            while (rz < re && *rz == '0') ++rz;
            ln = (size_t)(le - lz);
            rn = (size_t)(re - rz);
            if (ln != rn)
                return ln > rn ? 1 : -1;
            diff = memcmp(lz, rz, ln);
            if (diff)
                return diff;
            ln = (size_t)(le - l);
            rn = (size_t)(re - r);
            if (ln != rn)
                return ln > rn ? 1 : -1;
            l = le;
            r = re;
        } else {
            uint32_t lc = utf8_next(&l);
            uint32_t rc = utf8_next(&r);
            uint32_t ll = lc, rr = rc;
            if (ll >= 'A' && ll <= 'Z') ll += 'a' - 'A';
            if (rr >= 'A' && rr <= 'Z') rr += 'a' - 'A';
            if (ll != rr)
                return ll > rr ? 1 : -1;
            if (lc != rc) {
                if (lc >= 'a' && lc <= 'z') return -1;
                if (rc >= 'a' && rc <= 'z') return 1;
            }
        }
    }
    return (*l != '\0') - (*r != '\0');
}

struct string alloc_empty_string(size_t init_cap) {
    struct string s = {};
    alloc_list(&s, init_cap ? init_cap : 1);
    return s;
}

size_t write_to_string(struct string *pstring, const char *str, size_t len) {
    alloc_list(pstring, pstring->length + len + 1);
    memcpy(pstring->base + pstring->length, str, len);
    pstring->length += len;
    return len;
}

size_t puts_to_string(struct string *pstring, const char *sz) {
    return write_to_string(pstring, sz, strlen(sz));
}

int printf_to_string(struct string *pstring, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(NULL, 0, fmt, args);
    va_end(args);
    if (len < 0) {
        return len;
    }
    alloc_list(pstring, pstring->length + len + 1);
    va_start(args, fmt);
    len = vsnprintf(pstring->base + pstring->length, len + 1, fmt, args);
    va_end(args);
    pstring->length += len;
    return len;
}

size_t fread_to_string(struct string *pstring, FILE *fp) {
    size_t total_read = 0;
    for (;;) {
        alloc_list(pstring, pstring->length + 2); /* at lease 1 free byte */
        // trace_expr("%zu %zu", pstring->length, pstring->capacity);
        char *start = pstring->base + pstring->length;
        size_t cap = pstring->capacity - pstring->length - 1;
        size_t nread = fread(start, 1, cap, fp);
        // trace_expr("%zu %zu", nread, cap);
        pstring->length += nread;
        total_read += nread;
        if (nread < cap) break;
    }
    return total_read;
}

/* TODO: 可用fgets+buffer优化 */
int freadline_to_string(struct string *pstring, FILE *fp) {
    int total_read = 0;
    for (;;) {
        if (ferror(fp) || feof(fp)) return EOF;
        alloc_list(pstring, pstring->length + 2); /* at lease 1 free byte */
        int c = fgetc(fp);
        // printf("%x ", c);
        /* 读取到EOF之后的下次读取才会 feof() == true，因为读取到EOF之后才会设置end of file 指示器 */
        if (c == EOF) {
            if (total_read == 0) return EOF;
            break;
        }
        if (c == '\n') break;
        pstring->base[pstring->length++] = (unsigned char)c;
        total_read++;
    }
    // printf("total_read= %d\n", total_read);
    return total_read;
}

// void set_utf8_locale() {
// #ifdef _WIN32
// #define locale ".UTF-8"
// #else
// #define locale "C.UTF-8"
// #endif
// /*
// tested: even if success, linux will set errno to 2 No such file or directory
// which will remains to following such as lexer.c strtod(), if not set errno to 0 before calling, and after calling check errno definitely mistake
// so best set errno to 0 before every call which may or may not set errno
// */
//     // errno = 0;
// if (setlocale(LC_ALL, locale) == NULL) {
// trace("Failed to setlocale to UTF-8");
// exit(EXIT_FAILURE);
// }
//     // trace("%s", posix_error_string());
// #undef locale
// #ifdef _WIN32
// if (!SetConsoleCP(CP_UTF8) || !SetConsoleOutputCP(CP_UTF8)) {
// trace("%s", windows_error_string(GetLastError()));
// exit(EXIT_FAILURE);
// }
// #endif
// }

