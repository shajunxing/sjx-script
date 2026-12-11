/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

/* written by chatgpt, see c-tests/src/json-string.c */

#include "json.h"
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/*
 * JSON 字符串转义与反转义。
 *
 * 输入、输出均为 UTF-8 C 字符串，不包含 JSON 外围双引号。
 * 输入按 len 读取，len 不包含末尾 '\0'。
 * 返回值由 malloc/realloc 分配，调用者负责 free。
 * 成功时 *out_len 是输出字节数，不包含末尾 '\0'。
 * 失败时返回 NULL，*out_len 置 0，并设置 errno。
 *
 * 不允许字符串内容中出现 byte 0：
 *   json_escape 遇到输入中的实际 '\0' 会失败。
 *   json_unescape 遇到 JSON 转义序列 \u0000 也会失败。
 *
 * errno：
 *   EINVAL    参数错误、非法 JSON 转义或不允许的 NUL。
 *   EILSEQ    非法或不完整的 UTF-8。
 *   ENOMEM    内存分配失败。
 *   EOVERFLOW 缓冲区长度计算溢出。
 */

struct json_buf {
    char *data;
    size_t len;
    size_t cap;
};

/* 追加数据，并保证末尾始终有 '\0'。 */
static int json_append(struct json_buf *b, const char *s, size_t len)
{
    size_t need, cap;
    char *p;
    if (b->len == SIZE_MAX || len > SIZE_MAX - b->len - 1) {
        errno = EOVERFLOW;
        return 0;
    }
    need = b->len + len + 1;
    if (need > b->cap) {
        cap = b->cap ? b->cap : 64;
        while (cap < need) {
            if (cap > SIZE_MAX / 2) {
                cap = need;
                break;
            }
            cap *= 2;
        }
        p = realloc(b->data, cap);
        if (!p) {
            errno = ENOMEM;
            return 0;
        }
        b->data = p;
        b->cap = cap;
    }
    if (len)
        memcpy(b->data + b->len, s, len);
    b->len += len;
    b->data[b->len] = '\0';
    return 1;
}

/* 确保空结果也返回一个有效的空字符串。 */
static int json_finish(struct json_buf *b)
{
    if (!b->data) {
        b->data = malloc(1);
        if (!b->data) {
            errno = ENOMEM;
            return 0;
        }
        b->data[0] = '\0';
    }
    return 1;
}

/* 解码一个 UTF-8 字符；成功返回字节数，非法或不完整返回 0。 */
static size_t json_utf8_decode(const unsigned char *s, size_t len,
    uint32_t *cp)
{
    uint32_t c;
    size_t n;
    if (!len)
        return 0;
    if (s[0] < 0x80) {
        *cp = s[0];
        return 1;
    }
    if (s[0] >= 0xC2 && s[0] <= 0xDF) {
        c = s[0] & 0x1F;
        n = 2;
    } else if (s[0] >= 0xE0 && s[0] <= 0xEF) {
        c = s[0] & 0x0F;
        n = 3;
    } else if (s[0] >= 0xF0 && s[0] <= 0xF4) {
        c = s[0] & 0x07;
        n = 4;
    } else {
        return 0;
    }
    if (len < n)
        return 0;
    for (size_t i = 1; i < n; i++) {
        if ((s[i] & 0xC0) != 0x80)
            return 0;
        c = (c << 6) | (s[i] & 0x3F);
    }
    if ((n == 2 && c < 0x80) ||
        (n == 3 && c < 0x800) ||
        (n == 4 && c < 0x10000) ||
        (c >= 0xD800 && c <= 0xDFFF) ||
        c > 0x10FFFF)
        return 0;
    *cp = c;
    return n;
}

/* 将 Unicode 码点编码为 UTF-8；成功返回字节数，非法返回 0。 */
static size_t json_utf8_encode(uint32_t cp, char out[4])
{
    if (cp <= 0x7F) {
        out[0] = (char)cp;
        return 1;
    }
    if (cp <= 0x7FF) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp >= 0xD800 && cp <= 0xDFFF)
        return 0;
    if (cp <= 0xFFFF) {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    if (cp <= 0x10FFFF) {
        out[0] = (char)(0xF0 | (cp >> 18));
        out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
        out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[3] = (char)(0x80 | (cp & 0x3F));
        return 4;
    }
    return 0;
}

/* 解析 4 位十六进制数。 */
static int json_hex4(const char *s, uint32_t *value)
{
    uint32_t n = 0;
    for (int i = 0; i < 4; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c >= '0' && c <= '9')
            n = (n << 4) | (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f')
            n = (n << 4) | (uint32_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F')
            n = (n << 4) | (uint32_t)(c - 'A' + 10);
        else
            return 0;
    }
    *value = n;
    return 1;
}

/*
 * 将 UTF-8 C 字符串转义为 JSON 字符串内容。
 * 不添加外围双引号。
 */
char *json_escape(const char *s, size_t len, size_t *out_len)
{
    static const char hex[] = "0123456789ABCDEF";
    struct json_buf b = {0};
    char tmp[6];
    if (!out_len || (!s && len)) {
        errno = EINVAL;
        return NULL;
    }
    *out_len = 0;
    for (size_t i = 0; i < len;) {
        unsigned char c = (unsigned char)s[i];
        const char *escaped = NULL;
        if (c == 0) {
            errno = EINVAL;
            goto error;
        }
        switch (c) {
            case '"': escaped = "\\\""; break;
            case '\\': escaped = "\\\\"; break;
            case '\b': escaped = "\\b"; break;
            case '\f': escaped = "\\f"; break;
            case '\n': escaped = "\\n"; break;
            case '\r': escaped = "\\r"; break;
            case '\t': escaped = "\\t"; break;
        }
        if (escaped) {
            if (!json_append(&b, escaped, 2))
                goto error;
            i++;
        } else if (c < 0x20) {
            tmp[0] = '\\';
            tmp[1] = 'u';
            tmp[2] = '0';
            tmp[3] = '0';
            tmp[4] = hex[c >> 4];
            tmp[5] = hex[c & 0x0F];
            if (!json_append(&b, tmp, sizeof(tmp)))
                goto error;
            i++;
        } else if (c < 0x80) {
            if (!json_append(&b, s + i, 1))
                goto error;
            i++;
        } else {
            uint32_t cp;
            size_t n = json_utf8_decode((const unsigned char *)s + i,
                len - i, &cp);
            if (!n) {
                errno = EILSEQ;
                goto error;
            }
            if (!json_append(&b, s + i, n))
                goto error;
            i += n;
        }
    }
    if (!json_finish(&b))
        goto error;
    *out_len = b.len;
    return b.data;
error:
    free(b.data);
    return NULL;
}

/*
 * 将 JSON 字符串内容反转义为 UTF-8 C 字符串。
 * 不接受外围双引号。
 *
 * 支持标准 JSON 转义序列和 Unicode 代理对。
 * 未转义控制字符、未转义双引号及 \u0000 均拒绝。
 */
char *json_unescape(const char *s, size_t len, size_t *out_len)
{
    struct json_buf b = {0};
    if (!out_len || (!s && len)) {
        errno = EINVAL;
        return NULL;
    }
    *out_len = 0;
    for (size_t i = 0; i < len;) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x20 || c == '"') {
            errno = EINVAL;
            goto error;
        }
        if (c != '\\') {
            if (c < 0x80) {
                if (!json_append(&b, s + i, 1))
                    goto error;
                i++;
            } else {
                uint32_t cp;
                size_t n = json_utf8_decode((const unsigned char *)s + i,
                    len - i, &cp);
                if (!n) {
                    errno = EILSEQ;
                    goto error;
                }
                if (!json_append(&b, s + i, n))
                    goto error;
                i += n;
            }
            continue;
        }
        if (++i >= len) {
            errno = EINVAL;
            goto error;
        }
        char ch;
        switch (s[i]) {
            case '"': ch = '"'; break;
            case '\\': ch = '\\'; break;
            case '/': ch = '/'; break;
            case 'b': ch = '\b'; break;
            case 'f': ch = '\f'; break;
            case 'n': ch = '\n'; break;
            case 'r': ch = '\r'; break;
            case 't': ch = '\t'; break;
            case 'u': {
                uint32_t cp;
                char tmp[4];
                size_t n;
                if (len - i < 5 || !json_hex4(s + i + 1, &cp)) {
                    errno = EINVAL;
                    goto error;
                }
                i += 5;
                /* 普通 C 字符串不允许 NUL。 */
                if (cp == 0) {
                    errno = EINVAL;
                    goto error;
                }
                /* 高代理项必须紧跟一个低代理项。 */
                if (cp >= 0xD800 && cp <= 0xDBFF) {
                    uint32_t low;
                    if (len - i < 6 ||
                        s[i] != '\\' || s[i + 1] != 'u' ||
                        !json_hex4(s + i + 2, &low) ||
                        low < 0xDC00 || low > 0xDFFF) {
                        errno = EINVAL;
                        goto error;
                    }
                    cp = 0x10000 + ((cp - 0xD800) << 10)
                        + (low - 0xDC00);
                    i += 6;
                } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                    errno = EINVAL;
                    goto error;
                }
                n = json_utf8_encode(cp, tmp);
                if (!n) {
                    errno = EINVAL;
                    goto error;
                }
                if (!json_append(&b, tmp, n))
                    goto error;
                continue;
            }
            default:
                errno = EINVAL;
                goto error;
        }
        if (!json_append(&b, &ch, 1))
            goto error;
        i++;
    }
    if (!json_finish(&b))
        goto error;
    *out_len = b.len;
    return b.data;
error:
    free(b.data);
    return NULL;
}