/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "lib.h"
#include "path.h"
#include "readline.h"

char *exepath = NULL;
char *exedir = NULL;
char *exeexe = NULL;

static struct {
    char *name;
    struct c_export *exports;
} builtin_modules[] = {
    {"math", math_exports},
    {"os", os_exports},
    {"stdio", stdio_exports},
    {"stdlib", stdlib_exports},
#ifdef _WIN32
    {"nt", nt_exports},
#else
    {"unix", unix_exports},
#endif
    {},
};

static bool import_builtin_module(struct vm *pvm, struct var_scope *pvarsc, const char *name, size_t len) {
    struct c_export *exports = NULL;
    for (int i = 0; builtin_modules[i].name; i++) {
        if (strcmp(name, builtin_modules[i].name) == 0) {
            exports = builtin_modules[i].exports;
            break;
        }
    }
    if (!exports) return false;
    for (int i = 0; exports[i].name; i++) {
        switch (exports[i].type) {
            case c_num:
                decl_var_sz(pvm, pvarsc, exports[i].name, alloc_number(pvm, exports[i].num));
                break;
            case c_num_getter:
                decl_var_sz(pvm, pvarsc, exports[i].name, alloc_number(pvm, exports[i].num_getter()));
                break;
            case c_sz:
                decl_var_sz(pvm, pvarsc, exports[i].name, alloc_sz(pvm, exports[i].sz));
                break;
            case c_sz_getter:
                decl_var_sz(pvm, pvarsc, exports[i].name, alloc_sz(pvm, exports[i].sz_getter()));
                break;
            case c_func:
                decl_var_sz(pvm, pvarsc, exports[i].name, alloc_c_function(pvm, exports[i].func, NULL, NULL));
                break;
            default:
                trace("Invalid type %d of %s.%s", exports[i].type, name, exports[i].name);
                break;
        }
    }
    return true;
}

/* 从 executable image 所在目录和 PATH 里定位 */
static bool import_external_module(struct vm *pvm, struct var_scope *pvarsc, const char *name, size_t len) {
#ifdef _WIN32
    static const char *ext = ".dll";
#else
    static const char *ext = ".so";
#endif
    if (len >= (PATH_MAX - 4)) {errno = ENAMETOOLONG; return false;}
    char fqfn[PATH_MAX] = {};
    sprintf(fqfn, "%s%s", name, ext);
    if (!dirfind(fqfn, exedir) && !pathfind(fqfn, getenv("PATH"))){
        trace("File \"%s\" not found", fqfn);
        return false;
    }
    return import_external_module_file(pvm, pvarsc, fqfn);
}

static struct result import(struct vm *pvm, uint8_t argc, struct value **argv) {
    struct var_scope *locals = get_parent_scope(pvm); /* 当前 c_function stack 再往上一级 */
    for (uint8_t i = 0; i < argc; i++) {
        if (argv[i]->body.type != vt_string) return failure_einval(pvm);
        char *name = argv[i]->body.string.base;
        size_t len = argv[i]->body.string.length;
        if (!import_builtin_module(pvm, locals, name, len) && !import_external_module(pvm, locals, name, len)) {
            trace("Failed to import \"%s\"", name);
            errno = ENOENT;
            return failure_posix(pvm);
        }
    }
    return success(alloc_null(pvm));
}

static struct result input(struct vm *pvm, uint8_t argc, struct value **argv) {
    char *prompt = NULL;
    if (argc > 0) {
        if (argv[0]->body.type != vt_string) return failure_einval(pvm);
        prompt = argv[0]->body.string.base;
    }
    char *line = readline(prompt);
    if (line) {
        struct value *ret = alloc_sz(pvm, line);
        free(line);
        return success(ret);
    } else return success(alloc_null(pvm));
}

static struct result print(struct vm *pvm, uint8_t argc, struct value **argv) {
    struct string buf = {};
    for (uint8_t i = 0; i < argc; i++) {
        if (i > 0) {
            fputs(" ", stdout);
        }
        if (argv[i]->body.type == vt_string) {
            fputs(argv[i]->body.string.base, stdout);
        } else {
            value_to_string(&buf, argv[i]);
            fputs(buf.base, stdout);
            free_list(&buf);
        }
    }
    putchar('\n');
    fflush(stdout);
    return success(alloc_null(pvm));
}

void add_preloaded_vars(struct vm *pvm, int argc, char *argv[]) {
    decl_var_sz(pvm, &(pvm->globals), "argc", alloc_number(pvm, (double)argc));
    struct value *args = alloc_array(pvm);
    for (int i = 0; i < argc; i++) {
        append_to_array_value(args, alloc_sz(pvm, argv[i]));
    }
    decl_var_sz(pvm, &(pvm->globals), "argv", args);
#ifdef _WIN32
    static const char *os = "nt";
#else
    static const char *os = "unix";
#endif
    decl_var_sz(pvm, &(pvm->globals), "os", alloc_sz(pvm, os));
    if (!argv) {
        trace("Require argv");
        posix_die(errno);
    }
    reveal_exepath(argv[0]);
    decl_var_sz(pvm, &(pvm->globals), "exedir", alloc_sz(pvm, exedir));
    decl_var_sz(pvm, &(pvm->globals), "import", alloc_c_function(pvm, import, NULL, NULL));
    decl_var_sz(pvm, &(pvm->globals), "input", alloc_c_function(pvm, input, NULL, NULL));
    decl_var_sz(pvm, &(pvm->globals), "print", alloc_c_function(pvm, print, NULL, NULL));
}

