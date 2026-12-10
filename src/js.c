/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "compiler.h"
#include "lib.h"
#include "path.h"
#include "readline.h"
#include <locale.h>
#include <signal.h>

static void set_utf8_locale() {
    /* set utf8 locale */
#ifdef _WIN32
#define locale ".UTF-8"
#else
#define locale "C.UTF-8"
#endif
    /*
    tested: even if success, linux will set errno to 2 No such file or directory
    which will remains to following such as lexer.c strtod(), if not set errno to 0 before calling, and after calling check errno definitely mistake
    so best set errno to 0 before every call which may or may not set errno
    */
    // errno = 0;
    if (setlocale(LC_ALL, locale) == NULL) {
        trace("Failed to setlocale to UTF-8");
        exit(EXIT_FAILURE);
    }
    // trace("%s", posix_error_string());
#undef locale
#ifdef _WIN32
    if (!SetConsoleCP(CP_UTF8) || !SetConsoleOutputCP(CP_UTF8)) {
        trace("%s", windows_error_string(GetLastError()));
        exit(EXIT_FAILURE);
    }
#endif
}

#define asm_ext "s"
#define byt_ext "b"

static int repl(int argc, char *argv[]) {
    struct parser ps = {};
    struct vm vm = {.pbc = &(ps.bc), .pdbg = &(ps.dbg)};
#define src_name "repl.js"
#define asm_name "repl." asm_ext
#define byt_name "repl." byt_ext
    add_dbg_file_name(vm.pdbg, src_name);
    add_preloaded_vars(&vm, argc, argv);
    puts("SJX Script REPL. Type '/h' for help.");
    for (bool endloop = false; !endloop;) {
        char *line = readline("> ");
        if (!line) continue;
        uint32_t llen = (uint32_t)strlen(line);
        if (llen > 0) {
            if (line[0] == '/') {
                char *cmd = line + 1;
                if (strcmp(cmd, "d") == 0) {
                    printf("src len=%u cap=%u\n", ps.lx.len, ps.lx.cap);
                    printm(ps.lx.src, ps.lx.cap);
                    printf("bytecode length=%u capacity=%u\n", ps.bc.length, ps.bc.capacity);
                    printm(ps.bc.base, ps.bc.capacity);
                } else if (strcmp(cmd, "h") == 0) {
                    puts("Starting with / are built-in commands");
                    puts("  /d             show memory");
                    puts("  /h             show help");
                    puts("  /q             quit");
                    puts("  /s             show source");
                    puts("  /u             show unassemble");
                    puts("  /w             write to disk");
                } else if (strcmp(cmd, "q") == 0) {
                    puts("Bye.");
                    endloop = true;
                } else if (strcmp(cmd, "s") == 0) {
                    if (ps.lx.src) {
                        uint16_t line = 1;
                        bool new_line = false;
                        bool line_no = true;
                        for (char *p = ps.lx.src; *p != '\0'; p++) {
                            if (new_line) {
                                putchar('\n');
                                new_line = false;
                            }
                            if (line_no) {
                                printf("%5d    ", line++);
                                line_no = false;
                            }
                            if (*p == '\n') {
                                new_line = true;
                                line_no = true;
                            } else putchar(*p);
                        }
                        putchar('\n');
                    }
                } else if (strcmp(cmd, "u") == 0) {
                    print_asm(vm.pbc, vm.pdbg);
                } else if (strcmp(cmd, "w") == 0) {
                    FILE *fp = fopen(src_name, "w");
                    fwrite(ps.lx.src, 1, ps.lx.len, fp);
                    fclose(fp);
                    trace("Source written to %s", src_name);
                    fp = fopen(asm_name, "w");
                    fprint_asm(fp, vm.pbc, vm.pdbg);
                    fclose(fp);
                    trace("Assembly written to %s", asm_name);
                    fp = fopen(byt_name, "w");
                    fwrite_bin(fp, vm.pbc, vm.pdbg);
                    fclose(fp);
                    trace("Bytecode written to %s", byt_name);
                } else {
                    puts("Type /h for help.");
                }
            } else {
                uint32_t src_len_bak = ps.lx.len;
                uint32_t cur_offs_bak = (uint32_t)(ptrdiff_t)(ps.lx.cur - ps.lx.src);
                uint16_t line_bak = ps.lx.line;
                uint32_t bc_len_bak = ps.bc.length;
                uint32_t pc_bak = vm.pc;
                uint32_t newlen = ps.lx.len + llen + 1; /* append \n to line */
                if (newlen + 1 > ps.lx.cap) {
                    ps.lx.cap = newlen << 1;
                    if (newlen + 1 > ps.lx.cap) posix_die(ERANGE);
                    ps.lx.src = realloc(ps.lx.src, ps.lx.cap);
                    memset(ps.lx.src + ps.lx.len, 0, ps.lx.cap - ps.lx.len);
                    ps.lx.cur = ps.lx.src + cur_offs_bak;
                }
                memcpy(ps.lx.src + ps.lx.len, line, llen);
                ps.lx.src[ps.lx.len + llen] = '\n';
                ps.lx.len = newlen;
                bool failed = false;
                if (!parse(&ps)) {
                    trace("Syntax error at file \"%s\" line %u: %.*s",
                        src_name, ps.cur.line + 1, (int)ps.cur.len, ps.cur.start);
                    failed = true;
                } else if (run_default(&vm) == EXIT_FAILURE) {
                    /* definitely stack is cleared */
                    failed = true;
                }
                if (failed) {
                    /* rollback */
                    ps.lx.len = src_len_bak;
                    ps.lx.cur = ps.lx.src + cur_offs_bak;
                    ps.lx.line = line_bak;
                    memset(ps.lx.src + ps.lx.len, 0, ps.lx.cap - ps.lx.len);
                    ps.bc.length = bc_len_bak;
                    memset(ps.bc.base + ps.bc.length, 0, ps.bc.capacity - ps.bc.length);
                    vm.pc = pc_bak;
                }
            }
        }
        free(line);
    }
    return EXIT_SUCCESS;
#undef byt_name
#undef asm_name
#undef src_name
}

static void print_var_scope(struct vm *pvm, struct var_scope *pvarsc, int indent);

static void print_value_link(struct vm *pvm, struct link *head) {
    int i = 0;
    for_each_link_node(head, pn, {
        struct value *pv = containerof(pn, struct value, node);
        struct string s = {};
        value_to_string(&s, pv);
        printf("%4d: %p %s rc=%d\n", i++, pv, s.base, pv->body.rc);
        free_list(&s);
        if (pv->body.type == vt_function && pv->body.function.closure.length) {
            printf("        closure:\n");
            print_var_scope(pvm, &(pv->body.function.closure), 8);
        }
    });
}

static void print_var_link(struct vm *pvm, struct link *head) {
    int i = 0;
    for_each_link_node(head, pn, {
        struct var *pvar = containerof(pn, struct var, node);
        printf("%4d: %p \"%.*s\" pv=%p rc=%d\n", i++, pvar, (int)pvar->body.length, pvar->body.base, pvar->body.pv, pvar->body.rc);
    });
}

static void print_var_scope(struct vm *pvm, struct var_scope *pvarsc, int indent) {
    for_each_list_element(pvarsc, i, pvarp, {
        printf("%*s%4d: b0=\'%c\' \"%.*s\" pvar=%p\n", indent, "", i, pvarp->b0, (int)pvarp->length, pvarp->base, pvarp->pvar);
    });
}

#define X(name, ...) [sf_##name] = #name,
static char *stack_frame_type_names[] = {stack_frame_type_list};
#undef X

static void print_vm_state(struct vm *pvm) {
    printf("pc=%u\n", pvm->pc);
    printf("used_values\n");
    print_value_link(pvm, &(pvm->used_values));
    printf("free_values\n");
    print_value_link(pvm, &(pvm->free_values));
    printf("used_vars\n");
    print_var_link(pvm, &(pvm->used_vars));
    printf("free_vars\n");
    print_var_link(pvm, &(pvm->free_vars));
    printf("globals\n");
    print_var_scope(pvm, &(pvm->globals), 0);
    printf("stack length=%u capacity=%u\n", pvm->stack.length, pvm->stack.capacity);
    printm(pvm->stack.base, pvm->stack.capacity * sizeof(pvm->stack.base[0]));
    for_each_list_element(&(pvm->stack), i, pf, {
        printf("%4u: %s\n", i, stack_frame_type_names[pf->type]);
        printf("        pv=%p entry=%u, exit=%u\n", pf->pv, pf->entry, pf->exit);
        printf("        locals\n");
        print_var_scope(pvm, &(pf->locals), 8);
        printf("        args\n");
        for_each_list_element(&(pf->args), j, ppv, {
            printf("        %4u: %p\n", j, *ppv);
        });
    });
}

static struct vm *g_pvm = NULL;

static void on_interrupt(int sig) {
    print_vm_state(g_pvm);
    exit(EXIT_FAILURE);
}

int main(int argc, char *argv[]) {
    set_utf8_locale();
    enum {mod_compile, mod_exec, mod_repl} run_mode = mod_repl;
    enum {typ_text, typ_binary} src_type = typ_text;
    char *script_path = NULL;
    int script_argc = 0;
    char **script_argv = NULL;
    bool debug_mode = false;
    if (argc >= 2) {
        run_mode = mod_exec;
        for (int i = 1; i < argc; i++) {
            char *arg = argv[i];
            if (*arg != '-') {
                script_path = arg;
                script_argc = argc - i;
                script_argv = argv + i;
                break;
            }
            arg++;
            switch (*arg) {
                case 'b':
                    src_type = typ_binary;
                    break;
                case 'c':
                    run_mode = mod_compile;
                    break;
                case 'd':
                    debug_mode = true;
                    break;
                case 'h': {
                    char *base = strrchr(argv[0], '\\');
                    if (!base) base = strrchr(argv[0], '/');
                    if (!base) base = argv[0];
                    printf("Usage: %s [interpreter options] [file path [script arguments]]\n", base);
                    printf("Enter REPL interactive environment:\n");
                    printf("  %s\n", base);
                    printf("Run source file:\n");
                    printf("  %s <source file path> [script arguments]\n", base);
                    printf("Run bytecode file:\n");
                    printf("  %s -b <bytecode file path> [script arguments]\n", base);
                    printf("Compile source file:\n");
                    printf("  %s -c <source file path>\n", base);
                    printf("  Generate assembly file (.s) and bytecode file (.b) with same name in source code directory.\n");
                    printf("Show help:\n");
                    printf("  %s -h\n", base);
                    return EXIT_SUCCESS;
                    }
                default:
                    trace("Unknown option '%c'", *arg);
                    posix_die(EINVAL);
            }
        }
    }
    if (run_mode == mod_repl) return repl(argc, argv);
    if (!script_path) {trace("Missing script file"); posix_die(EINVAL);}
    struct vm vm = {};
    if (run_mode == mod_compile || (run_mode == mod_exec && src_type == typ_text)) {
        /* compile */
        struct parser ps = {};
        if (!parse_by_file_name(&ps, script_path)) posix_die(errno);
        if (run_mode == mod_compile) {
            char *sep = strrchr(script_path, '.');
            if (sep) *sep = '\0';
            char asm_path[PATH_MAX] = {};
            char bin_path[PATH_MAX] = {};
            int an = snprintf(asm_path, PATH_MAX, "%s.%s", script_path, asm_ext);
            int bn = snprintf(bin_path, PATH_MAX, "%s.%s", script_path, byt_ext);
            if (an >= PATH_MAX || an < 0 || bn >= PATH_MAX || bn < 0) {
                trace("Script name too long");
                posix_die(EINVAL);
            }
            FILE *fp = fopen(asm_path, "w");
            if (!fp) {trace("Failed to open \"%s\"", asm_path); posix_die(errno);}
            fprint_asm(fp, &(ps.bc), &(ps.dbg));
            fclose(fp);
            trace("Assembly written to \"%s\"", asm_path);
            fp = fopen(bin_path, "w");
            if (!fp) {trace("Failed to open \"%s\"", asm_path); posix_die(errno);}
            fwrite_bin(fp, &(ps.bc), &(ps.dbg));
            fclose(fp);
            trace("Bytecode written to \"%s\"", bin_path);
            return EXIT_SUCCESS;
        }
        vm = (struct vm) {.pbc = &(ps.bc), .pdbg = &(ps.dbg)};
    }
    if (run_mode == mod_exec && src_type == typ_binary) {
        struct bytecode bc = {};
        struct debug_info dbg = {};
        FILE *fp = fopen(script_path, "r");
        if (!fp) posix_die(errno);
        fread_bin(fp, &bc, &dbg);
        fclose(fp);
        vm = (struct vm) {.pbc = &bc, .pdbg = &dbg};
    }
    if (!vm.pbc) {trace("Un-initialized vm"); posix_die(ENODATA);}
    /* run */
    add_preloaded_vars(&vm, script_argc, script_argv);
    if (debug_mode) {
        printf("bytecode length=%u\n", vm.pbc->length);
        printm(vm.pbc->base, vm.pbc->length);
        printf("disassembly\n");
        print_asm(vm.pbc, vm.pdbg);
        g_pvm = &vm;
        signal(SIGINT, on_interrupt);
        int ret = run_default(&vm);
        // gc(&vm);
        print_vm_state(&vm);
        return ret;
    }
    return run_default(&vm);
}
