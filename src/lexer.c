/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "compiler.h"

static int peek(struct lexer *plx) {
    if (plx->cur < (plx->src + plx->len) && *plx->cur != '\0') {
        return (unsigned char)*plx->cur;
    } else {
        return EOF;
    }
}

static int advance(struct lexer *plx) {
    if (plx->cur < (plx->src + plx->len) && *plx->cur != '\0') {
        if (*plx->cur == '\n') {
            plx->line++;
        }
        return (unsigned char)*plx->cur++;
    } else {
        return EOF;
    }
}

struct keyword {
    const char *str;
    size_t len;
    enum token_type tok;
};

#define Y(name) {.str = #name, .len = sizeof(#name) - 1, .tok = tok_##name},
static struct keyword keywords[] = {keyword_list};
#undef Y

/* in order to correctly handle such situation : ("foo", 3, "foo\0bar", 7) */
static int char_at(const char *str, size_t maxlen, size_t offset) {
    return offset < maxlen ? (int) * (str + offset) : 0;
}

static int strnncmp(const char *lstr, size_t maxllen, const char *rstr, size_t maxrlen) {
    int diff = 0;
    for (size_t offset = 0; offset < max(maxllen, maxrlen); offset++) {
        int lch = char_at(lstr, maxllen, offset);
        int rch = char_at(rstr, maxrlen, offset);
        diff = lch - rch;
        if (diff != 0 || (lch == 0 && rch == 0)) {
            break;
        }
    }
    return diff;
}

static int keyword_comparator(const void *lhs, const void *rhs) {
    struct keyword *pl = (struct keyword *)lhs;
    struct keyword *pr = (struct keyword *)rhs;
    return strnncmp(pl->str, pl->len, pr->str, pr->len);
}

struct token next_token(struct lexer *plx) {
    // printm(plx->cur, 1);
    while (isspace(peek(plx))) {
        advance(plx);
    }
    // printm(plx->cur, 1);
    char *start = plx->cur;
    uint16_t start_line = plx->line;
    int c = advance(plx);
#define return_token(__arg_tok) \
    return (struct token) { .type = __arg_tok, .start = start, \
                            .len = (uint32_t)(plx->cur - start), .line = start_line }
    if (c == EOF) {
        return_token(tok_eof);
    }
    if (isalpha(c) || c == '_') {
        while (isalnum(peek(plx)) || peek(plx) == '_') {
            advance(plx);
        }
        struct keyword *pkw = (struct keyword *)bsearch(
            &((struct keyword){.str = start, .len = plx->cur - start}),
            keywords, countof(keywords), sizeof(keywords[0]), keyword_comparator);
        if (pkw) {
            return_token(pkw->tok);
        } else {
            return_token(tok_ident);
        }
    }
    // if (isdigit(c)) {
    //     enum {
    //         inte,
    //         frac,
    //         expo
    //     } mch = inte;
    //     for (;;) {
    //         while (isdigit(peek(plx))) {
    //             advance(plx);
    //         }
    //         if (mch == inte && peek(plx) == '.') {
    //             mch = frac;
    //             advance(plx);
    //         } else if ((mch == inte || mch == frac) && (peek(plx) == 'e' || peek(plx) == 'E')) {
    //             mch = expo;
    //             advance(plx);
    //             if (peek(plx) == '+' || peek(plx) == '-') {
    //                 advance(plx);
    //             }
    //         } else {
    //             break;
    //         }
    //         if (!isdigit(peek(plx))) {
    //             return_token(tok_error);
    //         }
    //         advance(plx);
    //     }
    //     return_token(tok_number);
    // }
    /* no "c == '+' || c == '-'", or 1+2 1-2 +2 -2 will conflict with expression */
    if (isdigit(c) || c == '.') {
        char *endptr;
        errno = 0;
        double num = strtod(start, &endptr);
        if (endptr > start) {
            plx->cur = endptr;
            if (errno) { /* in linux gcc, if setlocale to C.UTF-8, will No such file or directory error, seems last error remains here, so have to set errno = 0 above, see set_utf8_locale() comment in algo.c */
                // trace("%s", posix_error_string(errno));
                return_token(tok_error);
            } else {
                return (struct token){
                    .type = tok_number,
                    .start = start,
                    .len = (uint32_t)(plx->cur - start),
                    .line = start_line,
                    .num = num};
            }
        }
    }
    if (c == '\"') {
        while ((c = advance(plx)) != '\"') {
            if (c < 32 || c == 127 || c == EOF) { /* control characters */
                return_token(tok_error);
            }
            if (c == '\\') {
                advance(plx);
            }
        }
        return_token(tok_string);
    }
    if (c == '+') {
        if (peek(plx) == '+') {
            advance(plx);
            return_token(tok_plus_plus);
        } else if (peek(plx) == '=') {
            advance(plx);
            return_token(tok_plus_asgn);
        } else {
            return_token(tok_plus);
        }
    }
    if (c == '-') {
        if (peek(plx) == '-') {
            advance(plx);
            return_token(tok_minus_minus);
        } else if (peek(plx) == '=') {
            advance(plx);
            return_token(tok_minus_asgn);
        } else {
            return_token(tok_minus);
        }
    }
    if (c == '*') {
        if (peek(plx) == '*') {
            advance(plx);
            if (peek(plx) == '=') {
                advance(plx);
                return_token(tok_exp_asgn);
            } else {
                return_token(tok_exp);
            }
        } else if (peek(plx) == '=') {
            advance(plx);
            return_token(tok_mul_asgn);
        } else {
            return_token(tok_mul);
        }
    }
    if (c == '/') {
        if (peek(plx) == '/') {
            for (;;) {
                advance(plx);
                if (peek(plx) == '\n' || peek(plx) == EOF) {
                    return_token(tok_comment);
                } else if (peek(plx) == '\0') {
                    advance(plx);
                    return_token(tok_error);
                }
            }
        } else if (peek(plx) == '*') {
            advance(plx);
            for (;;) {
                if (advance(plx) == '*' && peek(plx) == '/') {
                    advance(plx);
                    return_token(tok_comment);
                } else if (peek(plx) == '\0') {
                    advance(plx);
                    return_token(tok_error);
                }
            }
        } else if (peek(plx) == '=') {
            advance(plx);
            return_token(tok_div_asgn);
        } else {
            return_token(tok_div);
        }
    }
    if (c == '%') {
        if (peek(plx) == '=') {
            advance(plx);
            return_token(tok_mod_asgn);
        } else {
            return_token(tok_mod);
        }
    }
    if (c == '=') {
        if (peek(plx) == '=') {
            advance(plx);
            return_token(tok_eq);
        } else {
            return_token(tok_asgn);
        }
    }
    if (c == '>') {
        if (peek(plx) == '=') {
            advance(plx);
            return_token(tok_ge);
        } else {
            return_token(tok_gt);
        }
    }
    if (c == '<') {
        if (peek(plx) == '=') {
            advance(plx);
            return_token(tok_le);
        } else {
            return_token(tok_lt);
        }
    }
    if (c == '!') {
        if (peek(plx) == '=') {
            advance(plx);
            return_token(tok_ne);
        } else {
            return_token(tok_not);
        }
    }
    if (c == '&') {
        if (peek(plx) == '&') {
            advance(plx);
            if (peek(plx) == '=') {
                advance(plx);
                return_token(tok_and_asgn);
            } else {
                return_token(tok_and);
            }
        } else {
            return_token(tok_error);
        }
    }
    if (c == '|') {
        if (peek(plx) == '|') {
            advance(plx);
            if (peek(plx) == '=') {
                advance(plx);
                return_token(tok_or_asgn);
            } else {
                return_token(tok_or);
            }
        } else {
            return_token(tok_error);
        }
    }
    if (c == '.') {
        if (peek(plx) == '.') {
            advance(plx);
            if (peek(plx) == '.') {
                advance(plx);
                return_token(tok_spread);
            } else {
                return_token(tok_error);
            }
        } else {
            return_token(tok_member_access);
        }
    }
    if (c == '?') {
        if (peek(plx) == '.') {
            advance(plx);
            return_token(tok_optional_chaining);
        } else {
            return_token(tok_question);
        }
    }
    if (c == ':') {
        if (peek(plx) == ':') {
            advance(plx);
            return_token(tok_double_colon);
        } else {
            return_token(tok_colon);
        }
    }
    switch (c) {
    case '(':
        return_token(tok_l_paren);
    case ')':
        return_token(tok_r_paren);
    case '[':
        return_token(tok_l_bracket);
    case ']':
        return_token(tok_r_bracket);
    case '{':
        return_token(tok_l_brace);
    case '}':
        return_token(tok_r_brace);
    case ',':
        return_token(tok_comma);
    case ';':
        return_token(tok_semicolon);
    default:
        return_token(tok_error);
    }
#undef return_token
}

// struct lexer read_source_file(const char *fname) {
//     struct {
//         char *base;
//         uint32_t length;
//         uint32_t capacity;
//     } src = {};
//     uint16_t line = 0;
//     // trace("%s", fname);
//     FILE *fp = fopen(fname, "r");
//     if (fp == NULL) posix_die(errno);
//     int ch = fgetc(fp);
//     if (ch == EOF) goto empty; /* zero byte file */
//     if (ch == '#') { /* shebang */
//         if (fgetc(fp) != '!') {
//             posix_die(EINVAL);
//         }
//         for (;;) {
//             ch = fgetc(fp);
//             if (ch == EOF) {
//                 posix_die(EINVAL);
//             }
//             if (ch == '\n') {
//                 line++;
//                 break;
//             }
//         }
//     } else {
//         push_to_list(&src, &((char){(char)ch}));
//     }
//     char buf[1024];
//     size_t bytes_read;
//     while ((bytes_read = fread(buf, sizeof(char), countof(buf), fp))) {
//         push_n_values_to_list(&src, buf, bytes_read);
//     }
// empty:
//     /* make sure '\0' in the end, for strtod */
//     push_to_list(&src, &((char){'\0'}));
//     fclose(fp);
//     return (struct lexer){.src = src.base, .len = src.length, .cap = src.capacity, .cur = src.base, .line = line};
// }