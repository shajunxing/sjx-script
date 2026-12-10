/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef SJX_VM_H
#define SJX_VM_H

#include "instr.h"

struct value;

#pragma pack(push, 1)
struct var {
    struct link node;
    struct {
        char *base; /* not null terminated, because max length should be 255, and uses memcpy */
        uint8_t length;
        uint8_t capacity;
        struct value *pv;
        int rc; /* reference count */
        bool in_use;
    } body;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct var_ptr {
    char b0; /* improve searching speed */
    char *base; /* copy from var, to improve matching speed */
    uint8_t length;
    struct var *pvar;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct var_scope {
    struct var_ptr *base; /* each element is struct var_ptr, not pointer */
    uint8_t length;
    uint8_t capacity;
};
#pragma pack(pop)

/* 搜索 switch.+type 以补完 c_data */
#define value_type_list \
    X(null, "null") \
    X(boolean, "boolean") \
    X(number, "number") \
    X(string, "string") \
    X(array, "array") \
    X(object, "object") \
    X(function, "function") \
    X(c_function, "function") \
    X(c_data, "data")

#define X(type, name) vt_##type,
enum value_type { value_type_list };
#undef X

struct obj_entry {
    struct value *pk;
    struct value *pv;
};

struct vm;
struct result;

/* msvc的va_arg宏处理 va_arg(args, struct result (*)(struct vm *, uint8_t, struct value **)) 有错误，所以只能用typedef */
typedef struct result c_function_type(struct vm *pvm, uint8_t argc, struct value **argv);
typedef void c_module_destructor_type(void *);
typedef void c_data_destructor_type(void *);

#pragma pack(push, 1)
struct value {
    struct link node;
    struct {
        uint8_t type;
        union {
            bool boolean;
            double number;
            struct string string;
            struct {
                struct value **base;
                size_t length;
                size_t capacity;
            } array;
            struct hash object;
            struct {
                uint32_t entry; /* exit is NOT fixed */
                struct var_scope closure;
            } function;
            struct {
                c_function_type *function;
                void *module;
                c_module_destructor_type *module_destructor;
            } c_function;
            struct {
                void *data;
                c_data_destructor_type *destructor;
            } c_data;
        };
        int rc; /* reference count */
        bool in_use;
    } body;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct stack_frame {
    uint8_t type;
    struct value *pv;
    struct var_scope locals;
    uint32_t entry;
    uint32_t exit;
    // TODO: what if number of rest arguments exceeds UINT16MAX?
    struct {
        struct value **base;
        uint8_t length;
        uint8_t capacity;
        // uint8_t index; /* for parameter's getter operations */
    } args;
    size_t iter; // iterator for "for in/of" loop
};
#pragma pack(pop)

#pragma pack(push, 1)
struct vm {
    struct bytecode *pbc;
    struct debug_info *pdbg;
    uint32_t pc;
    struct link used_values;
    struct link free_values;
    struct link used_vars;
    struct link free_vars;
    struct var_scope globals;
    struct {
        struct stack_frame *base;
        uint8_t length;
        uint8_t capacity;
    } stack;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct result {
    bool ok;
    struct value *pv;
};
#pragma pack(pop)

#define success(__arg_pv) ((struct result){.ok = true, .pv = (__arg_pv)})
#define failure(__arg_pv) ((struct result){.ok = false, .pv = (__arg_pv)})

shared struct value *alloc_null(struct vm *pvm);
shared struct value *alloc_boolean(struct vm *pvm, bool b);
shared struct value *alloc_number(struct vm *pvm, double n);
shared struct value *alloc_string(struct vm *pvm, const char *s, size_t len);
shared struct value *alloc_sz(struct vm *pvm, const char *sz);
shared struct value *alloc_array(struct vm *pvm);
shared struct value *alloc_object(struct vm *pvm);
shared struct value *alloc_function(struct vm *pvm, uint32_t e);
shared struct value *alloc_c_function(struct vm *pvm, c_function_type *func, void *mod, c_module_destructor_type * dtor);
shared struct value *alloc_c_data(struct vm *pvm, void *data, c_data_destructor_type * dtor);
extern const struct hash_config object_hash_config;
#define inc_ref(__arg_p) (++((__arg_p)->body.rc))
#define dec_ref(__arg_p) (--((__arg_p)->body.rc))
shared void reap_value(struct vm *pvm, struct value *pv);
extern void unref_value(struct vm *pvm, struct value *pv);
extern void append_to_array_value(struct value *parr, struct value *pv);
extern void put_to_object_value_s(struct vm *pvm, struct value *pobj, const char *key, size_t klen, struct value *pv);
extern void put_to_object_value_sz(struct vm *pvm, struct value *pobj, const char *key, struct value *pv);
shared void value_to_string(struct string *pstring, struct value *pv);
extern struct var_scope *get_parent_scope(struct vm *pvm);
extern bool decl_var(struct vm *pvm, struct var_scope *pvarsc, const char *str, uint8_t len, struct value *pv);
extern bool decl_var_sz(struct vm *pvm, struct var_scope *pvarsc, const char *sz, struct value *pv);
extern struct result run(struct vm *pvm);
shared void gc(struct vm *pvm);
extern struct result call(struct vm *pvm, struct value *pv, uint8_t argc, struct value **argv);

shared int run_default(struct vm *pvm);

#endif
