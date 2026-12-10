/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "lib.h"
#include "readline.h"

#ifdef _WIN32
    #ifndef popen
        #define popen _popen
    #endif
    #ifndef pclose
        #define pclose _pclose
    #endif
#else
#endif

struct conv_spec {
    /* argument position */
    int a_idx; /* -1 means non-positional */
    /* flags */
    bool left;
    bool sign;
    bool space;
    bool alt;
    bool zero;
    /* width, precision */
    int width; /* -1 means not exists, -2 means * */
    int w_idx; /* -1 means non-positional */
    int prec; /* -1 means not exists, -2 means * */
    int p_idx; /* -1 means non-positional */
    /* length modifier */
    enum { len_none,
        len_hh,
        len_h,
        len_l,
        len_ll,
        len_j,
        len_z,
        len_t,
        len_cap_l
    } len;
    /* conversion specifier */
    char spec;
};

static int parse_number(const char **pp) {
    int n = 0;
    while (isdigit(**pp)) {
        n = n * 10 + (*(*pp)++ - '0');
    }
    return n;
}

static int printf_impl(struct vm *pvm, void *ctx, int (*writer)(void *ctx, const char *buf, size_t n), const char *fmt, uint8_t argc, struct value **argv) {
    const char *p = fmt;
    int num_written = 0;
    enum { pos_undef,
        pos_no,
        pos_yes
    } immu_pos = pos_undef,
      a_pos, w_pos, p_pos;
    int arg_idx = 0;
    while (*p) {
        if (*p != '%') {
            int nw = writer(ctx, p++, 1);
            if (nw < 0) {
                trace("Writer error: %s", posix_error_string(errno));
                return nw;
            }
            num_written += nw;
            continue;
        }
        p++; /* skip % */
        if (*p == '%') {
            int nw = writer(ctx, &((const char) {'%'}), 1);
            if (nw < 0) {
                trace("Writer error: %s", posix_error_string(errno));
                return nw;
            }
            num_written += nw;
            p++;
            continue;
        }
        struct conv_spec spec = {};
        {   /* parse conversion specification */
            /* pos_yes argument */
            if (isdigit(*p)) {
                const char *start = p;
                int n = parse_number(&p);
                if (*p == '$') {
                    if (n == 0) {
                        trace("Invalid position 0");
                        return -1;
                    }
                    spec.a_idx = n - 1;
                    p++;
                } else {
                    spec.a_idx = -1;
                    p = start;
                }
            } else {
                spec.a_idx = -1;
            }
            /* flags */
            for (;; p++) {
                if (*p == '-') {
                    spec.left = true;
                } else if (*p == '+') {
                    spec.sign = true;
                } else if (*p == ' ') {
                    spec.space = true;
                } else if (*p == '#') {
                    spec.alt = true;
                } else if (*p == '0') {
                    spec.zero = true;
                } else {
                    break;
                }
            }
            /* width */
            if (*p == '*') {
                spec.width = -2;
                p++;
                if (isdigit(*p)) {
                    int n = parse_number(&p);
                    if (*p == '$') {
                        if (n == 0) {
                            trace("Invalid position 0");
                            return -1;
                        }
                        spec.w_idx = n - 1;
                        p++;
                    } else {
                        trace("Bad format");
                        return -1;
                    }
                } else {
                    spec.w_idx = -1;
                }
            } else if (isdigit(*p)) {
                spec.width = parse_number(&p);
            } else {
                spec.width = -1;
            }
            /* precision */
            if (*p == '.') {
                p++;
                if (*p == '*') {
                    spec.prec = -2;
                    p++;
                    if (isdigit(*p)) {
                        int n = parse_number(&p);
                        if (*p == '$') {
                            spec.p_idx = n - 1;
                            p++;
                        } else {
                            trace("Bad format");
                            return -1;
                        }
                    } else {
                        spec.p_idx = -1;
                    }
                } else {
                    spec.prec = parse_number(&p);
                }
            } else {
                spec.prec = -1;
            }
            if (*p == 'h') {
                if (*++p == 'h') {
                    spec.len = len_hh;
                    p++;
                } else {
                    spec.len = len_h;
                }
            } else if (*p == 'l') {
                if (*++p == 'l') {
                    spec.len = len_ll;
                    p++;
                } else {
                    spec.len = len_l;
                }
            } else if (*p == 'j') {
                spec.len = len_j;
                p++;
            } else if (*p == 'z') {
                spec.len = len_z;
                p++;
            } else if (*p == 't') {
                spec.len = len_t;
                p++;
            } else if (*p == 'L') {
                spec.len = len_cap_l;
                p++;
            }
            /* specifier */
            spec.spec = *p++;
        }
        // printf("a_idx=%+d left=%d sign=%d space=%d alt=%d zero=%d width=%+d w_idx=%+d prec=%+d p_idx=%+d len=%d spec=%c\n",
        // spec.a_idx, spec.left, spec.sign, spec.space, spec.alt, spec.zero,
        // spec.width, spec.w_idx, spec.prec, spec.p_idx, spec.len, spec.spec);
        a_pos = spec.a_idx == -1 ? pos_no : pos_yes;
        w_pos = spec.width == -2 ? (spec.w_idx == -1 ? pos_no : pos_yes) : pos_undef;
        p_pos = spec.prec == -2 ? (spec.p_idx == -1 ? pos_no : pos_yes) : pos_undef;
        if ((a_pos == pos_no && (w_pos == pos_yes || p_pos == pos_yes)) || (a_pos == pos_yes && (w_pos == pos_no || p_pos == pos_no))) {
            trace("Positional mode must be consistent between argument, width and precision");
            return -1;
        }
        if (immu_pos == pos_undef) {
            immu_pos = a_pos;
        } else if (immu_pos != a_pos) {
            trace("Positional mode can only be determined once");
            return -1;
        }
        char fmt_frag[128] = {}; /* maximum length may be: %9223372036854775807$-+ #0*9223372036854775807$.*9223372036854775807$lld */
        {
            char *p = fmt_frag;
            *p++ = '%';
            if (spec.left) {
                *p++ = '-';
            }
            if (spec.sign) {
                *p++ = '+';
            }
            if (spec.space) {
                *p++ = ' ';
            }
            if (spec.alt) {
                *p++ = '#';
            }
            if (spec.zero) {
                *p++ = '0';
            }
            if (spec.width == -2) {
                *p++ = '*';
            } else if (spec.width >= 0) {
                p += sprintf(p, "%d", spec.width);
            }
            if (spec.prec == -2) {
                p += sprintf(p, ".*");
            } else if (spec.prec >= 0) {
                p += sprintf(p, ".%d", spec.prec);
            }
            if (spec.len == len_hh) {
                p += sprintf(p, "hh");
            } else if (spec.len == len_h) {
                *p++ = 'h';
            } else if (spec.len == len_l) {
                *p++ = 'l';
            } else if (spec.len == len_ll) {
                p += sprintf(p, "ll");
            } else if (spec.len == len_j) {
                *p++ = 'j';
            } else if (spec.len == len_z) {
                *p++ = 'z';
            } else if (spec.len == len_t) {
                *p++ = 't';
            } else if (spec.len == len_cap_l) {
                *p++ = 'L';
            }
            *p++ = spec.spec;
        }
        // puts(fmt_frag);
        struct value *parg = NULL, *pwidth = NULL, *pprec = NULL;
#define get_arg(__arg_pv, __arg_idx) \
    do { \
        typeof(__arg_idx) __idx = __arg_idx; \
        if (__idx < 0 || __idx >= argc) { \
            trace("Argument index out of bounds"); \
            return -1; \
        } \
        __arg_pv = argv[__idx]; \
    } while (0)
        if (w_pos == pos_no) {
            get_arg(pwidth, arg_idx++);
        } else if (w_pos == pos_yes) {
            get_arg(pwidth, spec.w_idx);
        }
        if (p_pos == pos_no) {
            get_arg(pprec, arg_idx++);
        } else if (p_pos == pos_yes) {
            get_arg(pprec, spec.p_idx);
        }
        if (a_pos == pos_no) {
            get_arg(parg, arg_idx++);
        } else {
            get_arg(parg, spec.a_idx);
        }
#undef get_arg
        if (pwidth && pwidth->body.type != vt_number) {
            trace("Width not number");
            return -1;
        }
        if (pprec && pprec->body.type != vt_number) {
            trace("Precision not number");
            return -1;
        }
        struct string prt_buf = {};
        int len = 0;
#define get_print_buf(__arg_fmt, __arg_val) \
    do { \
        if (pwidth) { \
            if (pprec) { \
                len = printf_to_string(&prt_buf, __arg_fmt, (int)pwidth->body.number, (int)pprec->body.number, __arg_val); \
            } else { \
                len = printf_to_string(&prt_buf, __arg_fmt, (int)pwidth->body.number, __arg_val); \
            } \
        } else { \
            if (pprec) { \
                len = printf_to_string(&prt_buf, __arg_fmt, (int)pprec->body.number, __arg_val); \
            } else { \
                len = printf_to_string(&prt_buf, __arg_fmt, __arg_val); \
            } \
        } \
    } while (0)
        if (strchr("fFeEgG", spec.spec)) {
            if (parg->body.type != vt_number) {
                trace("Argument not number");
                return -1;
            }
            get_print_buf(fmt_frag, parg->body.number);
        } else if (spec.spec == 's') {
            if (parg->body.type != vt_string) {
                trace("Argument not string");
                return -1;
            }
            get_print_buf(fmt_frag, parg->body.string.base);
        } else if (spec.spec == 'p') {
            get_print_buf(fmt_frag, parg);
        } else {
            trace("Unsupported specifier \'%c\'", spec.spec);
            return -1;
        }
#undef get_print_buf
        if (len < 0) {
            trace("printf_to_string error: %s", posix_error_string(errno));
            return len;
        }
        int nw = writer(ctx, prt_buf.base, len);
        free_list(&prt_buf);
        if (nw < 0) {
            trace("Writer error: %s", posix_error_string(errno));
            return nw;
        }
        num_written += nw;
    }
    return num_written;
}

static int file_writer(void *ctx, const char *buf, size_t n) {
    FILE *fp = (FILE *)ctx;
    size_t nw = fwrite(buf, 1, n, fp);
    if (nw == 0 && ferror(fp)) {
        return -1;
    }
    return (int)nw;
}

void fp_dtor(void *fp) {
    fclose((FILE *)fp);
}

/* 返回第一个参数 fp */
static FILE *get_fp_from_arg0(uint8_t argc, struct value **argv) {
    if (argc < 1) goto error;
    if (argv[0]->body.type != vt_c_data) goto error;
    if (!argv[0]->body.c_data.data) goto error; /* FILE * 不能为 NULL */
    /* stdin stdout stderr 的 destructor 可以是NULL */
    if (argv[0]->body.c_data.destructor && argv[0]->body.c_data.destructor != fp_dtor) goto error;
    return (FILE *)(argv[0]->body.c_data.data);
error:
    errno = EINVAL;
    return NULL;
}

static struct result c_fclose(struct vm *pvm, uint8_t argc, struct value **argv) {
    FILE *fp = get_fp_from_arg0(argc, argv);
    if (!fp) {trace("Nothing to fclose"); goto end;}
    int ret = fclose(fp);
    argv[0]->body.c_data.data = NULL; /* 务必置空 */
    if (ret == EOF) trace("fclose error: %s", posix_error_string(errno));
end:
    return success(alloc_null(pvm)); /* 资源释放函数永不抛出异常 */
}

static struct result c_fopen(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2 || argv[0]->body.type != vt_string || argv[1]->body.type != vt_string) {
        return failure_einval(pvm);
    }
    char *filename = argv[0]->body.string.base;
    char *mode = argv[1]->body.string.base;
    /* 我的脚本引擎面向utf8文本，binary mode会造成换行符混乱 */
    if (strchr(mode, 'b')) {trace("Binary mode is not supported"); return failure_einval(pvm);}
    FILE *fp = fopen(filename, mode);
    if (!fp) return failure_posix(pvm);
    return success(alloc_c_data(pvm, fp, fp_dtor));
}

static struct result c_fprintf(struct vm *pvm, uint8_t argc, struct value **argv) {
    FILE *fp = get_fp_from_arg0(argc, argv);
    if (!fp) return failure_posix(pvm);
    if (argc < 2 || argv[1]->body.type != vt_string) return failure_einval(pvm);
    const char *fmt = argv[1]->body.string.base;
    int num_written = printf_impl(pvm, fp, file_writer, fmt, argc - 2, argv + 2);
    if (num_written < 0) return failure_einval(pvm);
    return success(alloc_number(pvm, (double)num_written));
}

static struct result c_fread(struct vm *pvm, uint8_t argc, struct value **argv) {
    FILE *fp = get_fp_from_arg0(argc, argv);
    if (!fp) return failure_posix(pvm);
    struct value *ret = alloc_string(pvm, NULL, 0);
    fread_to_string(&(ret->body.string), fp);
    return success(ret);
}

/*
不提供fgets，因为其保留换行符是因为c只能定长缓冲区，对我没意义
也不提供fputs，因为如果不自动添加换行符，那么跟fwrite功能重复，如果自动添加，那么原文本最后一行没换行怎么办？自动添加就破坏了一致性。
*/

static struct result c_freadline(struct vm *pvm, uint8_t argc, struct value **argv) {
    FILE *fp = get_fp_from_arg0(argc, argv);
    if (!fp) return failure_posix(pvm);
    struct value *ret = alloc_string(pvm, NULL, 0);
    if (freadline_to_string(&(ret->body.string), fp) != EOF) return success(ret);
    else {
        reap_value(pvm, ret);
        return success(alloc_null(pvm));
    }
}

// static struct result c_freadlines(struct vm *pvm, uint8_t argc, struct value **argv) {
// FILE *fp = get_fp_from_arg0(argc, argv);
// if (!fp) return failure_posix(pvm);
// if (argc < 2) return failure_einval(pvm);
// if (argv[1]->body.type != vt_function && argv[1]->body.type != vt_c_function) return failure_einval(pvm);
// struct string line = {};
// struct result ret = {.ok = true};
// while (freadline_to_string(&line, fp) != EOF) {
// struct value *v_line = alloc_string(pvm, line.base, line.length);
// ret = call(pvm, argv[1], 1, (struct value * []) {v_line});
// reap_value(pvm, v_line);
// if (ret.ok) reap_value(pvm, ret.pv); /* successful result is useless */
// else break;
// clear_list(&line);
// }
// free_list(&line);
// if (ret.ok) return success(alloc_null(pvm));
// else return ret;
// }

static struct result c_fwrite(struct vm *pvm, uint8_t argc, struct value **argv) {
    FILE *fp = get_fp_from_arg0(argc, argv);
    if (!fp) return failure_posix(pvm);
    size_t nwritten = fwrite(argv[1]->body.string.base, 1, argv[1]->body.string.length, fp);
    if (nwritten < argv[1]->body.string.length) return failure_posix(pvm);
    return success(alloc_number(pvm, (double)nwritten));
}

// static struct result c_printf(struct vm *pvm, uint8_t argc, struct value **argv) {
// if (argc < 1 || argv[0]->body.type != vt_string) {
// return failure_einval(pvm);
// }
// const char *fmt = argv[0]->body.string.base;
// int num_written = printf_impl(pvm, stdout, file_writer, fmt, argc - 1, argv + 1);
// if (num_written < 0) return failure_einval(pvm);
// return success(alloc_number(pvm, (double)num_written));
// }

static int string_writer(void *ctx, const char *buf, size_t n) {
    struct string *pstring = (struct string *)ctx;
    return (int)write_to_string(pstring, buf, n);
}

static struct result c_sprintf(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1 || argv[0]->body.type != vt_string) {
        return failure_einval(pvm);
    }
    const char *fmt = argv[0]->body.string.base;
    struct value *pv = alloc_string(pvm, NULL, 0);
    int num_written = printf_impl(pvm, &(pv->body.string), string_writer, fmt, argc - 1, argv + 1);
    if (num_written < 0) {
        reap_value(pvm, pv);
        return failure_einval(pvm);
    } else {
        return success(pv);
    }
}

static struct result c_stdin(struct vm *pvm, uint8_t argc, struct value **argv) {
    return success(alloc_c_data(pvm, stdin, NULL)); /* dtor 置空，确保回收时不关闭 */
}

static struct result c_stdout(struct vm *pvm, uint8_t argc, struct value **argv) {
    return success(alloc_c_data(pvm, stdout, NULL)); /* dtor 置空，确保回收时不关闭 */
}

static struct result c_stderr(struct vm *pvm, uint8_t argc, struct value **argv) {
    return success(alloc_c_data(pvm, stderr, NULL)); /* dtor 置空，确保回收时不关闭 */
}

static struct result c_fseek(struct vm *pvm, uint8_t argc, struct value **argv) {
    FILE *fp = get_fp_from_arg0(argc, argv);
    if (!fp) return failure_posix(pvm);
    if (argc < 3) return failure_einval(pvm);
    if (argv[1]->body.type != vt_number) return failure_einval(pvm);
    long offset = (long)argv[1]->body.number;
    if (argv[2]->body.type != vt_number) return failure_einval(pvm);
    long whence = (long)argv[2]->body.number;
    if (fseek(fp, offset, whence) != 0) return failure_posix(pvm);
    return success(alloc_null(pvm));
}

static struct result c_ftell(struct vm *pvm, uint8_t argc, struct value **argv) {
    FILE *fp = get_fp_from_arg0(argc, argv);
    if (!fp) return failure_posix(pvm);
    long offset = ftell(fp);
    if (offset < 0) return failure_posix(pvm);
    return success(alloc_number(pvm, (double)offset));
}

struct c_export stdio_exports[] = {
    {"fclose", c_func, .func = c_fclose},
    // {"fcloseall", c_func, .func = c_fcloseall},
    {"fopen", c_func, .func = c_fopen},
    {"fprintf", c_func, .func = c_fprintf},
    {"fread", c_func, .func = c_fread},
    {"freadline", c_func, .func = c_freadline},
    // {"freadlines", c_func, .func = c_freadlines},
    {"fwrite", c_func, .func = c_fwrite},
    // {"printf", c_func, .func = c_printf},
    {"sprintf", c_func, .func = c_sprintf},
    {"stdin", c_func, .func = c_stdin},
    {"stdout", c_func, .func = c_stdout},
    {"stderr", c_func, .func = c_stderr},
    {"SEEK_SET", c_num, .num = (double)SEEK_SET},
    {"SEEK_CUR", c_num, .num = (double)SEEK_CUR},
    {"SEEK_END", c_num, .num = (double)SEEK_END},
    {"fseek", c_func, .func = c_fseek},
    {"ftell", c_func, .func = c_ftell},
    {},
};