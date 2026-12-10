/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#ifdef _WIN32

#include "path.h"
#include "spawn.h"
#include <io.h>
#include <fcntl.h> /* _O_TEXT */

static HANDLE close_handle(PHANDLE ph) {
    if (ph && *ph) {
        CloseHandle(*ph);
        *ph = NULL;
    }
    return NULL;
}

static HANDLE dupe_handle(HANDLE src) {
    if (src == NULL || src == INVALID_HANDLE_VALUE) {
        trace("Invalid src");
        return NULL;
    }
    HANDLE hproc = GetCurrentProcess();
    HANDLE dup = NULL;
    if (!DuplicateHandle(hproc, src, hproc, &dup, 0, TRUE, DUPLICATE_SAME_ACCESS)) {
        trace("Failed to dupe");
        return NULL;
    }
    return dup;
}

static void close_endpoint(struct endpoint *pe) {
    if (pe) close_handle(&pe->parent);
}

/* 无论 endpoint 如何配置，即使pe为NULL，返回值始终是“应该传给子进程的 HANDLE” */
static HANDLE init_endpoint(struct endpoint *pe, DWORD d) {
    if (d != STD_INPUT_HANDLE && d != STD_OUTPUT_HANDLE && d != STD_ERROR_HANDLE) {
        trace("Must be one of STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE");
        errno = EINVAL;
        return NULL;
    }
    if (pe) {
        SECURITY_ATTRIBUTES sa = {.nLength = sizeof(sa), .bInheritHandle = TRUE};
        switch (pe->type) {
            /* et_null删掉，合并到et_file，filename直接指定"NUL"就是了 */
            // case et_null:
            // if (pe->filename) { /* 防止覆盖已存在的filename，如果它是动态分配的话就会内存泄漏 */
            // trace("Cannot re-assign pe->filename");
            // errno = EINVAL;
            // return NULL;
            // }
            // pe->filename = "NUL";
            // /* fall through */
            case ET_FILE:
                if (pe->parent) {
                    trace("Abnormal state");
                    errno = EINVAL;
                    return NULL;
                }
                /*
                | `dwCreationDisposition` | 文件不存在 | 文件已经存在             |
                | ----------------------- | ----- | ------------------ |
                | `CREATE_ALWAYS`         | 创建    | **截断为 0 字节，然后重新写** |
                | `OPEN_ALWAYS`           | 创建    | **保持原内容，不截断**      |
                | `CREATE_NEW`            | 创建    | 失败                 |
                | `OPEN_EXISTING`         | 失败    | 打开，不截断             |
                | `TRUNCATE_EXISTING`     | 失败    | 截断为 0 字节           |
                */
                /* FILE_APPEND_DATA意为允许写文件，但写入位置必须是文件末尾。注意与SetFilePointer(FILE_END)的语义区别 */
                static const struct {
                    char *mode[2]; /* ""表示默认值 */
                    DWORD allowed[3];
                    DWORD access;
                    DWORD creation;
                } mode_tab[] = {
                    {{"r", ""}, {STD_INPUT_HANDLE}, GENERIC_READ, OPEN_EXISTING},
                    {{"w", ""}, {STD_OUTPUT_HANDLE, STD_ERROR_HANDLE}, GENERIC_WRITE, CREATE_ALWAYS},
                    {{"a"}, {STD_OUTPUT_HANDLE, STD_ERROR_HANDLE}, FILE_APPEND_DATA, OPEN_ALWAYS},
                    {{"r+"}, {STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE}, GENERIC_READ | GENERIC_WRITE, OPEN_EXISTING},
                    {{"w+"}, {STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE}, GENERIC_READ | GENERIC_WRITE, CREATE_ALWAYS},
                    {{"a+"}, {STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE}, GENERIC_READ | FILE_APPEND_DATA, OPEN_ALWAYS},
                };
                char *m = pe->mode ? pe->mode : "";
                typeof(mode_tab[0]) *p_matched = NULL;
                for (int i = 0; i < countof(mode_tab); i++) {
                    typeof(mode_tab[0]) *p = mode_tab + i;
                    bool m_matched = false, d_matched = false;
                    for (int j = 0; j < countof(p->mode); j++) {
                        if (p->mode[j] && strcmp(m, p->mode[j]) == 0) {m_matched = true; break;}
                    }
                    for (int j = 0; j < countof(p->allowed); j++) {
                        if (d == p->allowed[j]) {d_matched = true; break;}
                    }
                    if (m_matched && d_matched) {p_matched = p; break;}
                }
                if (!p_matched) {
                    trace("No matched in mode_tab \"%s\"", pe->mode);
                    errno = EINVAL;
                    return NULL;
                }
                if (!pe->filename) {
                    trace("Missing filename");
                    errno = EINVAL;
                    return NULL;
                }
                /* TODO: 改成 CreateFileW */
                HANDLE file = CreateFileA(pe->filename,
                        p_matched->access,
                        FILE_SHARE_READ, &sa,
                        p_matched->creation,
                        0, NULL);
                if (file == INVALID_HANDLE_VALUE) {
                    trace("Failed to open file \"%s\"", pe->filename);
                    return NULL;
                }
                return file;
            case ET_PIPE:
                HANDLE child = NULL;
                if (pe->parent) { /* pe已经被调用过spawn一次了，那么这次应该传递给子进程的应该是parent，也就是pipe的另一端 */
                    child = pe->parent; /* 转入child，以适配spawn的cleanup，且语义更明确 */
                    pe->parent = NULL;
                    pe->mode = NULL;
                    if (SetHandleInformation(child, HANDLE_FLAG_INHERIT, 1)) {
                        return child;
                    }
                    trace("Failed to set pipe inheritance");
                    return close_handle(&child);
                }
                PHANDLE pread = d == STD_INPUT_HANDLE ? &child : &pe->parent;
                PHANDLE pwrite = d == STD_INPUT_HANDLE ? &pe->parent : &child;
                if (CreatePipe(pread, pwrite, &sa, 0)) {
                    if (SetHandleInformation(pe->parent, HANDLE_FLAG_INHERIT, 0)) {
                        pe->mode = d == STD_INPUT_HANDLE ? "wt" : "rt";
                        return child;
                    }
                    trace("Failed to set pipe inheritance");
                    close_handle(&pe->parent);
                    close_handle(&child);
                }
                trace("Failed to create pipe");
                pe->parent = NULL; /* CreatePipe很特殊，如果失败，可能会写入不确定内容 */
                return (child = NULL);
            default:
                trace("Invalid endpoint type %d", pe->type);
                errno = EINVAL;
                return NULL;
        }
    }
    /*
    fallback: inherit parent stdio
    创建一个可继承的副本，可确保父进程CreateProcessA之后能安全关闭
    */
    return dupe_handle(GetStdHandle(d));
}

HANDLE spawn(const char *exe, const char *args, struct endpoint *pin, struct endpoint *pout, struct endpoint *perr) {
    HANDLE hproc = NULL;
    STARTUPINFOW si = {};
    PROCESS_INFORMATION pi = {};
    HANDLE hin = NULL, hout = NULL, herr = NULL;
    if (!exe) {errno = EINVAL; goto error;}
    WCHAR wexe[PATH_MAX] = {};
    if (!u8s2u16s(exe, wexe, countof(wexe))) goto error;
    WCHAR wcmd[CMDLINE_MAX] = {}; /* CreateProcess 两个参数都不是 const 的，也就是允许修改，所以 wcmd 不能指向 wexe */
    char cmd[CMDLINE_MAX] = {};
    int n = snprintf(cmd, countof(cmd), "\"%s\"%s%s", exe, args ? " " : "", args ? args : "");
    if (n < 0 || n >= countof(cmd)) {errno = ENAMETOOLONG; goto error;}
    if (!u8s2u16s(cmd, wcmd, countof(wcmd))) goto error;
    /*
    注意NULL句柄传递给子进程，结果不可预知，
    比如我测试把一个不存在的文件作为stdin传递给cmd，cmd会在打印玩版权信息后退出，估计检测到了无效的stdin
    */
    hin = init_endpoint(pin, STD_INPUT_HANDLE);
    hout = init_endpoint(pout, STD_OUTPUT_HANDLE);
    herr = (perr && perr == pout) ? dupe_handle(hout) : init_endpoint(perr, STD_ERROR_HANDLE);
    si = (STARTUPINFOW) {
        .cb = sizeof(si),
        .dwFlags = STARTF_USESTDHANDLES,
        .hStdInput = hin,
        .hStdOutput = hout,
        .hStdError = herr,
    };
    if (!si.hStdInput || !si.hStdOutput || !si.hStdError) goto error;
    // wprintf(L"wexe='%s' wcmd='%s'\n", wexe, wcmd);
    if (!CreateProcessW(wexe, wcmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        DWORD e = GetLastError();
        trace("Failed to CreateProcessW: %s", windows_error_string(e));
        winerr_to_errno(e);
        goto error;
    }
    hproc = pi.hProcess;
    pi.hProcess = NULL; /* 转移 HANDLE 所有权，避免在cleanup被释放 */
    // result.process_id = pi.dwProcessId;
    // if (!GetProcessTimes(pi.hProcess, &result.creation_time, &(FILETIME) {}, &(FILETIME) {}, &(FILETIME) {})) {
    // trace("GetProcessTimes failed, this shouldn't happen");
    //     /* 此时进程已经启动，所以还是算成功 */
    // };
    // if (pin) trace_expr("%d, %s, %s, %p", pin->type, pin->filename, pin->mode, pin->parent);
    // if (pout) trace_expr("%d, %s, %s, %p", pout->type, pout->filename, pout->mode, pout->parent);
    // if (perr) trace_expr("%d, %s, %s, %p", perr->type, perr->filename, perr->mode, perr->parent);
    goto cleanup;
error:
    // result.process_id = 0;
    close_endpoint(pin);
    close_endpoint(pout);
    close_endpoint(perr);
cleanup:
    /* 此处即便是STD_HANDLE也可安全关闭，因为是dupe的副本 */
    if (si.hStdInput) close_handle(&si.hStdInput);
    if (si.hStdOutput) close_handle(&si.hStdOutput);
    if (si.hStdError) close_handle(&si.hStdError);
    if (pi.hThread) close_handle(&pi.hThread);
    if (pi.hProcess) close_handle(&pi.hProcess);
    return hproc;
}

/*
chatgpt:
POSIX 的 waitpid() 不会有 Windows “仅凭 PID 再 OpenProcess()” 所产生的同类 PID 复用问题
POSIX 的 waitpid() 针对的是调用进程自己的子进程关系，而不是单纯按 PID 查找一个当前存在的进程
POSIX 子进程退出以后，不会立刻从进程表中完全消失，而是成为 zombie（僵尸进程），保留 PID 和退出状态，直到父进程 waitpid() 回收它
如果真正需要“跨进程 + 不会因为 PID reuse 指错对象”，Windows 可以组合 (PID, creation time) 来唯一识别一个进程实例
*/
/*
如果进程已退出，OpenProcess可能会失败，错误码87 ERROR_INVALID_PARAMETER，这个问题无法解决，所以放弃
*/
// pid_t waitpid(pid_t pid, int *pstatus, int options) {
// pid_t result = pid;
// HANDLE hproc = NULL;
// if (pid.process_id == 0) {trace("Idle process is forbidden"); SetLastError(ERROR_INVALID_PARAMETER); goto error;}
// hproc = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid.process_id);
// if (!hproc) {
// if (GetLastError() == ERROR_INVALID_PARAMETER) {trace("Process not found"); goto cleanup;}
// trace("OpenProcess failed");
// goto error;
// }
// if (!GetProcessTimes(hproc, &result.creation_time, &(FILETIME) {}, &(FILETIME) {}, &(FILETIME) {})) {
// trace("GetProcessTimes failed");
// goto error;
// }
// if (result.creation_time.dwLowDateTime != pid.creation_time.dwLowDateTime
// || result.creation_time.dwHighDateTime != pid.creation_time.dwHighDateTime) {
// trace("Creation Time not matched");
// goto error;
// }
// switch (WaitForSingleObject(hproc, (options & WNOHANG) ? 0 : INFINITE)) {
// case WAIT_TIMEOUT: goto timeout;
// case WAIT_OBJECT_0: break;
// default: {trace("WaitForSingleObject failed"); goto error;}
// }
// if (pstatus) {
// DWORD exit_code = 0;
// if (!GetExitCodeProcess(hproc, &exit_code)) {trace("GetExitCodeProcess failed"); goto error;}
// *pstatus = (int)exit_code;
// }
// goto cleanup;
// timeout:
// result.process_id = 0;
// goto cleanup;
// error:
// trace("%s", windows_error_string(GetLastError()));
// if (pstatus) *pstatus = 0;
// result.process_id = 0;
// goto cleanup;
// cleanup:
// if (hproc) CloseHandle(hproc);
// return result;
// }

FILE *getfp(struct endpoint *pe) {
    // if (pe) trace_expr("%d, %s, %s, %p", pe->type, pe->filename, pe->mode, pe->parent);
    if (pe && pe->parent) {
         /* 经过测试， \r\n 自动转 \n 必须 _open_osfhandle 加上 _O_TEXT ，而 _fdopen 的 "t" 并不管用 */
        int fd = _open_osfhandle((intptr_t)pe->parent, _O_TEXT);
        if (fd != -1) {
            pe->parent = NULL;
            // trace_expr("%s", pe->mode);
            FILE *fp = _fdopen(fd, pe->mode);
            if (fp) {
                pe->mode = NULL;
                return fp;
            }
            _close(fd);
        }
        close_handle(&pe->parent);
    }
    errno = EINVAL;
    return NULL;
}

#endif
