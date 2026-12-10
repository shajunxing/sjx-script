/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "vm.h"

static struct value *alloc_value(struct vm *pvm) {
    struct link *pn = pvm->free_values.next;
    struct value *pv = pn ? containerof(pn, struct value, node) : (struct value *)calloc(1, sizeof(struct value));
    add_to_link(&(pvm->used_values), &(pv->node));
    return pv;
}

struct value *alloc_null(struct vm *pvm) {
    struct value *pv = alloc_value(pvm);
    pv->body.type = vt_null;
    return pv;
}

struct value *alloc_boolean(struct vm *pvm, bool b) {
    struct value *pv = alloc_value(pvm);
    pv->body.type = vt_boolean;
    pv->body.boolean = b;
    return pv;
}

struct value *alloc_number(struct vm *pvm, double n) {
    struct value *pv = alloc_value(pvm);
    pv->body.type = vt_number;
    pv->body.number = n;
    return pv;
}

struct value *alloc_string(struct vm *pvm, const char *s, size_t len) {
    struct value *pv = alloc_value(pvm);
    pv->body.type = vt_string;
    alloc_list(&(pv->body.string), len + 1);
    if (s) memcpy(pv->body.string.base, s, len);
    pv->body.string.length = len;
    return pv;
}

struct value *alloc_sz(struct vm *pvm, const char *sz) {
    return alloc_string(pvm, sz, strlen(sz));
}

struct value *alloc_array(struct vm *pvm) {
    struct value *pv = alloc_value(pvm);
    pv->body.type = vt_array;
    return pv;
}

struct value *alloc_object(struct vm *pvm) {
    struct value *pv = alloc_value(pvm);
    pv->body.type = vt_object;
    return pv;
}

struct value *alloc_function(struct vm *pvm, uint32_t e) {
    struct value *pv = alloc_value(pvm);
    pv->body.type = vt_function;
    pv->body.function.entry = e;
    return pv;
}

struct value *alloc_c_function(struct vm *pvm, c_function_type *func, void *mod, c_module_destructor_type * dtor) {
    struct value *pv = alloc_value(pvm);
    pv->body.type = vt_c_function;
    pv->body.c_function.function = func;
    pv->body.c_function.module = mod;
    pv->body.c_function.module_destructor = dtor;
    return pv;
}

struct value *alloc_c_data(struct vm *pvm, void *data, c_data_destructor_type * dtor) {
    struct value *pv = alloc_value(pvm);
    pv->body.type = vt_c_data;
    pv->body.c_data.data = data;
    pv->body.c_data.destructor = dtor;
    return pv;
}

static bool value_equals(struct value *plv, struct value *prv) {
    if (plv->body.type != prv->body.type) return false;
    switch (plv->body.type) {
        case vt_null:
            return true;
        case vt_boolean:
            return plv->body.boolean == prv->body.boolean;
        case vt_number:
            /* DONT memcmp() two doubles, same value may be different memory, for example, -0 +0 */
            return plv->body.number == prv->body.number;
        case vt_string:
            // trace("\"%.*s\" vs \"%.*s\" is %s", (int)plv->body.string.length, plv->body.string.base,
            return strcmp_nat(plv->body.string.base, prv->body.string.base) == 0;
        default:
            return plv == prv;
    }
}

static size_t value_hash_code(struct value *pv) {
    switch (pv->body.type) {
        case vt_null:
            return 0;
        case vt_boolean:
            return pv->body.boolean ? 0 : 1;
        case vt_number:
            return (size_t)pv->body.number;
        case vt_string:
            size_t ret = 0;
            memcpy(&ret, pv->body.string.base, min(sizeof(size_t), pv->body.string.length));
            // trace("hash code of \"%.*s\" is %zu", (int)pv->body.string.length, pv->body.string.base, ret);
            return ret;
        default:
            return (size_t)(uintptr_t)pv;
    }
}

static bool obj_entry_equals(void *pl, void *pr) {
    struct obj_entry *ploe = (struct obj_entry *)pl;
    struct obj_entry *proe = (struct obj_entry *)pr;
    return value_equals(ploe->pk, proe->pk);
}

static size_t obj_entry_hash_code(void *ppayload) {
    struct obj_entry *poe = (struct obj_entry *)ppayload;
    return value_hash_code(poe->pk);
}

const struct hash_config object_hash_config = {
    .payload_size = sizeof(struct obj_entry),
    .equals = obj_entry_equals,
    .hash_code = obj_entry_hash_code
};

static void unref_var(struct vm *pvm, struct var *pvar);

static void free_value(struct vm *pvm, struct value *pv) {
    switch (pv->body.type) {
        case vt_string:
            free_list(&(pv->body.string));
            break;
        case vt_array:
            free_list(&(pv->body.array));
            break;
        case vt_object:
            free_list(&(pv->body.object));
            break;
        case vt_function:
            free_list(&(pv->body.function.closure));
            break;
        case vt_c_function: {
            c_function_type * cfunc = pv->body.c_function.function;
            void *mod = pv->body.c_function.module;
            c_module_destructor_type *dtor = pv->body.c_function.module_destructor;
            if (mod && dtor) {
                // trace("Freeing: f(%p) mod=%p dtor=%p", cfunc, mod, dtor);
                dtor(mod);
            }
            break;
        }
        case vt_c_data: {
            void *data = pv->body.c_data.data;
            c_data_destructor_type *dtor = pv->body.c_data.destructor;
            if (data && dtor) {
                // trace("Freeing: d(%p) dtor=%p", data, dtor);
                dtor(data);
                pv->body.c_data.data = NULL;
                /* destructor不要置空，因为它是用来判断c_data类型的 */
            } else {
                // trace("Nothing to be done: d(%p) dtor=%p", data, dtor);
            }
            break;
        }
        default:
            break;
    }
    memset(&(pv->body), 0, sizeof(pv->body));
    add_to_link(&(pvm->free_values), &(pv->node));
}

void reap_value(struct vm *pvm, struct value *pv) { /* name is from "reap zombie process" */
    if (pv->body.rc <= 0) {
        switch (pv->body.type) {
            case vt_array:
                for_each_list_element(&(pv->body.array), i, ppv, {
                    if (*ppv) { /* array may have hole (NULL pointer) */
                        unref_value(pvm, *ppv);
                    }
                });
                break;
            case vt_object:
                for_each_hash_entry(&(pv->body.object), &object_hash_config, p, {
                    struct obj_entry *poe = (struct obj_entry *)p;
                    unref_value(pvm, poe->pk);
                    unref_value(pvm, poe->pv);
                });
                break;
            case vt_function:
                /* clear closure */
                for_each_list_element(&(pv->body.function.closure), i, pvarp, {
                    unref_var(pvm, pvarp->pvar);
                });
                break;
            default:
                break;
        }
        free_value(pvm, pv);
    }
}

void unref_value(struct vm *pvm, struct value *pv) {
    dec_ref(pv);
    reap_value(pvm, pv);
}

void append_to_array_value(struct value *parr, struct value *pv) {
    push_to_list(&(parr->body.array), &pv);
    if (pv) { /* array may have hole (NULL pointer) */
        inc_ref(pv);
    }
}

// void put_to_object_value(struct value *pobj, struct value *pk, struct value *pv) {
// if (pk->body.type != vt_string) { /* semantically restrict key string only, because syntax a.b, b can only be string */
// trace("Object key must be string");
// posix_die(EINVAL);
// }
// if (!put_to_hash(&(pobj->body.object), &object_hash_config, &((struct obj_entry) {.pk = pk, .pv = pv}), NULL)) {
// posix_die(errno);
// }
// inc_ref(pk);
// inc_ref(pv);
// }

static void put_to_object_value(struct vm *pvm, struct value *pobj, struct value *pk, struct value *pv) {
    struct obj_entry oe = {};
    if (pv->body.type == vt_null) {
        delete_from_hash(&(pobj->body.object), &object_hash_config, &((struct obj_entry) {.pk = pk, .pv = pv}), &oe);
    } else {
        if (!put_to_hash(&(pobj->body.object), &object_hash_config, &((struct obj_entry) {.pk = pk, .pv = pv}), &oe)) {
            posix_die(errno);
        }
        inc_ref(pk);
        inc_ref(pv);
    }
    if (oe.pk) {
        unref_value(pvm, oe.pk);
    }
    if (oe.pv) {
        unref_value(pvm, oe.pv);
    }
}

void put_to_object_value_s(struct vm *pvm, struct value *pobj, const char *key, size_t klen, struct value *pv) {
    /* semantically restrict key string only, because syntax a.b, b can only be string */
    put_to_object_value(pvm, pobj, alloc_string(pvm, key, klen), pv);
}

void put_to_object_value_sz(struct vm *pvm, struct value *pobj, const char *key, struct value *pv) {
    /* semantically restrict key string only, because syntax a.b, b can only be string */
    put_to_object_value(pvm, pobj, alloc_sz(pvm, key), pv);
}

static void value_to_compact_string(struct string *pstring, struct value *pv) {
    switch (pv->body.type) {
        case vt_array:
            puts_to_string(pstring, "[...]");
            break;
        case vt_object:
            puts_to_string(pstring, "{...}");
            break;
        default:
            value_to_string(pstring, pv);
            break;
    }
}

void value_to_string(struct string *pstring, struct value *pv) {
    switch (pv->body.type) {
        case vt_null:
            puts_to_string(pstring, "null");
            break;
        case vt_boolean:
            puts_to_string(pstring, pv->body.boolean ? "true" : "false");
            break;
        case vt_number:
            double n = pv->body.number;
            /* 如果是整数则打印为精确的整数，杜绝科学计数法表示（很多地方需要用到整数，比如 Content-Length） */
            printf_to_string(pstring, (isfinite(n) && n == trunc(n)) ? "%.0f" : "%g", n);
            break;
        case vt_string:
            char *esc = memesc(pv->body.string.base, pv->body.string.length);
            puts_to_string(pstring, "\"");
            puts_to_string(pstring, esc);
            puts_to_string(pstring, "\"");
            free(esc);
            break;
        case vt_array:
            puts_to_string(pstring, "[");
            for_each_list_element(&(pv->body.array), i, ppv, {
                if (i > 3) {
                    printf_to_string(pstring, ", ...(%zu)", pv->body.array.length);
                    break;
                } else if (i > 0) {
                    puts_to_string(pstring, ", ");
                }
                if (*ppv) { /* array may have hole (NULL pointer) */
                    value_to_compact_string(pstring, *ppv);
                }
            });
            puts_to_string(pstring, "]");
            break;
        case vt_object:
            puts_to_string(pstring, "{");
            int i = 0;
            for_each_hash_entry(&(pv->body.object), &object_hash_config, p, {
                if (i > 3) {
                    printf_to_string(pstring, ", ...(%zu)", pv->body.object.length);
                    break;
                } else if (i > 0) {
                    puts_to_string(pstring, ", ");
                }
                struct obj_entry *poe = (struct obj_entry *)p;
                value_to_compact_string(pstring, poe->pk);
                puts_to_string(pstring, ": ");
                value_to_compact_string(pstring, poe->pv);
                i++;
            });
            puts_to_string(pstring, "}");
            break;
        case vt_function:
            printf_to_string(pstring, "f(%zu)", pv->body.function.entry);
            break;
        case vt_c_function:
            printf_to_string(pstring, "f(%p)", pv->body.c_function.function);
            break;
        case vt_c_data:
            printf_to_string(pstring, "d(%p)", pv->body.c_data.data);
            break;
        default:
            printf_to_string(pstring, "Invalid type %u", pv->body.type);
            break;
    }
}

#define iterate_stack(__arg_pvm, __arg_i, __arg_pf, __arg_statement) \
    do { \
        for_each_list_element_reverse(&((__arg_pvm)->stack), __arg_i, __arg_pf, { \
            __arg_statement; \
        }); \
    } while (0)

static struct var_scope *get_current_scope(struct vm *pvm) {
    iterate_stack(pvm, i, pf, {
        if (pf->type != sf_value) {
            return &(pf->locals);
        }
    });
    return &(pvm->globals);
}

struct var_scope *get_parent_scope(struct vm *pvm) {
    bool current_scope = false;
    iterate_stack(pvm, i, pf, {
        if (pf->type != sf_value) {
            if (!current_scope) current_scope = true;
            else return &(pf->locals);
        }
    });
    return &(pvm->globals);
}

static struct var *find_var_in_scope(struct var_scope *pvarsc, const char *str, uint8_t len) {
    char b0 = *str;
    for_each_list_element(pvarsc, i, pvarp, {
        if (len == pvarp->length && b0 == pvarp->b0) {
            if (len == 1 || memcmp(str + 1, pvarp->base + 1, len - 1) == 0) {
                return pvarp->pvar;
            }
        }
    });
    return NULL;
}

static void free_var(struct vm *pvm, struct var *pvar) {
    /* to improve performance, keep allocated string buffer here */
    pvar->body.rc = 0;
    add_to_link(&(pvm->free_vars), &(pvar->node));
}

static void unref_var(struct vm *pvm, struct var *pvar) {
    if (dec_ref(pvar) <= 0) {
        unref_value(pvm, pvar->body.pv);
        free_var(pvm, pvar);
    }
}

bool decl_var(struct vm *pvm, struct var_scope *pvarsc, const char *str, uint8_t len, struct value *pv) {
    if (find_var_in_scope(pvarsc, str, len)) {
        trace("Variable \"%.*s\" exists", (int)len, str);
        errno = EEXIST;
        return false;
    }
    /* alloc_var */
    struct link *pn = pvm->free_vars.next;
    struct var *pvar = pn ? containerof(pn, struct var, node) : (struct var *)calloc(1, sizeof(struct var));
    add_to_link(&(pvm->used_vars), &(pvar->node));
    alloc_list(&(pvar->body), len);
    memcpy(pvar->body.base, str, len);
    pvar->body.length = len;
    /* end of alloc_var */
    pvar->body.pv = pv;
    inc_ref(pv);
    push_to_list(pvarsc, &((struct var_ptr) {.b0 = *str, .base = pvar->body.base, .length = len, .pvar = pvar}));
    inc_ref(pvar);
    return true;
}

bool decl_var_sz(struct vm *pvm, struct var_scope *pvarsc, const char *sz, struct value *pv) {
    uint8_t len;
    safe_cast(len, strlen(sz));
    return decl_var(pvm, pvarsc, sz, len, pv);
}

static struct var *find_var(struct vm *pvm, const char *base, uint8_t len) {
    iterate_stack(pvm, i, pf, {
        if (pf->type == sf_value) {
            continue;
        }
        struct var *pvar = find_var_in_scope(&(pf->locals), base, len);
        if (pvar) {
            // trace("found \"%.*s\" in locals", (int)len, base);
            return pvar;
        }
        if (pf->type == sf_function_scope) {
            /* find in closure and stop iteration, no need to do more find */
            // trace("finding \"%.*s\" in closure", (int)len, base);
            return find_var_in_scope(&(pf->pv->body.function.closure), base, len);
        }
    });
    // trace("finding \"%.*s\" in globals", (int)len, base);
    return find_var_in_scope(&(pvm->globals), base, len);
}

static void add_to_closure(struct var_scope *pclosure, struct var_scope *pvarsc) {
    for_each_list_element(pvarsc, j, pvarp, {
        if (find_var_in_scope(pclosure, pvarp->base, pvarp->length)) {
            continue;
        }
        push_to_list(pclosure, pvarp);
        inc_ref(pvarp->pvar);
    });
}

static void push_value(struct vm *pvm, struct value *pv) {
    push_to_list(&(pvm->stack), &((struct stack_frame) {.type = sf_value, .pv = pv}));
    inc_ref(pv);
}

static struct stack_frame *push_scope(struct vm *pvm, uint8_t type, ...) {
    struct value *pv = 0;
    uint32_t en = 0, ex = 0;
    va_list args;
    va_start(args, type);
    switch (type) {
        case sf_function_scope:
            pv = va_arg(args, struct value *);
            ex = va_arg(args, uint32_t);
            push_to_list(&(pvm->stack), &((struct stack_frame) {.type = type, .pv = pv, .exit = ex}));
            inc_ref(pv);
            break;
        case sf_try_scope:
            ex = va_arg(args, uint32_t);
            push_to_list(&(pvm->stack), &((struct stack_frame) {.type = type, .exit = ex}));
            break;
        case sf_block_scope:
            push_to_list(&(pvm->stack), &((struct stack_frame) {.type = type}));
            break;
        case sf_loop_scope:
            en = va_arg(args, uint32_t);
            ex = va_arg(args, uint32_t);
            push_to_list(&(pvm->stack), &((struct stack_frame) {.type = type, .entry = en, .exit = ex}));
            break;
        default:
            posix_die(EINVAL);
            break;
    }
    va_end(args);
    return pvm->stack.base + pvm->stack.length - 1;
}

static struct stack_frame *peek(struct vm *pvm, uint8_t depth) {
    uint8_t stack_len = pvm->stack.length;
    if (stack_len > depth) {
        return pvm->stack.base + stack_len - 1 - depth;
    } else {
        return NULL;
    }
}

static struct value *peek_value(struct vm *pvm, uint8_t depth) {
    struct stack_frame *pf = peek(pvm, depth);
    if (pf == NULL) {
        return NULL;
    }
    if (pf->type != sf_value) {
        return NULL;
    }
    return pf->pv;
}

static void pop_raw(struct vm *pvm, uint8_t depth) {
    if (depth > pvm->stack.length) {
        depth = pvm->stack.length;
    }
    pvm->stack.length -= depth;
    memset(pvm->stack.base + pvm->stack.length, 0, sizeof(pvm->stack.base[0]) * depth);
}

/*
"pop value" has hidden risk, value's rc may be 0, and keep in-use
so standard operation procedure will be: peek value, use them, and pop stacks all together at last
if stacks have to be poped in the middle, inc_ref(pv) to add protection
*/
// static struct value *pop_value(struct vm *pvm) {
// struct stack_frame *pf = peek(pvm, 0);
// if (pf == NULL) {
// return NULL;
// }
// if (pf->type != sf_value) {
// return NULL;
// }
// struct value *pv = pf->pv;
// pop_raw(pvm, 1);
// dec_ref(pv); /* do not unref */
// return pv;
// }

static void free_stack_frame(struct vm *pvm, struct stack_frame *pf) {
    if (pf->type == sf_value) {
        unref_value(pvm, pf->pv);
    } else {
        /*
        满足这三个条件的极端情况：一、是外置模块；二、 c_data 有 dtor ；三、 dtor 调用了外置模块的成员。可能会出现：
        所有 c_function 在 c_data 之前清理掉，模块可能被卸载，那么清理 c_data 的时候调用 dtor 就会程序崩溃
        所以这里应该倒序，确保首先释放 c_data。
        当然这只是 best effort ，因为如果出现下面特殊情况，d 还是会清理失败。
        {
            let d;
            {
                import("m");
                d = ...;
            } // m被卸载
        } // 清理d失败
        还有比如gc、显式地把模块函数赋 null 等导致模块卸载的，都有可能出现此问题。
        如果给 c_data 也绑上 module handler/dtor ，行是行但data是需要高效率的
        */
        // for_each_list_element(&(pf->locals), i, pvarp, {
        // unref_var(pvm, pvarp->pvar);
        // });
        for_each_list_element_reverse(&(pf->locals), i, pvarp, {
            unref_var(pvm, pvarp->pvar);
        });
        free_list(&(pf->locals));
        if (pf->type == sf_function_scope) {
            unref_value(pvm, pf->pv);
            // trace("free_stack_frame sf_function_scope unref_value pv");
            for_each_list_element(&(pf->args), i, ppv, {
                if (*ppv) { /* array may have hole (NULL pointer) */
                    unref_value(pvm, *ppv);
                }
            });
            free_list(&(pf->args));
            // trace("free_stack_frame sf_function_scope free_list args");
        }
    }
}

static void pop(struct vm *pvm, uint8_t depth) {
    uint8_t d;
    for (d = 0; d < depth; d++) {
        struct stack_frame *pf = peek(pvm, d);
        if (pf == NULL) {
            break;
        }
        free_stack_frame(pvm, pf);
    }
    pop_raw(pvm, d);
}

static void pop_until(struct vm *pvm, uint8_t types) {
    uint8_t d;
    for (d = 0;; d++) {
        struct stack_frame *pf = peek(pvm, d);
        if (pf == NULL || (pf->type & types) != 0) {
            break;
        }
        free_stack_frame(pvm, pf);
    }
    pop_raw(pvm, d);
}

static void pop_while(struct vm *pvm, uint8_t types) {
    uint8_t d;
    for (d = 0;; d++) {
        struct stack_frame *pf = peek(pvm, d);
        if (pf == NULL || (pf->type & types) == 0) {
            break;
        }
        free_stack_frame(pvm, pf);
    }
    pop_raw(pvm, d);
}

static struct result error_raw(struct vm *pvm, struct value *pv) {
    inc_ref(pv); /* add protection */
    for (;; pop(pvm, 1)) {
        struct stack_frame *pf = peek(pvm, 0);
        if (pf == NULL) {
            dec_ref(pv);
            return failure(pv);
        } else if (pf->type == sf_function_scope && pf->exit == 0) { /* exit == 0 means script function called by c code, see call() */
            pop(pvm, 1);
            dec_ref(pv);
            return failure(pv);
        } else if (pf->type == sf_try_scope) {
            pvm->pc = pf->exit;
            pop(pvm, 1);
            push_value(pvm, pv);
            dec_ref(pv);
            return success(NULL);
        }
    }
}

#define X(type, name) [vt_##type] = name,
static char *value_type_names[] = {value_type_list};
#undef X

struct result run(struct vm *pvm) {
    /* runtime error */
#define error_v(__arg_pv) \
    do { \
        struct result __ret = error_raw(pvm, __arg_pv); \
        if (__ret.ok) { \
            goto continue_loop; \
        } else { \
            return __ret; \
        } \
    } while (0)
#define error(__arg_sz) \
    do { \
        error_v(alloc_sz(pvm, __arg_sz)); \
    } while (0)
#define read_str_8(__arg_offs, __arg_len_8) \
    do { \
        uint32_t __len; \
        read_str(pvm->pbc, &(pvm->pc), &__arg_offs, &__len); \
        if (__len > UINT8_MAX) { \
            error("Identifier name too long"); \
        } \
        __arg_len_8 = (uint8_t)__len; \
    } while (0)
#define peek_value_or_die(__arg_pv, __arg_depth) \
    do { \
        __arg_pv = peek_value(pvm, __arg_depth); \
        if (__arg_pv == NULL) { \
            posix_die(EFAULT); \
        } \
    } while (0)
#define peek_function_scope_or_die(__arg_pf, __arg_depth) \
    do { \
        __arg_pf = peek(pvm, __arg_depth); \
        if (__arg_pf == NULL || __arg_pf->type != sf_function_scope) { \
            posix_die(EFAULT); \
        } \
    } while (0)
#define add_protection(__arg_pv, __arg_statement) \
    do { \
        struct value *__pv = __arg_pv; \
        inc_ref(__pv); \
        __arg_statement; \
        dec_ref(__pv); \
    } while (0)
#define decl_bc_var(__arg_offs, __arg_len, __arg_pv) \
    decl_var(pvm, get_current_scope(pvm), (const char *)pvm->pbc->base + __arg_offs, __arg_len, __arg_pv)
#define find_bc_var(__arg_offs, __arg_len) \
    find_var(pvm, (const char *)pvm->pbc->base + __arg_offs, __arg_len)
    while (pvm->pc < pvm->pbc->length) {
        char *p = NULL;
        uint32_t offs = 0, len = 0, en = 0, ex = 0;
        uint8_t len_8 = 0, idx_8 = 0, depth_1 = 0, depth_2 = 0;
        size_t idx = 0;
        bool ok = false;
        struct stack_frame *pf = NULL, *pf_2 = NULL, frame = {};
        struct var_scope *pclosure = NULL;
        struct var *pvar = NULL;
        struct value *pv = NULL, **ppv = NULL, *pdefv = NULL, *pk = NULL, *pcontv = NULL, *plv = NULL, *prv = NULL;
        struct hash_entry_head *phe = NULL;
        struct obj_entry *poe = NULL;
        struct result ret = {};
        uint8_t op = read_u8(pvm->pbc, &(pvm->pc));
        switch (op) {
            case op_nop:
                break;
            case op_push_null:
                push_value(pvm, alloc_null(pvm));
                break;
            case op_push_true:
                push_value(pvm, alloc_boolean(pvm, true));
                break;
            case op_push_false:
                push_value(pvm, alloc_boolean(pvm, false));
                break;
            case op_push_number:
                push_value(pvm, alloc_number(pvm, read_dbl(pvm->pbc, &(pvm->pc))));
                break;
            case op_push_string:
                p = read_str(pvm->pbc, &(pvm->pc), NULL, &len);
                push_value(pvm, alloc_string(pvm, p, (size_t)len));
                break;
            case op_push_empty_array:
                push_value(pvm, alloc_array(pvm));
                break;
            case op_push_empty_object:
                push_value(pvm, alloc_object(pvm));
                break;
            case op_push_function:
                pv = alloc_function(pvm, read_u32(pvm->pbc, &(pvm->pc)));
                /* add closure */
                /* cannot exclude self, because var point to values may change */
                pclosure = &(pv->body.function.closure);
                /*
                at declare time, must add all visible vars to closure
                at run time, find var must stop at function scope because all visible vars is at it's closure
                */
                iterate_stack(pvm, i, pf, {
                    if (pf->type != sf_value) {
                        add_to_closure(pclosure, &(pf->locals));
                    } else if (pf->pv->body.type == vt_function) {
                        add_to_closure(pclosure, &(pf->pv->body.function.closure));
                        // ok = true; /* no need to iterate any more */
                        // break;
                    }
                });
                // if (!ok) {
                add_to_closure(pclosure, &(pvm->globals));
                // }
                push_value(pvm, pv);
                break;
            case op_push_try_scope:
                ex = read_u32(pvm->pbc, &(pvm->pc));
                push_scope(pvm, sf_try_scope, ex);
                break;
            case op_push_block_scope:
                push_scope(pvm, sf_block_scope);
                break;
            case op_push_loop_scope:
                en = read_u32(pvm->pbc, &(pvm->pc));
                ex = read_u32(pvm->pbc, &(pvm->pc));
                push_scope(pvm, sf_loop_scope, en, ex);
                break;
            case op_pop:
                pop(pvm, read_u8(pvm->pbc, &(pvm->pc)));
                break;
            case op_pop_while:
                pop_while(pvm, read_u8(pvm->pbc, &(pvm->pc)));
                break;
            case op_pop_until:
                pop_until(pvm, read_u8(pvm->pbc, &(pvm->pc)));
                break;
            case op_declare_variable:
                read_str_8(offs, len_8);
                peek_value_or_die(pv, 0); /* do not use pop, or if decl_bc_var failed, will leave rc=0 value in used_values */
                if (!decl_bc_var(offs, len_8, pv)) {
                    error("Variable already exists");
                }
                dec_ref(pv); /* instead of unref_value, to speedup, because pv is definitely referenced */
                pop_raw(pvm, 1);
                break;
            case op_put_variable:
                read_str_8(offs, len_8);
                pvar = find_bc_var(offs, len_8);
                if (!pvar) {
                    trace("\"%.*s\"", (int)len_8, (const char *)pvm->pbc->base + offs);
                    error("Variable not found");
                }
                peek_value_or_die(pv, 0);
                unref_value(pvm, pvar->body.pv);
                pvar->body.pv = pv;
                pop_raw(pvm, 1);
                break;
            case op_get_variable:
                read_str_8(offs, len_8);
                pvar = find_bc_var(offs, len_8);
                if (!pvar) {
                    trace("\"%.*s\"", (int)len_8, (const char *)pvm->pbc->base + offs);
                    error("Variable not found");
                }
                push_value(pvm, pvar->body.pv);
                break;
            case op_jump:
                offs = read_u32(pvm->pbc, &(pvm->pc));
                pvm->pc = offs;
                break;
            case op_jump_if_true:
            case op_jump_if_false:
                offs = read_u32(pvm->pbc, &(pvm->pc));
                peek_value_or_die(pv, 0);
                if (pv->body.type != vt_boolean) {
                    error("Not boolean");
                }
                ok = pv->body.boolean;
                if (op == op_jump_if_false) {
                    ok = !ok;
                }
                unref_value(pvm, pv);
                pop_raw(pvm, 1);
                if (ok) {
                    pvm->pc = offs;
                }
                break;
            case op_call:
                peek_value_or_die(pv, 0);
                if (pv->body.type != vt_array) {
                    error("Need array value in stack depth 0");
                }
                if (pv->body.array.length > UINT8_MAX || pv->body.array.capacity > UINT8_MAX) {
                    error("Too much arguments");
                }
                pf = peek(pvm, 1);
                if (pf == NULL || pf->type != sf_value || (pf->pv->body.type != vt_function && pf->pv->body.type != vt_c_function)) {
                    error("Need function value in stack depth 1");
                }
                /* convert stack depth 1 to function scope and prepare args */
                pf->type = sf_function_scope;
                pf->args.base = pv->body.array.base;
                pf->args.length = (uint8_t)pv->body.array.length;
                pf->args.capacity = (uint8_t)pv->body.array.capacity;
                /* pv is definitely not referred by other places, manually release it */
                memset(&(pv->body), 0, sizeof(pv->body));
                add_to_link(&(pvm->free_values), &(pv->node));
                pop_raw(pvm, 1);
                if (pf->pv->body.type == vt_function) {
                    pf->exit = pvm->pc; /* return address is always next of call */
                    /* jump to function entry */
                    pvm->pc = pf->pv->body.function.entry;
                } else {
                    ret = pf->pv->body.c_function.function(pvm, pf->args.length, pf->args.base);
                    add_protection(ret.pv, pop(pvm, 1));
                    if (ret.ok) {
                        push_value(pvm, ret.pv);
                    } else {
                        error_v(ret.pv);
                    }
                }
                break;
            case op_return:
                pv = peek_value(pvm, 0);
                if (pv == NULL) {
                    pv = alloc_null(pvm); /* if there are no return value, return NULL */
                }
                add_protection(pv, pop_until(pvm, sf_function_scope));
                if (is_list_empty(&(pvm->stack))) { /* if there are no stacks, which means 'return' outside function, exit loop */
                    // trace("op_return 1");
                    return success(pv);
                } else { /* else jump to function's exit */
                    peek_function_scope_or_die(pf, 0);
                    pvm->pc = pf->exit;
                    /* to prevent if pv is in function's argument, below pop(pvm, 2) will wrongly free value, and after it, pv is still wrongly point to this freed value. always use protection if some 'rc--' operation are before 'rc++' operation, or put 'rc--' operation in the end */
                    add_protection(pv, pop(pvm, 1));
                    if (pvm->pc == 0) { /* exit == 0 means script function called by c code, see call() */
                        // struct string s = {};
                        // value_to_string(&s, pv);
                        // trace("pv= %s, rc= %d", s.base, pv->body.rc);
                        // free_list(&s);
                        return success(pv);
                    } else {
                        push_value(pvm, pv); /* push return value */
                    }
                }
                break;
            case op_get_argument:
                idx_8 = read_u8(pvm->pbc, &(pvm->pc));
                read_str_8(offs, len_8);
                /* javascript parameters and local variables are in same scope, for example: function(a){let a;} will cause 'Identifier has already been declared' error */
                pdefv = peek_value(pvm, 0); /* default value */
                if (pdefv) {
                    peek_function_scope_or_die(pf, 1);
                } else {
                    peek_function_scope_or_die(pf, 0);
                }
                if (idx_8 < pf->args.length) {
                    pv = pf->args.base[idx_8];
                    if (pv && pv->body.type == vt_null) { /* array may have hole (NULL pointer) */
                        pv = NULL;
                    }
                }
                if (pv == NULL) {
                    pv = pdefv;
                }
                if (pv == NULL) {
                    pv = alloc_null(pvm);
                }
                if (!decl_bc_var(offs, len_8, pv)) {
                    error("Variable already exists");
                }
                if (pdefv) {
                    unref_value(pvm, pdefv);
                    pop_raw(pvm, 1);
                }
                break;
            case op_get_rest_arguments:
                idx_8 = read_u8(pvm->pbc, &(pvm->pc));
                read_str_8(offs, len_8);
                peek_function_scope_or_die(pf, 0);
                pv = alloc_array(pvm);
                for (uint8_t i = idx_8; i < pf->args.length; i++) {
                    ppv = pf->args.base + i;
                    append_to_array_value(pv, *ppv);
                }
                if (!decl_bc_var(offs, len_8, pv)) {
                    error("Variable already exists");
                }
                break;
            case op_catch:
                read_str_8(offs, len_8);
                ex = read_u32(pvm->pbc, &(pvm->pc));
                pv = peek_value(pvm, 0);
                if (pv == NULL) {
                    pvm->pc = ex;
                } else {
                    add_protection(pv, pop(pvm, 1));
                    push_scope(pvm, sf_block_scope);
                    decl_bc_var(offs, len_8, pv);
                }
                break;
            case op_throw:
                peek_value_or_die(pv, 0);
                error_v(pv);
            case op_put_member:
                peek_value_or_die(pv, 0);
                peek_value_or_die(pk, 1);
                peek_value_or_die(pcontv, 2);
                if (pcontv->body.type == vt_array) {
                    if (pk->body.type != vt_number) {
                        error("Array index must be number");
                    }
                    idx = (size_t)pk->body.number;
                    if (idx != pk->body.number) {
                        error("Array index must be positive integer");
                    }
                    get_list_element(&(pcontv->body.array), idx, ppv);
                    if (ppv && *ppv) {
                        pdefv = *ppv; /* previous value */
                    }
                    put_to_list(&(pcontv->body.array), idx, &pv);
                    inc_ref(pv);
                    if (pdefv) {
                        unref_value(pvm, pdefv);
                    }
                    pop(pvm, 2);
                } else if (pcontv->body.type == vt_object) {
                    if (pk->body.type != vt_string) { /* semantically restrict key string only, because syntax a.b, b can only be string */
                        error("Object key must be string");
                    }
                    put_to_object_value(pvm, pcontv, pk, pv);
                    // if (pv->body.type == vt_null) {
                    // delete_from_hash(&(pcontv->body.object), &object_hash_config, &((struct obj_entry) {.pk = pk, .pv = pv}), &oe);
                    // } else {
                    // if (!put_to_hash(&(pcontv->body.object), &object_hash_config, &((struct obj_entry) {.pk = pk, .pv = pv}), &oe)) {
                    // posix_die(errno);
                    // }
                    // inc_ref(pk);
                    // inc_ref(pv);
                    // }
                    // if (oe.pk) {
                    // unref_value(pvm, oe.pk);
                    // }
                    // if (oe.pv) {
                    // unref_value(pvm, oe.pv);
                    // }
                    pop(pvm, 2);
                } else {
                    error("Must be array or object");
                }
                break;
            case op_get_member:
                peek_value_or_die(pk, 0);
                peek_value_or_die(pcontv, 1);
                if (pcontv->body.type == vt_array) {
                    if (pk->body.type != vt_number) {
                        error("Array index must be number");
                    }
                    idx = (size_t)pk->body.number;
                    if (idx != pk->body.number) {
                        error("Array index must be positive integer");
                    }
                    get_list_element(&(pcontv->body.array), idx, ppv);
                    if (ppv && *ppv) { /* index may overflow or array may have hole (NULL pointer) */
                        pdefv = *ppv;
                    } else {
                        pdefv = alloc_null(pvm);
                    }
                    /* if furtunately index is also value, will pop free index/value? no, because value still exists in array */
                    /* but for example: let b = [1,2][0]; */
                    add_protection(pdefv, pop(pvm, 2));
                    push_value(pvm, pdefv);
                } else if (pcontv->body.type == vt_object) {
                    if (pk->body.type != vt_string) { /* semantically restrict key string only, because syntax a.b, b can only be string */
                        error("Object key must be string");
                    }
                    poe = (struct obj_entry *)get_from_hash(&(pcontv->body.object), &object_hash_config, &((struct obj_entry) {.pk = pk}));
                    if (poe) {
                        pdefv = poe->pv;
                    } else {
                        pdefv = alloc_null(pvm);
                    }
                    /* if furtunately index is also value, will pop free index/value? no, because value still exists in array */
                    /* but for example: let a = ({"foo":1}).foo; */
                    add_protection(pdefv, pop(pvm, 2));
                    push_value(pvm, pdefv);
                } else {
                    error("Must be array or object");
                }
                break;
            case op_append_array:
                peek_value_or_die(pv, 0);
                peek_value_or_die(pcontv, 1);
                if (pcontv->body.type != vt_array) {
                    error("Must be array");
                }
                append_to_array_value(pcontv, pv);
                pop(pvm, 1);
                break;
            case op_spread_array:
                peek_value_or_die(pv, 0);
                peek_value_or_die(pcontv, 1);
                if (pv->body.type != vt_array || pcontv->body.type != vt_array) {
                    error("Must be array");
                }
                for_each_list_element(&(pv->body.array), i, ppv, {
                    append_to_array_value(pcontv, *ppv);
                });
                pop(pvm, 1);
                break;
            case op_optional_chaining:
                peek_value_or_die(pk, 0);
                peek_value_or_die(pcontv, 1);
                if (pk->body.type != vt_string) { /* semantically restrict key string only, because syntax a.b, b can only be string */
                    error("Object key must be string");
                }
                /* js's optional chaining on array/function sucks, wtf is ?.[], i believe correct syntax will be ?[], so i won't support them */
                if (pcontv->body.type == vt_object) {
                    poe = (struct obj_entry *)get_from_hash(&(pcontv->body.object), &object_hash_config, &((struct obj_entry) {.pk = pk}));
                    if (poe) {
                        pdefv = poe->pv;
                    } else {
                        pdefv = alloc_null(pvm);
                    }
                    /* if fortunately index is also value, will pop free index/value? no, because value still exists in array */
                    /* but for example: let a = ({"foo":1})?.foo; */
                    add_protection(pdefv, pop(pvm, 2));
                    push_value(pvm, pdefv);
                } else if (pcontv->body.type == vt_null) {
                    pop(pvm, 2);
                    push_value(pvm, alloc_null(pvm));
                } else {
                    error("Must be object or null");
                }
                break;
#define ltype plv->body.type
#define rtype prv->body.type
#define lnum plv->body.number
#define rnum prv->body.number
#define lstr plv->body.string.base
#define llen plv->body.string.length
#define rstr prv->body.string.base
#define rlen prv->body.string.length
#define lbool plv->body.boolean
#define rbool prv->body.boolean
            case op_add:
            case op_lt:
            case op_le:
            case op_gt:
            case op_ge:
            case op_sub:
            case op_mul:
            case op_pow:
            case op_div:
            case op_mod:
            case op_eq:
            case op_ne:
            case op_and:
            case op_or:
                peek_value_or_die(prv, 0);
                peek_value_or_die(plv, 1);
                switch (op) {
                    case op_add:
                    case op_lt:
                    case op_le:
                    case op_gt:
                    case op_ge:
                        if (ltype == vt_number && rtype == vt_number) {
                            switch (op) {
                                case op_add:
                                    pv = alloc_number(pvm, lnum + rnum);
                                    break;
                                case op_lt:
                                    pv = alloc_boolean(pvm, lnum < rnum);
                                    break;
                                case op_le:
                                    pv = alloc_boolean(pvm, lnum <= rnum);
                                    break;
                                case op_gt:
                                    pv = alloc_boolean(pvm, lnum > rnum);
                                    break;
                                case op_ge:
                                    pv = alloc_boolean(pvm, lnum >= rnum);
                                    break;
                                default:
                                    posix_die(EFAULT);
                            }
                        } else if (ltype == vt_string && rtype == vt_string) {
                            switch (op) {
                                case op_add:
                                    pv = alloc_string(pvm, lstr, llen);
                                    write_to_string(&(pv->body.string), rstr, rlen);
                                    break;
                                case op_lt:
                                    pv = alloc_boolean(pvm, strcmp_nat(lstr, rstr) < 0);
                                    break;
                                case op_le:
                                    pv = alloc_boolean(pvm, strcmp_nat(lstr, rstr) <= 0);
                                    break;
                                case op_gt:
                                    pv = alloc_boolean(pvm, strcmp_nat(lstr, rstr) > 0);
                                    break;
                                case op_ge:
                                    pv = alloc_boolean(pvm, strcmp_nat(lstr, rstr) >= 0);
                                    break;
                                default:
                                    posix_die(EFAULT);
                            }
                        } else {
                            error("Must be number or string");
                        }
                        break;
                    case op_sub:
                    case op_mul:
                    case op_pow:
                    case op_div:
                    case op_mod:
                        if (ltype == vt_number && rtype == vt_number) {
                            switch (op) {
                                case op_sub:
                                    pv = alloc_number(pvm, lnum - rnum);
                                    break;
                                case op_mul:
                                    pv = alloc_number(pvm, lnum * rnum);
                                    break;
                                case op_pow:
                                    pv = alloc_number(pvm, pow(lnum, rnum));
                                    break;
                                case op_div:
                                    pv = alloc_number(pvm, lnum / rnum);
                                    break;
                                case op_mod:
                                    pv = alloc_number(pvm, fmod(lnum, rnum));
                                    break;
                                default:
                                    posix_die(EFAULT);
                            }
                        } else {
                            error("Must be number");
                        }
                        break;
                    case op_eq:
                        pv = alloc_boolean(pvm, value_equals(plv, prv));
                        break;
                    case op_ne:
                        pv = alloc_boolean(pvm, !value_equals(plv, prv));
                        break;
                    case op_and:
                    case op_or:
                        if (ltype == vt_boolean && rtype == vt_boolean) {
                            switch (op) {
                                case op_and:
                                    pv = alloc_boolean(pvm, lbool && rbool);
                                    break;
                                case op_or:
                                    pv = alloc_boolean(pvm, lbool || rbool);
                                    break;
                                default:
                                    posix_die(EFAULT);
                            }
                        } else {
                            error("Must be boolean");
                        }
                        break;
                    default:
                        posix_die(EFAULT);
                }
                add_protection(pv, pop(pvm, 2));
                push_value(pvm, pv);
                break;
            case op_not:
            case op_typeof:
                peek_value_or_die(plv, 0);
                switch (op) {
                    case op_not:
                        pv = alloc_boolean(pvm, !lbool);
                        break;
                    case op_typeof:
                        if (ltype < countof(value_type_names)) {
                            pv = alloc_string(pvm, value_type_names[ltype], sizeof(value_type_names[ltype]) - 1);
                        } else {
                            posix_die(EFAULT);
                        }
                        break;
                    default:
                        posix_die(EFAULT);
                }
                add_protection(pv, pop(pvm, 1));
                push_value(pvm, pv);
                break;
#undef rbool
#undef lbool
#undef rlen
#undef rstr
#undef llen
#undef lstr
#undef rnum
#undef lnum
#undef rtype
#undef ltype
            case op_dupe:
                depth_1 = read_u8(pvm->pbc, &(pvm->pc));
                pf = peek(pvm, depth_1);
                if (pf == NULL) {
                    posix_die(EFAULT);
                }
                /* copy from gc(), replace mark_var with inc_ref */
                if (pf->type == sf_value) {
                    inc_ref(pf->pv);
                } else {
                    for_each_list_element(&(pf->locals), i, pvarp, {
                        inc_ref(pvarp->pvar);
                    });
                    if (pf->type == sf_function_scope) {
                        inc_ref(pf->pv);
                        for_each_list_element(&(pf->args), i, ppv, {
                            inc_ref(*ppv);
                        });
                    }
                }
                push_to_list(&(pvm->stack), pf);
                break;
            case op_swap:
                depth_1 = read_u8(pvm->pbc, &(pvm->pc));
                depth_2 = read_u8(pvm->pbc, &(pvm->pc));
                pf = peek(pvm, depth_1);
                pf_2 = peek(pvm, depth_2);
                if (pf == NULL || pf_2 == NULL) {
                    posix_die(EFAULT);
                }
                frame = *pf;
                *pf = *pf_2;
                *pf_2 = frame;
                break;
            case op_break:
                pop_until(pvm, sf_loop_scope);
                pf = peek(pvm, 0);
                if (pf == NULL) {
                    posix_die(EFAULT);
                }
                pvm->pc = pf->exit;
                pop(pvm, 1);
                break;
            case op_continue:
                pop_until(pvm, sf_loop_scope);
                pf = peek(pvm, 0);
                if (pf == NULL) {
                    posix_die(EFAULT);
                }
                // trace("op_continue pf->entry=%u", pf->entry);
                pvm->pc = pf->entry;
                break;
            case op_for_in_next:
            case op_for_of_next:
                // trace("op_for_text");
                depth_1 = read_u8(pvm->pbc, &(pvm->pc));
                ex = read_u32(pvm->pbc, &(pvm->pc));
                pf = peek(pvm, depth_1);
                // trace("op_for_text pf->iter=%zu", pf->iter);
                idx = pf->iter;
                if (pf == NULL || pf->type != sf_loop_scope) {
                    posix_die(EFAULT);
                }
                peek_value_or_die(pcontv, 0);
                if (pcontv->body.type == vt_array) {
                    for (; idx < pcontv->body.array.length; idx++) {
                        pv = pcontv->body.array.base[idx];
                        if (pv && pv->body.type != vt_null) { /* array may have hole (NULL pointer) */
                            if (op == op_for_in_next) {
                                pv = alloc_number(pvm, (double)idx);
                            }
                            ok = true;
                            break;
                        }
                    }
                } else if (pcontv->body.type == vt_object) {
                    for (; idx < pcontv->body.object.capacity; idx++) {
                        phe = hash_entry_at(&(pcontv->body.object), &object_hash_config, idx);
                        if (phe->state == active) {
                            poe = (struct obj_entry *)phe->payload;
                            if (poe->pv->body.type != vt_null) {
                                pv = op == op_for_in_next ? poe->pk : poe->pv;
                                ok = true;
                                break;
                            }
                        }
                    }
                } else {
                    error("Must be array or object");
                }
                pf->iter = idx + 1;
                if (ok) {
                    push_value(pvm, pv);
                } else {
                    pvm->pc = ex;
                }
                break;
            default:
                error("Under construction");
                break;
        }
    continue_loop:
        (void)0;
    }
#undef find_bc_var
#undef decl_bc_var
#undef add_protection
#undef peek_function_scope_or_die
#undef peek_value_or_die
#undef read_str_8
#undef error
#undef error_v
    return success(alloc_null(pvm));
}

static void mark_var(struct var *pvar);

static void mark_value(struct value *pv) {
    if (pv->body.in_use) {
        return; // prevent repeatedly mark
    }
    pv->body.in_use = true;
    switch (pv->body.type) {
        case vt_array:
            for_each_list_element(&(pv->body.array), i, ppv, {
                if (*ppv) { /* array may have hole (NULL pointer) */
                    mark_value(*ppv);
                }
            });
            break;
        case vt_object:
            for_each_hash_entry(&(pv->body.object), &object_hash_config, p, {
                struct obj_entry *poe = (struct obj_entry *)p;
                mark_value(poe->pk);
                mark_value(poe->pv);
            });
            break;
        case vt_function:
            for_each_list_element(&(pv->body.function.closure), i, pvarp, {
                mark_var(pvarp->pvar);
            });
            break;
        default:
            break;
    }
}

static void mark_var(struct var *pvar) {
    if (pvar->body.in_use) {
        return; // prevent repeatedly mark
    }
    pvar->body.in_use = true;
    mark_value(pvar->body.pv);
}

void gc(struct vm *pvm) {
    /* vars may also have circular reference problem, for example, a function value's closure contains var pointed to self, although i haven't thought an example, i have to assume this situation may happen */
    for_each_list_element(&(pvm->globals), i, pvarp, {
        mark_var(pvarp->pvar);
    });
    iterate_stack(pvm, i, pf, {
        if (pf->type == sf_value) {
            mark_value(pf->pv);
        } else {
            for_each_list_element(&(pf->locals), i, pvarp, {
                mark_var(pvarp->pvar);
            });
            if (pf->type == sf_function_scope) {
                mark_value(pf->pv);
                for_each_list_element(&(pf->args), i, ppv, {
                    mark_value(*ppv);
                });
            }
        }
    });
    /* sweep */
    for_each_link_node(&(pvm->used_vars), pn, {
        struct var *pvar = containerof(pn, struct var, node);
        if (pvar->body.in_use) {
            pvar->body.in_use = false;
        } else {
            free_var(pvm, pvar);
        }
    });
    for_each_link_node(&(pvm->used_values), pn, {
        struct value *pv = containerof(pn, struct value, node);
        if (pv->body.in_use) {
            pv->body.in_use = false;
        } else {
            free_value(pvm, pv);
        }
    });
    /* advanced cleanup */
    // for (struct link *p = &(pvm->free_values); p != NULL; p = p->next) {
    // printf("[%p,%p,%p] -> ", p->previous, p, p->next);
    // }
    // printf("\n");
    for_each_link_node(&(pvm->free_values), pn, {
        // printf("delete %p\n", pn);
        delete_from_link(pn);
        // for (struct link *p = &(pvm->free_values); p != NULL; p = p->next) {
        // printf("[%p,%p,%p] -> ", p->previous, p, p->next);
        // }
        // printf("\n");
        struct value *pv = containerof(pn, struct value, node);
        free(pv);
    });
    for_each_link_node(&(pvm->free_vars), pn, {
        delete_from_link(pn);
        struct var *pvar = containerof(pn, struct var, node);
        free_list(&(pvar->body));
        free(pvar);
    });
    trim_list(&(pvm->stack));
}

struct result call(struct vm *pvm, struct value *pv, uint8_t argc, struct value **argv) {
    if (pv->body.type == vt_function) {
        uint8_t stack_len_bak = pvm->stack.length;
        struct stack_frame *pf = push_scope(pvm, sf_function_scope, pv, 0); /* 0 indicates script function called by c code */
        for (uint8_t i = 0; i < argc; i++) {
            push_to_list(&(pf->args), &argv[i]);
            inc_ref(argv[i]);
        }
        /* backup program counter, jump to function entry, wait for function completion */
        uint32_t pc_bak = pvm->pc;
        pvm->pc = pv->body.function.entry;
        struct result ret = run(pvm);
        pvm->pc = pc_bak;
        if (pvm->stack.length > stack_len_bak) { /* restore to backuped stack depth, TODO: this shouldn't happen */
            trace("pvm->stack.length= %u, stack_len_bak= %u, this shouldn't happen", pvm->stack.length, stack_len_bak);
            pop(pvm, pvm->stack.length - stack_len_bak);
        }
        return ret;
    } else if (pv->body.type == vt_c_function) {
        return pv->body.c_function.function(pvm, argc, argv);
    } else {
        return failure(alloc_sz(pvm, "Not a function"));
    }
}

// __attribute__((optimize("-fno-strict-aliasing"))) void decl_global_c_vars(struct vm *pvm, struct c_var_table_entry *ptab, size_t cnt) {
// struct var_scope *pvarsc = &(pvm->globals);
// for (size_t i = 0; i < cnt; i++) {
// struct c_var_table_entry *pe = ptab + i;
// struct value *pv = NULL;
// switch (pe->type) {
// case vt_number:
// pv = alloc_number(pvm, *((double *)pe->value));
// break;
// case vt_string:
// pv = alloc_string(pvm, (char *)pe->value[0], (size_t)pe->value[1]);
// break;
// case vt_c_function:
// pv = alloc_c_function(pvm, (c_function_type *)pe->value[0], NULL, NULL);
// break;
// default:
// trace("value type %d not allowed", pe->type);
// posix_die(EINVAL);
// }
// decl_var(pvm, pvarsc, pe->name, (uint8_t)strlen(pe->name), pv);
// }
// }

int run_default(struct vm *pvm) {
    struct result ret = run(pvm);
    struct string s = {};
    value_to_string(&s, ret.pv);
    if (ret.ok) {
        if (ret.pv->body.type != vt_null) trace("Result is: %s", s.base);
    } else {
        uint16_t line = 0;
        char *file_name = NULL;
        if (pvm->pdbg && search_dbg(pvm->pdbg, pvm->pc, &line, (const char **)&file_name)) {
            if (file_name) trace("Runtime error at file \"%s\" line %u: %s", file_name, line + 1, s.base);
            else trace("Runtime error at file ? line %u: %s", line + 1, s.base);
        } else trace("Runtime error: %s", s.base);
    }
    free_list(&s);
    reap_value(pvm, ret.pv);
    return ret.ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
