/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "compiler.h"
#include "json.h"
#include "lib.h"
#include "re.h"

static struct result c_call(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    return call(pvm, argv[0], argc - 1, argv + 1);
}

static struct result c_endswith(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    for (uint8_t i = 0; i < argc; i++) {
        if (argv[i]->body.type != vt_string) return failure_einval(pvm);
    }
    char *s = argv[0]->body.string.base;
    size_t slen = argv[0]->body.string.length;
    for (uint8_t i = 1; i < argc; i++) {
        char *suf = argv[i]->body.string.base;
        size_t suflen = argv[i]->body.string.length;
        if (suflen <= slen && strncmp(s + slen - suflen, suf, suflen) == 0) {
            return success(alloc_boolean(pvm, true));
        }
    }
    return success(alloc_boolean(pvm, false));
}

static struct result c_filter(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    if (argv[0]->body.type != vt_array) return failure_einval(pvm);
    if (argv[1]->body.type != vt_function && argv[1]->body.type != vt_c_function) return failure_einval(pvm);
    struct value *ret = alloc_array(pvm);
    for_each_list_element(&(argv[0]->body.array), i, ppv, {
        if (*ppv == NULL) { /* array may have hole (NULL pointer) */
            *ppv = alloc_null(pvm); /* just patch it (create another null value will make life cycle (add/remove protection) too complicated)  */
            inc_ref(*ppv);
        }
        struct result fret = call(pvm, argv[1], 1, (struct value * []) {*ppv});
        if (!fret.ok) {
            reap_value(pvm, ret);
            return fret;
        }
        if (fret.pv->body.type != vt_boolean) {
            reap_value(pvm, ret);
            reap_value(pvm, fret.pv); /* fret.pv is returned by function, so it's rc may be 0 */
            return failure(alloc_sz(pvm, "Filter function must return boolean"));
        }
        if (fret.pv->body.boolean) {
            append_to_array_value(ret, *ppv);
        }
        reap_value(pvm, fret.pv);
    });
    return success(ret);
}

static struct result c_gc(struct vm *pvm, uint8_t argc, struct value **argv) {
    gc(pvm);
    return success(alloc_null(pvm));
}

static struct result c_join(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    if (argv[0]->body.type != vt_array) return failure_einval(pvm);
    if (argv[1]->body.type != vt_string) return failure_einval(pvm);
    struct value *ret = alloc_string(pvm, NULL, 0);
    for_each_list_element(&(argv[0]->body.array), i, ppv, {
        if (*ppv == NULL || (*ppv)->body.type != vt_string) { /* array may have hole (NULL pointer) */
            reap_value(pvm, ret);
            return failure_einval(pvm);
        }
        if (i > 0) {
            write_to_string(&(ret->body.string), argv[1]->body.string.base, argv[1]->body.string.length);
        }
        write_to_string(&(ret->body.string), (*ppv)->body.string.base, (*ppv)->body.string.length);
    });
    return success(ret);
}

static struct result c_length(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    switch (argv[0]->body.type) {
        case vt_array:
            return success(alloc_number(pvm, (double)argv[0]->body.array.length));
        case vt_object:
            return success(alloc_number(pvm, (double)argv[0]->body.object.length));
        case vt_string:
            return success(alloc_number(pvm, (double)argv[0]->body.string.length));
        default:
            return failure_einval(pvm);
    }
}

static struct result c_map(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    if (argv[0]->body.type != vt_array) return failure_einval(pvm);
    if (argv[1]->body.type != vt_function && argv[1]->body.type != vt_c_function) return failure_einval(pvm);
    struct value *ret = alloc_array(pvm);
    for_each_list_element(&(argv[0]->body.array), i, ppv, {
        if (*ppv == NULL) { /* array may have hole (NULL pointer) */
            *ppv = alloc_null(pvm); /* just patch it (create another null value will make life cycle (add/remove protection) too complicated)  */
            inc_ref(*ppv);
        }
        struct result fret = call(pvm, argv[1], 1, (struct value * []) {*ppv});
        if (!fret.ok) {
            reap_value(pvm, ret);
            return fret;
        }
        append_to_array_value(ret, fret.pv);
    });
    return success(ret);
}

static void append_capture(struct vm *pvm, struct value *pv, struct regex_capture *pcap) {
    if (!pcap) {
        return;
    }
    if (pcap->head && pcap->tail) {
        append_to_array_value(pv, alloc_string(pvm, pcap->head, pcap->tail - pcap->head));
    }
    for_each_list_element(&(pcap->subs), i, pc, append_capture(pvm, pv, pc));
}

static struct result c_match(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (argv[1]->body.type != vt_string) return failure_einval(pvm);
    struct regex_capture cap = {};
    struct value *ret;
    if (match_regex(argv[0]->body.string.base, argv[1]->body.string.base, &cap)) {
        ret = alloc_array(pvm);
        append_capture(pvm, ret, &cap);
    } else {
        ret = alloc_null(pvm);
    }
    free_regex_capture(&cap);
    return success(ret);
}

static struct result c_pop(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_array) return failure_einval(pvm);
    if (argv[0]->body.array.length == 0) return failure_einval(pvm);
    struct value *ret = argv[0]->body.array.base[--(argv[0]->body.array.length)];
    dec_ref(ret);
    return success(ret);
}

static struct result c_push(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    if (argv[0]->body.type != vt_array) return failure_einval(pvm);
    append_to_array_value(argv[0], argv[1]);
    return success(alloc_null(pvm));
}

static struct result c_reduce(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    if (argv[0]->body.type != vt_array) return failure_einval(pvm);
    if (argv[1]->body.type != vt_function && argv[1]->body.type != vt_c_function) return failure_einval(pvm);
    struct value *ret = argc >= 3 ? argv[2] : NULL;
    for_each_list_element(&(argv[0]->body.array), i, ppv, {
        if (*ppv == NULL) { /* array may have hole (NULL pointer) */
            *ppv = alloc_null(pvm); /* just patch it (create another null value will make life cycle (add/remove protection) too complicated)  */
            inc_ref(*ppv);
        }
        if (i == 0 && ret == NULL) {
            ret = *ppv;
        } else {
            struct result fret = call(pvm, argv[1], 2, (struct value * []) {ret, *ppv});
            if (!fret.ok) {
                return fret;
            }
            ret = fret.pv;
        }
    });
    if (!ret) return failure_einval(pvm); /* array is empty and no init value */
    return success(ret);
}

static char *str_replace(const char *str, const char *old, const char *new) {
    const char *p, *end;
    char *result, *dst;
    size_t oldlen, newlen, len = 0;
    if (!str || !old || !new || !*old) return NULL;
    oldlen = strlen(old);
    newlen = strlen(new);
    end = str + strlen(str);
    /* 第一遍：计算结果长度 */
    for (p = str; p < end;) {
        if ((size_t)(end - p) >= oldlen &&
            !memcmp(p, old, oldlen)) {
            if (len > (size_t) -1 - newlen) return NULL;
            len += newlen;
            p += oldlen;
        } else {
            if (len == (size_t) -1) return NULL;
            len++;
            p++;
        }
    }
    if (len == (size_t) -1) return NULL;
    result = malloc(len + 1);
    if (!result) return NULL;
    /* 第二遍：执行替换 */
    for (p = str, dst = result; p < end;) {
        if ((size_t)(end - p) >= oldlen &&
            !memcmp(p, old, oldlen)) {
            memcpy(dst, new, newlen);
            dst += newlen;
            p += oldlen;
        } else {
            *dst++ = *p++;
        }
    }
    *dst = '\0';
    return result;
}

static struct result c_replace(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 3) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (argv[1]->body.type != vt_string) return failure_einval(pvm);
    if (argv[2]->body.type != vt_string) return failure_einval(pvm);
    char *rep = str_replace(argv[0]->body.string.base, argv[1]->body.string.base, argv[2]->body.string.base);
    if (!rep) return failure_posix(pvm);
    struct value *pv = alloc_sz(pvm, rep);
    free(rep);
    return success(pv);
}

// struct _comparator_context {
// struct vm *pvm;
// struct value *func;
// };

/* mingw is also windows style */
#ifdef _WIN32
#define qsort_func qsort_s
#define comp_func(__arg_name, __arg_lhs, __arg_rhs, __arg_ctx) \
        int __arg_name(void *__arg_ctx, const void *__arg_lhs, const void *__arg_rhs)
#else
#define qsort_func qsort_r
#define comp_func(__arg_name, __arg_lhs, __arg_rhs, __arg_ctx) \
        int __arg_name(const void *__arg_lhs, const void *__arg_rhs, void *__arg_ctx)
#endif

static comp_func(def_comp, lhs, rhs, ctx) {
    struct value *plv = *((struct value **)lhs);
    struct value *prv = *((struct value **)rhs);
    /* array may have hole (NULL pointer) */
    int lrank = plv ? plv->body.type : vt_null;
    int rrank = prv ? prv->body.type : vt_null;
    int type_diff = lrank - rrank;
    if (type_diff != 0) return type_diff;
    switch (lrank) {
        case vt_null:
            return 0;
        case vt_boolean:
            return (int)plv->body.boolean - (int)prv->body.boolean;
        case vt_number:
            return (int)(plv->body.number - prv->body.number);
        case vt_string:
            return strcmp_nat(plv->body.string.base, prv->body.string.base);
        case vt_array:
            return (int)plv->body.array.length - (int)prv->body.array.length;
        case vt_object:
            return (int)plv->body.object.length - (int)prv->body.object.length;
        case vt_function:
            return (int)plv->body.function.entry - (int)prv->body.function.entry;
        case vt_c_function:
            return (int)((intptr_t)plv->body.c_function.function - (intptr_t)prv->body.c_function.function);
        default:
            posix_die(EFAULT);
    }
    return 0;
}

static struct result c_sort(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_array) return failure_einval(pvm);
    qsort_func(argv[0]->body.array.base, argv[0]->body.array.length, sizeof(struct value *), def_comp, NULL); // TODO: just use qsort?
    return success(argv[0]);
}

static struct result c_split(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (argc > 1 && argv[1]->body.type != vt_string) return failure_einval(pvm);
    if (argc == 1) {
        struct value *ret = alloc_array(pvm);
        append_to_array_value(ret, argv[0]);
        return success(ret);
    } else {
        /* DON'T use strtok, will modify source */
        char *str = argv[0]->body.string.base;
        size_t slen = argv[0]->body.string.length;
        char *delim = argv[1]->body.string.base;
        size_t dlen = argv[1]->body.string.length;
        struct value *ret = alloc_array(pvm);
        if (dlen == 0) {
            for (size_t i = 0; i < slen; i++) {
                append_to_array_value(ret, alloc_string(pvm, str + i, 1));
            }
        } else {
            char *p, *q;
            for (p = str; p < str + slen;) {
                q = strstr(p, delim);
                if (q == NULL) {
                    append_to_array_value(ret, alloc_string(pvm, p, str + slen - p));
                    break;
                } else {
                    append_to_array_value(ret, alloc_string(pvm, p, q - p));
                    p = q + dlen;
                }
            }
            if (q != NULL) {
                append_to_array_value(ret, alloc_string(pvm, NULL, 0));
            }
        }
        return success(ret);
    }
}

static struct result c_startswith(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    for (uint8_t i = 0; i < argc; i++) {
        if (argv[i]->body.type != vt_string) return failure_einval(pvm);
    }
    char *s = argv[0]->body.string.base;
    size_t slen = argv[0]->body.string.length;
    for (uint8_t i = 1; i < argc; i++) {
        char *pref = argv[i]->body.string.base;
        size_t preflen = argv[i]->body.string.length;
        if (preflen <= slen && strncmp(s, pref, preflen) == 0) {
            return success(alloc_boolean(pvm, true));
        }
    }
    return success(alloc_boolean(pvm, false));
}

// // _serialize already inuse in msvc, "'_serialize': intrinsic function, cannot be defined"
// static static struct result __serialize(struct vm *pvm, uint8_t argc, struct value **argv, enum serialized_style to) {
// if (argc < 1) return failure_einval(pvm);
// struct print_stream out = {.type = string_stream};
// js_serialize_value(&out, to, argv, 0);
// struct value *ret = js_alloc_managed(&(vm->heap), vt_string);
// ret.managed->string.base = out.base;
// ret.managed->string.length = out.length;
// ret.managed->string.capacity = out.capacity;
// return success(ret);
// }

// static struct result c_todump(struct vm *pvm, uint8_t argc, struct value **argv) {
// return __serialize(vm, argc, argv, todump_style);
// }

// static struct result c_tojson(struct vm *pvm, uint8_t argc, struct value **argv) {
// return __serialize(vm, argc, argv, tojson_style);
// }

static struct result c_tolower(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    struct value *ret = alloc_string(pvm, argv[0]->body.string.base, argv[0]->body.string.length);
    char *base = ret->body.string.base;
    for (char *p = base; p < base + ret->body.string.length; p++) {
        *p = (char)tolower(*p);
    }
    return success(ret);
}

static struct result c_tonumber(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    char *str = argv[0]->body.string.base;
    char *end;
    errno = 0; /* fix windows bug: won't reset last error such as ERANGE, linux is ok */
    double num = strtod(str, &end);
    if (errno) return failure_einval(pvm);
    if (end == str || *end != '\0') return failure_einval(pvm);
    return success(alloc_number(pvm, num));
}

static struct result c_tostring(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    struct value *ret = alloc_string(pvm, NULL, 0);
    value_to_string(&(ret->body.string), argv[0]);
    return success(ret);
}

static struct result c_toupper(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    struct value *ret = alloc_string(pvm, argv[0]->body.string.base, argv[0]->body.string.length);
    char *base = ret->body.string.base;
    for (char *p = base; p < base + ret->body.string.length; p++) {
        *p = (char)toupper(*p);
    }
    return success(ret);
}

static bool is_uri_reserved(int c) {
    static const bool reserved[] = {
        ['!' - '!'] = true,
        ['#' - '!'] = true,
        ['$' - '!'] = true,
        ['&' - '!'] = true,
        ['\'' - '!'] = true,
        ['(' - '!'] = true,
        [')' - '!'] = true,
        ['*' - '!'] = true,
        ['+' - '!'] = true,
        [',' - '!'] = true,
        ['/' - '!'] = true,
        [':' - '!'] = true,
        [';' - '!'] = true,
        ['=' - '!'] = true,
        ['?' - '!'] = true,
        ['@' - '!'] = true,
        ['[' - '!'] = true,
        [']' - '!'] = true,
    };
    int idx = c - '!';
    return idx >= 0 && idx < countof(reserved) ? reserved[idx] : false;
}

static struct result c_urlescape(struct vm *pvm, uint8_t argc, struct value **argv) {
    /*
    https://docs.python.org/3/library/urllib.parse.html#urllib.parse.quote
    https://datatracker.ietf.org/doc/html/rfc3986#section-2.2
    */
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    struct value *ret = alloc_string(pvm, NULL, 0);
    for (char *p = argv[0]->body.string.base; *p != '\0'; p++) {
        if (is_uri_reserved((unsigned char) * p)) printf_to_string(&(ret->body.string), "%%%02X", *p);
        else write_to_string(&(ret->body.string), p, 1);
    }
    return success(ret);
}

static struct value *parse_value(struct vm *pvm, struct lexer *plx, struct token *ptok) {
#define advance() do { *ptok = next_token(plx); } while (0)
    struct value *pv = NULL;
    char *unesc = NULL, *s = NULL;
    size_t unlen = 0, slen = 0;
    switch (ptok->type) {
        case tok_null:
            advance();
            return alloc_null(pvm);
        case tok_true:
            advance();
            return alloc_boolean(pvm, true);
        case tok_false:
            advance();
            return alloc_boolean(pvm, false);
        case tok_number:
            pv = alloc_number(pvm, ptok->num);
            advance();
            return pv;
        case tok_minus:
            advance();
            if (ptok->type != tok_number) {
                trace("Unexpected token type %d, minus must be followed by number", ptok->type);
                goto failed;
            }
            pv = alloc_number(pvm, -ptok->num);
            advance();
            return pv;
        case tok_string:
            if (ptok->len < 2) {
                trace("Incomplete token string");
                goto failed;
            }
            unesc = json_unescape(ptok->start + 1, ptok->len - 2, &unlen);
            if (!unesc) goto failed;
            pv = alloc_string(pvm, unesc, unlen);
            free(unesc);
            advance();
            return pv;
        case tok_l_bracket:
            pv = alloc_array(pvm);
            advance();
            if (ptok->type != tok_r_bracket) {
                for (;;) {
                    struct value *pe = parse_value(pvm, plx, ptok);
                    if (!pe) goto failed;
                    append_to_array_value(pv, pe);
                    if (ptok->type == tok_comma) {
                        advance();
                        continue;
                    } else if (ptok->type == tok_r_bracket) {
                        advance();
                        break;
                    } else {
                        trace("Unexpected token type %d, must be comma or right bracket", ptok->type);
                        goto failed;
                    }
                }
            }
            return pv;
        case tok_l_brace:
            pv = alloc_object(pvm);
            advance();
            if (ptok->type != tok_r_brace) {
                for (;;) {
                    if (ptok->type != tok_string) {
                        trace("Unexpected token type %d, object key must be string", ptok->type);
                        goto failed;
                    }
                    s = ptok->start + 1;
                    slen = ptok->len - 2;
                    advance();
                    if (ptok->type != tok_colon) {
                        trace("Unexpected token type %d, must be colon", ptok->type);
                        goto failed;
                    }
                    advance();
                    struct value *pe = parse_value(pvm, plx, ptok);
                    if (!pe) goto failed;
                    unesc = json_unescape(s, slen, &unlen);
                    if (!unesc) { reap_value(pvm, pe); goto failed; }
                    put_to_object_value_s(pvm, pv, unesc, unlen, pe);
                    free(unesc);
                    if (ptok->type == tok_comma) {
                        advance();
                        continue;
                    } else if (ptok->type == tok_r_brace) {
                        advance();
                        break;
                    } else {
                        trace("Unexpected token type %d, must be comma or right brace", ptok->type);
                        goto failed;
                    }
                }
            }
            return pv;
        default:
            trace("Unexpected token type %d", ptok->type);
            goto failed;
    }
failed:
    if (pv) reap_value(pvm, pv);
    errno = EINVAL;
    return NULL;
#undef advance
}

static struct result c_fromjson(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    struct lexer lx = {};
    lx.src = argv[0]->body.string.base;
    lx.cur = lx.src;
    safe_cast(lx.len, argv[0]->body.string.length);
    safe_cast(lx.cap, argv[0]->body.string.capacity);
    struct token tok = next_token(&lx); /* tok 起到 peek 的作用 */
    struct value *pv = parse_value(pvm, &lx, &tok);
    if (!pv) return failure_posix(pvm);
    return success(pv);
}

static bool value_to_json(struct string *pstring, struct value *pv) {
    switch (pv->body.type) {
        case vt_null:
            puts_to_string(pstring, "null");
            break;
        case vt_boolean:
            puts_to_string(pstring, pv->body.boolean ? "true" : "false");
            break;
        case vt_number:
            printf_to_string(pstring, "%g", pv->body.number);
            break;
        case vt_string:
            size_t esclen = 0;
            char *esc = json_escape(pv->body.string.base, pv->body.string.length, &esclen);
            if (!esc) return false;
            puts_to_string(pstring, "\"");
            puts_to_string(pstring, esc);
            puts_to_string(pstring, "\"");
            free(esc);
            break;
        case vt_array:
            puts_to_string(pstring, "[");
            for_each_list_element(&(pv->body.array), i, ppv, {
                if (i > 0) {
                    puts_to_string(pstring, ",");
                }
                if (*ppv) { /* array may have hole (NULL pointer) */
                    if (!value_to_json(pstring, *ppv)) return false;
                }
            });
            puts_to_string(pstring, "]");
            break;
        case vt_object:
            puts_to_string(pstring, "{");
            int i = 0;
            for_each_hash_entry(&(pv->body.object), &object_hash_config, p, {
                if (i > 0) {
                    puts_to_string(pstring, ",");
                }
                struct obj_entry *poe = (struct obj_entry *)p;
                if (!value_to_json(pstring, poe->pk)) return false;
                puts_to_string(pstring, ":");
                if (!value_to_json(pstring, poe->pv)) return false;
                i++;
            });
            puts_to_string(pstring, "}");
            break;
        default:
            break;
    }
    return true;
}

static struct result c_tojson(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    struct string s = alloc_empty_string(0);
    if (!value_to_json(&s, argv[0])) {
        free_list(&s);
        return failure_posix(pvm);
    }
    struct value *pv = alloc_sz(pvm, s.base);
    free_list(&s);
    return success(pv);
}

struct c_export stdlib_exports[] = {
    {"call", c_func, .func = c_call},
    {"endswith", c_func, .func = c_endswith},
    {"filter", c_func, .func = c_filter},
    {"gc", c_func, .func = c_gc},
    {"join", c_func, .func = c_join},
    {"length", c_func, .func = c_length},
    {"map", c_func, .func = c_map},
    {"match", c_func, .func = c_match},
    {"pop", c_func, .func = c_pop},
    {"push", c_func, .func = c_push},
    {"reduce", c_func, .func = c_reduce},
    {"replace", c_func, .func = c_replace},
    {"sort", c_func, .func = c_sort},
    {"split", c_func, .func = c_split},
    {"startswith", c_func, .func = c_startswith},
    // {"todump", c_func, .func = c_todump},
    // {"tojson", c_func, .func = c_tojson},
    {"tolower", c_func, .func = c_tolower},
    {"tonumber", c_func, .func = c_tonumber},
    {"tostring", c_func, .func = c_tostring},
    {"toupper", c_func, .func = c_toupper},
    {"urlescape", c_func, .func = c_urlescape},
    {"fromjson", c_func, .func = c_fromjson},
    {"tojson", c_func, .func = c_tojson},
    {},
};
