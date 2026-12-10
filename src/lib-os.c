/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "lib.h"
#include "path.h"
#include "spawn.h"
#include <time.h>

#ifdef _WIN32

// #include <direct.h> /* getcwd, chdir, mkdir, rmdir */
#include <fcntl.h> /* _O_CREAT */
#include <io.h> /* access, _access, _open */
#include <lmcons.h> /* GetUserNameA's UNLEN */
#include <sys/types.h> /* _stat */
#include <sys/stat.h> /* _stat _S_IREAD _S_IWRITE */
#include <sys/utime.h> /* _utime */
static const char *os = "windows";
static const char *pathsep = "\\";
#ifndef access
    #define access _access
#endif
// #ifndef getcwd
// #define getcwd _getcwd
// #endif
// #ifndef chdir
// #define chdir _chdir
// #endif
// #ifndef rmdir
// #define rmdir _rmdir
// #endif
#ifndef stat
    #define stat _stat
#endif

#else

#include <dirent.h>
#include <fcntl.h> /* open */
#include <pwd.h> /* getpwuid */
#include <sys/stat.h> /* mkdir */
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h> /* getcwd, chdir, rmdir, access */
#include <utime.h> /* utime */
static int _mkdir(const char *path) { /* windows have _mkdir */
    return mkdir(path, 0777);
}

#endif

static struct result c_access(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (argv[1]->body.type != vt_number) return failure_einval(pvm);
    return success(alloc_boolean(pvm, access(argv[0]->body.string.base, (int)argv[1]->body.number) == 0 ? true : false));
}

static struct result chdir_family_call(struct vm *pvm, uint8_t argc, struct value **argv, int (*func)(const char *)) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (func(argv[0]->body.string.base) != 0) return failure_posix(pvm);
    return success(alloc_null(pvm));
}

static struct result c_chdir(struct vm *pvm, uint8_t argc, struct value **argv) {
    return chdir_family_call(pvm, argc, argv, chdir);
}

static struct result c_clock(struct vm *pvm, uint8_t argc, struct value **argv) {
    return success(alloc_number(pvm, clock() * 1.0 / CLOCKS_PER_SEC));
}

static struct result c_ctime(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
    time_t t = (time_t)argv[0]->body.number;
    char *s = ctime(&t);
    return success(alloc_string(pvm, s, strlen(s) - 1)); /* remove trailing '\n' of ctime() result */
}

static struct result c_getcwd(struct vm *pvm, uint8_t argc, struct value **argv) {
    char cwd[PATH_MAX] = {};
    if (!getcwd(cwd, sizeof cwd)) return failure_posix(pvm);
    return success(alloc_sz(pvm, cwd));
}

static struct result c_errno(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc > 0) {
        if (argv[0]->body.type != vt_number) return failure_einval(pvm);
        errno = (int)argv[0]->body.number;
    }
    return success(alloc_number(pvm, (double)errno));
}

static struct result c_exit(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
    exit((int)argv[0]->body.number);
}

static struct result c_listdir(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (argv[1]->body.type != vt_function && argv[1]->body.type != vt_c_function) return failure_einval(pvm);
    struct result ret = {.ok = true};
    DIR *dr = opendir(argv[0]->body.string.base);
    if (!dr) return failure_posix(pvm);
    for (;;) {
        errno = 0;
        struct dirent *de = readdir(dr);
        if (!de) {
            if (errno) return failure_posix(pvm);
            break;
        }
        bool isdir = de->d_type == DT_DIR;
        char *filename = de->d_name;
        if (isdir && (strcmp(filename, ".") == 0 || strcmp(filename, "..") == 0)) continue;
        struct value *v_isdir = alloc_boolean(pvm, isdir);
        struct value *v_filename = alloc_sz(pvm, filename);
        ret = call(pvm, argv[1], 2, (struct value * []) {v_filename, v_isdir});
        reap_value(pvm, v_filename);
        reap_value(pvm, v_isdir);
        if (ret.ok) reap_value(pvm, ret.pv); /* successful result is useless */
        else break;
    }
    if (closedir(dr) < 0) return failure_posix(pvm);
    if (ret.ok) return success(alloc_null(pvm));
    else return ret;
}

static struct result c_mkdir(struct vm *pvm, uint8_t argc, struct value **argv) {
#ifdef _WIN32
    return chdir_family_call(pvm, argc, argv, mkdir);
#else
    return chdir_family_call(pvm, argc, argv, _mkdir);
#endif
}

/*
TODO: posix的remove是双功能的，其实是unlink删除文件和rmdir删除目录的包装，应该改一下。
而windows的posix兼容函数语焉不详，remove如果删除目录却报错EACCES，见
https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/remove-wremove?view=msvc-170
需要改为 DeleteFile 和 RemoveDirectoryA
*/

static struct result c_rmdir(struct vm *pvm, uint8_t argc, struct value **argv) {
    return chdir_family_call(pvm, argc, argv, rmdir);
}

static struct result c_remove(struct vm *pvm, uint8_t argc, struct value **argv) {
    return chdir_family_call(pvm, argc, argv, remove);
}

static struct result c_sleep(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
#ifdef _WIN32
    /* stdlib.c already has _sleep() */
    Sleep((DWORD)(argv[0]->body.number * 1000));
#else
    usleep((int)(argv[0]->body.number * 1000000));
#endif
    return success(alloc_null(pvm));
}

static struct result c_stat(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    struct stat sb;
    if (stat(argv[0]->body.string.base, &sb) != 0) {
        return failure_posix(pvm);
    }
    struct value *ret = alloc_object(pvm);
    put_to_object_value_sz(pvm, ret, "size", alloc_number(pvm, (double)sb.st_size));
    put_to_object_value_sz(pvm, ret, "atime", alloc_number(pvm, (double)sb.st_atime));
    put_to_object_value_sz(pvm, ret, "ctime", alloc_number(pvm, (double)sb.st_ctime));
    put_to_object_value_sz(pvm, ret, "mtime", alloc_number(pvm, (double)sb.st_mtime));
    put_to_object_value_sz(pvm, ret, "uid", alloc_number(pvm, (double)sb.st_uid));
    put_to_object_value_sz(pvm, ret, "gid", alloc_number(pvm, (double)sb.st_gid));
    return success(ret);
}

static struct result c_time(struct vm *pvm, uint8_t argc, struct value **argv) {
#ifdef _WIN32
    FILETIME ft = {};
    GetSystemTimeAsFileTime(&ft);
    /* https://programmerall.com/article/22032114313/ */
    double t = (double)(((unsigned long long)ft.dwLowDateTime + ((unsigned long long)ft.dwHighDateTime << 32)) / 10000000.0) - 11644473600;
#else
    struct timeval tv = {};
    gettimeofday(&tv, NULL);
    double t = tv.tv_sec + tv.tv_usec / 1000000.0;
#endif
    return success(alloc_number(pvm, t));
}

static int touch_impl(const char *path) {
#ifdef _WIN32
    int fd = _open(path, _O_CREAT, _S_IREAD | _S_IWRITE);
    if (fd < 0) return -1;
    _close(fd);
    return _utime(path, NULL);
#else
    int fd = open(path, O_CREAT, 0644);
    if (fd < 0) return -1;
    close(fd);
    return utime(path, NULL);
#endif
}

static struct result c_touch(struct vm *pvm, uint8_t argc, struct value **argv) {
    return chdir_family_call(pvm, argc, argv, touch_impl);
}

/* 不存在的返回 null */
static struct result c_getenv(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    const char *name = argv[0]->body.string.base;
#ifdef _WIN32
    WCHAR wname[NAME_MAX] = {};
    if (!u8s2u16s(name, wname, countof(wname))) return failure_posix(pvm);
    WCHAR wvalue[CMDLINE_MAX] = {};
    SetLastError(ERROR_SUCCESS); /* 必须 */
    DWORD n = GetEnvironmentVariableW(wname, wvalue, countof(wvalue));
    /* 注意 n == 0 包括空字符串的正确情况，所以不应该作为错误判断依据， MSDN 所写并不准确 */
    DWORD last_error = GetLastError();
    if (last_error) {
        if (last_error == ERROR_ENVVAR_NOT_FOUND) return success(alloc_null(pvm));
        else return failure_win(pvm);
    }
    if (n >= countof(wvalue)) {SetLastError(ERROR_INSUFFICIENT_BUFFER); return failure_win(pvm);}
    char value[CMDLINE_MAX] = {};
    if (!u16s2u8s(wvalue, value, countof(value))) return failure_posix(pvm);
    return success(alloc_sz(pvm, value));
#else
    char *value = getenv(name);
    if (value) return success(alloc_sz(pvm, value));
    else return success(alloc_null(pvm));
#endif
}

/* 设置 null 值意为删除 */
static struct result c_setenv(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    const char *name = argv[0]->body.string.base;
    const char *value = NULL;
    if (argc >= 2) {
        if (argv[1]->body.type != vt_string) return failure_einval(pvm);
        else value = argv[1]->body.string.base;
    }
#ifdef _WIN32
    WCHAR wname[NAME_MAX] = {};
    if (!u8s2u16s(name, wname, countof(wname))) return failure_posix(pvm);
    WCHAR wvalue[CMDLINE_MAX] = {};
    if (value && !u8s2u16s(value, wvalue, countof(wvalue))) return failure_posix(pvm);
    if (!SetEnvironmentVariableW(wname, value ? wvalue : NULL)) return failure_win(pvm);
    return success(alloc_null(pvm));
#else
    if ((value ? setenv(name, value, 1) : unsetenv(name)) < 0) return failure_posix(pvm);
    else return success(alloc_null(pvm));
#endif
}

static struct result c_realpath(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    char resolv[PATH_MAX] = {};
    if (!realpath(argv[0]->body.string.base, resolv)) return failure_posix(pvm);
    return success(alloc_sz(pvm, resolv));
}

static struct result c_normpath(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (argv[0]->body.string.length >= PATH_MAX) failure_enametoolong(pvm);
    char resolv[PATH_MAX] = {};
    memcpy(resolv, argv[0]->body.string.base, argv[0]->body.string.length);
    if (!normpath(resolv)) return failure_posix(pvm);
    return success(alloc_sz(pvm, resolv));
}

static struct result c_splitpath(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (argv[0]->body.string.length >= PATH_MAX) failure_enametoolong(pvm);
    char resolv[PATH_MAX] = {};
    memcpy(resolv, argv[0]->body.string.base, argv[0]->body.string.length);
    char *base = splitpath(resolv);
    if (!base) return failure_posix(pvm);
    struct value *ret = alloc_array(pvm);
    append_to_array_value(ret, alloc_sz(pvm, resolv));
    append_to_array_value(ret, alloc_sz(pvm, base));
    return success(ret);
}

static struct result c_joinpath(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (argv[0]->body.string.length >= PATH_MAX) failure_enametoolong(pvm);
    char resolv[PATH_MAX] = {};
    memcpy(resolv, argv[0]->body.string.base, argv[0]->body.string.length);
    for (uint8_t i = 1; i < argc; i++) {
        if (argv[i]->body.type != vt_string) return failure_einval(pvm);
        if (!joinpath(resolv, argv[i]->body.string.base)) return failure_posix(pvm);
    }
    return success(alloc_sz(pvm, resolv));
}

static struct result c_pathfind(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 2) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (argv[1]->body.type != vt_string) return failure_einval(pvm);
    if (argv[0]->body.string.length >= PATH_MAX) failure_enametoolong(pvm);
    char resolv[PATH_MAX] = {};
    memcpy(resolv, argv[0]->body.string.base, argv[0]->body.string.length);
    if (!pathfind(resolv, argv[1]->body.string.base)) return failure_posix(pvm);
    return success(alloc_sz(pvm, resolv));
}

static char *get_exepath_and_args(uint8_t argc, struct value **argv, char *exepath) {
    if (argc < 1) {errno = EINVAL; return NULL;}
    if (argv[0]->body.type != vt_string) {errno = EINVAL; return NULL;}
    char *exe = argv[0]->body.string.base;
    size_t exelen = argv[0]->body.string.length;
    if (exelen >= PATH_MAX) {errno = ENAMETOOLONG; return NULL;}
    char cwd[PATH_MAX] = {};
    if (!getcwd(cwd, sizeof cwd)) return NULL;
    memcpy(exepath, exe, exelen);
    if (!dirfind(exepath, cwd) && !pathfind(exepath, getenv("PATH"))) return NULL;
    char *args = NULL;
    if (argc > 1) {
        switch (argv[1]->body.type) {
            case vt_string:
                args = argv[1]->body.string.base;
                break;
            case vt_null:
                break;
            default:
                errno = EINVAL;
                break;
        }
    }
    errno = 0; /* dirfind失败会设置errno */
    return args;
}

// static struct result c_system(struct vm *pvm, uint8_t argc, struct value **argv) {
// char exepath[PATH_MAX] = {};
// char *args = get_exepath_and_args(argc, argv, exepath);
// if (errno) return failure_posix(pvm);
// trace("%s %s", exepath, args);
// int status = 0;
// pid_t pid = waitpid(spawn(exepath, args, NULL, NULL, NULL), &status, 0);
// #ifdef _WIN32
// return pid.process_id > 0 ? success(alloc_number(pvm, (double)status) : failure_win(pvm));
// #else
// return pid > 0 ? success(alloc_number(pvm, (double)WEXITSTATUS(status)) : failure_posix(pvm));
// #endif
// }

/* destructor兼做c_data的类型判断 */
static void endpoint_dtor(struct endpoint *pe) {
    if (pe->filename) free(pe->filename);
    if (pe->mode) free(pe->mode);
    free(pe);
}

static struct result c_endpoint(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
    int type = (int)argv[0]->body.number;
    char *filename = NULL, *mode = NULL;
    if (argc > 1) {
        if (argv[1]->body.type != vt_string) return failure_einval(pvm);
        filename = strdup(argv[1]->body.string.base); /* 注意值会被回收，此处必须 dupe */
    }
    if (argc > 2) {
        if (argv[2]->body.type != vt_string) return failure_einval(pvm);
        mode = strdup(argv[2]->body.string.base); /* 注意值会被回收，此处必须 dupe */
    }
    struct endpoint *pe = calloc(1, sizeof(struct endpoint));
    pe->type = type;
    pe->filename = filename;
    pe->mode = mode;
    // trace_expr("%d, %s, %s", pe->type, pe->filename, pe->mode);
    return success(alloc_c_data(pvm, pe, endpoint_dtor));
}

static struct endpoint *get_endpoint(struct value *arg) {
// if (arg->body.type != vt_array) goto einval;
// typeof(arg->body.array) arr = arg->body.array;
// if (arr.length < 1) goto einval;
// if (arr.base[0]->body.type != vt_number) goto einval;
// pe->type = (int)arr.base[0]->body.number;
// struct value **ppv = NULL;
// get_list_element(&arr, 1, ppv);
// if (ppv && *ppv) { /* index may overflow or array may have hole (NULL pointer) */
// if ((*ppv)->body.type != vt_string) goto einval;
// pe->filename = (*ppv)->body.string.base;
// }
// get_list_element(&arr, 2, ppv);
// if (ppv && *ppv) { /* index may overflow or array may have hole (NULL pointer) */
// if ((*ppv)->body.type != vt_string) goto einval;
// pe->mode = (*ppv)->body.string.base;
// }
// get_list_element(&arr, 3, ppv);
// if (ppv && *ppv) { /* index may overflow or array may have hole (NULL pointer) */
// if ((*ppv)->body.type != vt_number) goto einval;
// pe->parent = (typeof(pe->parent))(ptrdiff_t)((*ppv)->body.number);
// }
// return pe;
// einval:
// errno = EINVAL;
// return NULL;
    uint8_t vt = arg->body.type;
    if (vt == vt_null) {
        return NULL;
    } else if (vt == vt_c_data && arg->body.c_data.destructor == endpoint_dtor) {
        return (struct endpoint *)arg->body.c_data.data;
    } else {
        errno = EINVAL;
        return NULL;
    }
}

#ifdef _WIN32
void nt_handle_dtor(HANDLE handle) {
    CloseHandle(handle);
}
#endif

static struct result c_spawn(struct vm *pvm, uint8_t argc, struct value **argv) {
    char exepath[PATH_MAX] = {};
    errno = 0;
    char *args = get_exepath_and_args(argc, argv, exepath);
    if (errno) return failure_posix(pvm);
    struct endpoint *pin = NULL, *pout = NULL, *perr = NULL;
    errno = 0;
    if (argc > 2) pin = get_endpoint(argv[2]);
    if (argc > 3) pout = get_endpoint(argv[3]);
    if (argc > 4) perr = get_endpoint(argv[4]);
    if (errno) return failure_posix(pvm); /* in out err 一起检查 */
#ifdef _WIN32
    HANDLE hproc = spawn(exepath, args, pin, pout, perr);
    if (!hproc) return failure_posix(pvm);
    return success(alloc_c_data(pvm, (void *)hproc, nt_handle_dtor));
#else
    pid_t pid = spawn(exepath, args, pin, pout, perr);
    if (pid < 0) return failure_posix(pvm);
    return success(alloc_number(pvm, (double)pid));
#endif
}

static struct result c_waitpid(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
#ifdef _WIN32
    if (argv[0]->body.type != vt_c_data) return failure_einval(pvm);
    HANDLE hproc = (HANDLE)argv[0]->body.c_data.data;
    if (!hproc) return failure_einval(pvm);
    if (WaitForSingleObject(hproc, INFINITE) != WAIT_OBJECT_0) return failure_win(pvm);
    DWORD exit_code = 0;
    if (!GetExitCodeProcess(hproc, &exit_code)) return failure_win(pvm);
    return success(alloc_number(pvm, (double)exit_code));
#else
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
    pid_t pid = (pid_t)argv[0]->body.number;
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) return failure_posix(pvm);
    return success(alloc_number(pvm, (double)WEXITSTATUS(status)));
#endif
}

static struct result c_getfp(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    errno = 0;
    struct endpoint *pe = get_endpoint(argv[0]);
    if (errno) return failure_posix(pvm);
    FILE *fp = getfp(pe);
    if (!fp) return failure_posix(pvm);
    return success(alloc_c_data(pvm, fp, fp_dtor));
}

#ifdef _WIN32
    #define F_OK 0
    #define R_OK  4
    #define W_OK  2
#endif
struct c_export os_exports[] = {
    // {"os", c_sz_getter, .sz_getter = os_getter},
    // {"pathsep", c_sz_getter, .sz_getter = pathsep_getter},
    {"F_OK", c_num, .num = (double)F_OK},
    {"R_OK", c_num, .num = (double)R_OK},
    {"W_OK", c_num, .num = (double)W_OK},
#ifndef _WIN32
    {"X_OK", c_num, .num = (double)X_OK},
#endif
    {"NAME_MAX", c_num, .num = (double)NAME_MAX},
    {"PATH_MAX", c_num, .num = (double)PATH_MAX},
    {"CMDLINE_MAX", c_num, .num = (double)CMDLINE_MAX},
    {"access", c_func, .func = c_access},
    // {"basename", c_func, .func = c_basename},
    {"chdir", c_func, .func = c_chdir},
    {"clock", c_func, .func = c_clock},
    {"ctime", c_func, .func = c_ctime},
    {"getcwd", c_func, .func = c_getcwd},
    // {"dirname", c_func, .func = c_dirname},
    {"errno", c_func, .func = c_errno},
    {"exit", c_func, .func = c_exit},
    {"listdir", c_func, .func = c_listdir},
    {"mkdir", c_func, .func = c_mkdir},
    {"remove", c_func, .func = c_remove},
    {"rmdir", c_func, .func = c_rmdir},
    {"sleep", c_func, .func = c_sleep},
    {"stat", c_func, .func = c_stat},
    {"time", c_func, .func = c_time},
    {"touch", c_func, .func = c_touch},
// {"whoami", c_func, .func = c_whoami},
    {"getenv", c_func, .func = c_getenv},
    {"setenv", c_func, .func = c_setenv},
    {"realpath", c_func, .func = c_realpath},
    {"normpath", c_func, .func = c_normpath},
    {"splitpath", c_func, .func = c_splitpath},
    {"joinpath", c_func, .func = c_joinpath},
    {"pathfind", c_func, .func = c_pathfind},
    // {"system", c_func, .func = c_system},
    {"ET_FILE", c_num, .num = (double)ET_FILE},
    {"ET_PIPE", c_num, .num = (double)ET_PIPE},
    {"endpoint", c_func, .func = c_endpoint},
    {"spawn", c_func, .func = c_spawn},
    // {"WNOHANG", c_num, .num = (double)WNOHANG},
    {"waitpid", c_func, .func = c_waitpid},
    {"getfp", c_func, .func = c_getfp},
    {},
};
