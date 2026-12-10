/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef SJX_LIB_H
#define SJX_LIB_H

#include "vm.h"

#define failure_posix(__arg_pvm) failure(alloc_sz(__arg_pvm, posix_error_string(errno)))
#define failure_einval(__arg_pvm) failure(alloc_sz(__arg_pvm, posix_error_string(EINVAL)))
#define failure_enametoolong(__arg_pvm) failure(alloc_sz(__arg_pvm, posix_error_string(ENAMETOOLONG)))
#ifdef _WIN32
    #define failure_win(__arg_pvm) failure(alloc_sz(__arg_pvm, windows_error_string(GetLastError())))
#endif

/* c_num_getter用于比如stdin这类无法作为静态初始化的值 error C2099: initializer is not a constant */
enum c_value_type { c_num, c_num_getter, c_sz, c_sz_getter, c_func };

struct c_export {
    char *name;
    enum c_value_type type;
    union {
        double num;
        double (*num_getter)();
        char *sz;
        char *(*sz_getter)();
        c_function_type *func;
    };
};

extern struct c_export math_exports[];
extern struct c_export os_exports[];
extern void fp_dtor(void *fp);
extern struct c_export stdio_exports[];
extern struct c_export stdlib_exports[];
#ifdef _WIN32
    extern void nt_handle_dtor(void *handle); /* lib-os 和 lib_nt 里都用到，使用 destructor 判断 c_data 类型 */
    extern struct c_export nt_exports[];
#else
    extern struct c_export unix_exports[];
#endif

extern char *exepath; /* 完整路径 */
extern char *exedir; /* 目录部分 */
extern char *exeexe; /* 文件名 */

/* 发现当前 executable image 所在位置，为了定位外置模块 */
/* 分别在 lib-nt.c 和 lib-unix.c 里实现 */
extern bool reveal_exepath(const char *arg0);

/* 分别在 lib-nt.c 和 lib-unix.c 里实现 */
extern bool import_external_module_file(struct vm *pvm, struct var_scope *pvarsc, const char *path);

shared void add_preloaded_vars(struct vm *pvm, int argc, char *argv[]);

#endif