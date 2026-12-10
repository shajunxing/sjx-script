/*
spawn的改进，仿python的subprocess.Popen风格
*/

#include <stdbool.h>
/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef _WIN32

#include "spawn.h"
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

#define fd_none -1

static int get_endpoint_fd(struct endpoint *pe) {
    return pe ? pe->parent - 1 : fd_none;
}

static void set_endpoint_fd(struct endpoint *pe, int fd) {
    if (pe) pe->parent = fd + 1;
}

static void close_endpoint_fd(struct endpoint *pe) {
    if (pe) {
        int fd = get_endpoint_fd(pe);
        if (fd != fd_none) {
            close(fd);
            set_endpoint_fd(pe, fd_none);
        }
    }
}

static void close_endpoint(struct endpoint *pe) {
    close_endpoint_fd(pe);
}

static void close_fd(int *pfd) {
    if (pfd && *pfd != fd_none) {
        close(*pfd);
        *pfd = fd_none;
    }
}

/*
posix的坑：fd 0/1/2 关闭后会被普通 open() 重新占用，后续代码如果遵循STDIN_FILENO、STDOUT_FILENO、STDERR_FILENO语义就会出问题
*/
static bool patch_fd(int *pfd) {
    if (!pfd || *pfd < 0) return false;
    if (*pfd > 2) return true;
    int new_fd = fcntl(*pfd, F_DUPFD, 3);
    close_fd(pfd);
    *pfd = new_fd;
    return new_fd >= 0;
}

static bool patch_pipe(int fds[2]) {
    if (!fds) return false;
    if (!patch_fd(&fds[0]) || !patch_fd(&fds[1])) {
        close_fd(&fds[0]);
        close_fd(&fds[1]);
        return false;
    }
    return true;
}

static int init_endpoint(struct endpoint *pe, int d) {
    if (d != STDIN_FILENO && d != STDOUT_FILENO && d != STDERR_FILENO) {
        trace("Must be one of STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO");
        errno = EINVAL;
        return fd_none;
    }
    if (pe) {
        switch (pe->type) {
            /* et_null删掉，合并到et_file，filename直接指定"/dev/null"就是了 */
            // case et_null:
            // if (pe->filename) { /* 防止覆盖已存在的filename，如果它是动态分配的话就会内存泄漏 */
            // trace("Cannot re-assign pe->filename");
            // errno = EINVAL;
            // return fd_none;
            // }
            // pe->filename = "/dev/null";
            // /* fall through */
            case ET_FILE:
                if (pe->parent) {
                    trace("Abnormal state");
                    errno = EINVAL;
                    return fd_none;
                }
                static const struct {
                    char *mode[2]; /* ""表示默认值 */
                    int allowed[3];
                    int flags;
                } mode_tab[] = {
                    {{"r", ""}, {STDIN_FILENO, fd_none, fd_none}, O_RDONLY}, /* 只读，文件必须存在 */
                    {{"w", ""}, {STDOUT_FILENO, STDERR_FILENO, fd_none}, O_WRONLY | O_CREAT | O_TRUNC}, /* 只写，不存在则创建，存在则清空 */
                    {{"a"}, {STDOUT_FILENO, STDERR_FILENO, fd_none}, O_WRONLY | O_CREAT | O_APPEND}, /* 只写，不存在则创建，每次写入追加到末尾 */
                    {{"r+"}, {STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO}, O_RDWR}, /* 读写，文件必须存在 */
                    {{"w+"}, {STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO}, O_RDWR | O_CREAT | O_TRUNC}, /* 读写，不存在则创建，存在则清空 */
                    {{"a+"}, {STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO}, O_RDWR | O_CREAT | O_APPEND}, /* 读写，不存在则创建，写入追加到末尾 */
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
                    return fd_none;
                }
                if (!pe->filename) {
                    trace("Missing filename");
                    errno = EINVAL;
                    return NULL;
                }
                int fd = open(pe->filename, p_matched->flags, 0666);
                if (fd < 0) {
                    trace("Failed to open file \"%s\"", pe->filename);
                    return fd_none;
                }
                if (!patch_fd(&fd)) {
                    trace("Failed to patch fd");
                    return fd_none;
                }
                if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0) {
                    close_fd(&fd);
                    trace("Failed to fcntl fd");
                    return fd_none;
                }
                return fd;
            case ET_PIPE:
                int child = fd_none;
                if (pe->parent) { /* pe已经被调用过spawn一次了，那么这次应该传递给子进程的应该是parent，也就是pipe的另一端 */
                    child = get_endpoint_fd(pe);  /* 转入child，以适配spawn的cleanup，且语义更明确 */
                    set_endpoint_fd(pe, fd_none);
                    return child;
                }
                int fds[2] = {};
                if (pipe(fds) < 0) {
                    trace("Failed to create pipe");
                    return fd_none;
                }
                if (!patch_pipe(fds)) {
                    trace("Failed to patch pipe");
                    return fd_none;
                }
                if (fcntl(fds[0], F_SETFD, FD_CLOEXEC) < 0 || fcntl(fds[1], F_SETFD, FD_CLOEXEC) < 0) {
                    close_fd(&fds[0]);
                    close_fd(&fds[1]);
                    trace("Failed to fcntl pipe fds");
                    return fd_none;
                }
                pe->mode = d == STDIN_FILENO ? "w" : "r";
                set_endpoint_fd(pe, d == STDIN_FILENO ? fds[1] : fds[0]);
                return d == STDIN_FILENO ? fds[0] : fds[1];
            default:
                trace("Invalid endpoint type %d", pe->type);
                errno = EINVAL;
                return fd_none;
        }
    }
    /*
    fallback: inherit parent stdio
    创建一个可继承的副本，可确保父进程fork之后能安全关闭
    */
    int d_copy = dup(d);
    if (!patch_fd(&d_copy)) {
        trace("Failed to patch d_copy");
        return fd_none;
    }
    return d_copy;
}

/*
规则：
- 只有双引号具有引用作用。
- 双引号内部的 "" 表示字面双引号。
- 反斜杠永远不承担转义功能。
- 不支持反斜杠转义双引号。
- 未闭合双引号视为语法错误，而不是默默接受。
1. max_args 如果小于 1，需要拒绝，否则 argv[argc] = NULL 可能越界。
2. 解析失败时，argv 可能已经写入部分参数指针。调用方必须忽略这些部分结果。
边界情况检查
| 输入              | 结果             |
| --------------- | -------------- |
| `abc def`       | 两个参数           |
| `  abc   def  ` | 两个参数           |
| `""`            | 一个空参数          |
| `abc ""`        | 两个参数，第二个为空     |
| `"abc def"`     | 一个参数           |
| `"a""b"`        | `a"b`          |
| `""""`          | 一个双引号          |
| `abc" def"`     | 一个参数 `abc def` |
| `abc\ def`      | 两个参数，反斜杠不转义空格  |
| `"abc`          | `EINVAL`       |
| 空字符串            | 0 个参数          |
*/
int command_line_to_argv(char *p, char **argv, int max_args) {
    int argc = 0, quote;
    char *q = p;
    if (max_args < 1) {
        errno = EINVAL;
        return -1;
    }
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        if (argc == max_args - 1) {
            errno = E2BIG;
            return -1;
        }
        argv[argc++] = q;
        quote = 0;
        while (*p) {
            char c = *p++;
            if (c == '"') {
                if (quote && *p == '"')
                    p++;
                else {
                    quote = !quote;
                    continue;
                }
            } else if (!quote && (c == ' ' || c == '\t')) {
                break;
            }
            *q++ = c;
        }
        if (quote) {
            errno = EINVAL;
            return -1;
        }
        *q++ = '\0';
    }
    argv[argc] = NULL;
    return argc;
}

/* 非posix兼容，防止父进程的signal特殊设置（比如禁用ctrl-c）传递给子进程 */
static int reset_signals(void) {
    struct sigaction sa = { .sa_handler = SIG_DFL };
    sigset_t set;
    int sig;
    sigfillset(&set);
    if (sigprocmask(SIG_SETMASK, &set, NULL) < 0)
        return -1;
    sigemptyset(&sa.sa_mask);
    for (sig = 1; sig < NSIG; sig++) {
        if (sig == SIGKILL || sig == SIGSTOP)
            continue;
        if (sigaction(sig, &sa, NULL) < 0 && errno != EINVAL)
            return -1;
    }
    sigemptyset(&set);
    if (sigprocmask(SIG_SETMASK, &set, NULL) < 0)
        return -1;
    return 0;
}

pid_t spawn(const char *exe, const char *args, struct endpoint *pin, struct endpoint *pout, struct endpoint *perr) {
    int fd_in = init_endpoint(pin, STDIN_FILENO);
    int fd_out = init_endpoint(pout, STDOUT_FILENO);
    int fd_err = (perr && perr == pout) ? dup(fd_out) : init_endpoint(perr, STDERR_FILENO);
    if (!patch_fd(&fd_err)) goto error;
    if (fd_in < 0 || fd_out < 0 || fd_err < 0) goto error;
    pid_t pid = fork();
    switch (pid) {
        case -1:
            goto error;
        case 0: /* child */
            if (!exe) {errno = EINVAL; posix_die(errno);}
            char *argv[ARG_MAX] = {strdup(exe)}; /* 不用 free() */
            if (args) {
                char *p = strdup(args); /* 不用 free() */
                if (!p) posix_die(errno);
                if (command_line_to_argv(p, argv + 1, countof(argv) - 1) < 0) posix_die(errno);
            }
            // for (int i = 0; argv[i]; i++) {
            //     trace("%4d. %s", i, argv[i]);
            // }
            if (dup2(fd_in, STDIN_FILENO) < 0) posix_die(errno);
            if (dup2(fd_out, STDOUT_FILENO) < 0) posix_die(errno);
            if (dup2(fd_err, STDERR_FILENO) < 0) posix_die(errno);
            close_fd(&fd_in);
            close_fd(&fd_out);
            close_fd(&fd_err);
            close_endpoint(pin);
            close_endpoint(pout);
            close_endpoint(perr);
            reset_signals();
            extern char **environ;
            execve(argv[0], argv, environ);
            posix_die(errno);
        default: /* parent */
            break;
    }
    goto cleanup;
error:
    pid = -1;
    close_endpoint(pin);
    close_endpoint(pout);
    close_endpoint(perr);
cleanup:
    close_fd(&fd_in);
    close_fd(&fd_out);
    close_fd(&fd_err);
    return pid;
}

FILE *getfp(struct endpoint *pe) {
    if (pe && pe->parent) {
        FILE *fp = fdopen(get_endpoint_fd(pe), pe->mode);
        if (fp) {
            set_endpoint_fd(pe, fd_none);
            pe->mode = NULL;
            return fp;
        }
        close_endpoint_fd(pe);
    }
    return NULL;
}

#endif
