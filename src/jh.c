/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

/*
适用于 linux-purification-plan 的两栖程序。
如果不fork，因为无法预料用户会在inittab里写什么，如果exec自己，那么会造成无限循环。所以必须有确切的执行阶段的隔离手段。
所以需要fork一次。
如果作为 init (pid == 1)：初始化环境；fork 自己，父进程进入 init_main 承担信号处理和孤儿进程回收等职责，子进程尝试寻找同目录下的 inittab 文件使用脚本引擎加载执行，最后（fallback）进入 shell_main
如果作为普通 shell (pid != 1)：直接进入 shell_main
需要尽可能避免隐式行为，pid=1进程在fork之后，循环回收子进程，如果没有子进程了，那么不要做任何重启进程工作，panic即可，因为无法预料inittab里的内容能不能执行多次。
其实关机/重启也是隐式行为，所以panic就行。
*/

#ifndef _WIN32

#include "compiler.h"
#include "lib.h"
#include "path.h"
#include "readline.h"
#include "spawn.h"
#include <dirent.h>
#include <fcntl.h>
#include <linux/vt.h>
#include <locale.h>
#include <sys/ioctl.h>
#include <sys/reboot.h>
#include <sys/stat.h> /* mkdir */
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <sys/sysmacros.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/vfs.h> /* statfs */
#include <sys/wait.h> /* waitpid */
#include <time.h>
#include <termios.h>

#define trace_error() trace("%s", posix_error_string(errno))

#define error_return(errno) do {\
    trace("%s", posix_error_string(errno)); \
    return EXIT_FAILURE;\
} while(0)

struct cmd_entry {
    const char *cmd;
    int (*func)(int, char **);
    const char *param;
    const char *descr;
};

static const struct cmd_entry cmd_table[];
static const int cmd_table_count;

static int cd(int argc, char **argv) {
    if (argc < 2) error_return(EINVAL);
    else if (chdir(argv[1]) < 0) error_return(errno);
    return EXIT_SUCCESS;
}

/*
Linux VT 原生就有 Scrollback
在传统 Linux 字符控制台中：
- 按 Shift + PageUp：向上查看历史内容。
- 按 Shift + PageDown：向下返回当前屏幕。
- 新输出通常会让屏幕自动回到最新位置。
Linux VT 的早期实现利用 VGA 显存的额外空间保存滚动内容。
这叫 Hard Scrolling（硬件滚动）：并不立即搬动所有字符，而是改变显存的显示起始位置
后来 Linux 内核也增加了对 ESC[3J 的支持
*/
static int cls(int argc, char **argv) {
    fputs("\033[2J\033[3J\033[H", stdout);
    fflush(stdout);
    return EXIT_SUCCESS;
}

static bool wildmatch(const char *p, const char *s) {
    const char *star = NULL; /* 最近一次遇到的 * 的位置 */
    const char *retry = NULL; /* 上一次尝试让 * 匹配的字符串起始位置 */
    while (*s) {
        if (*p == '?' || *p == *s) { p++; s++; }
        /*
        遇到 * 时：
        1. star = p：记住 * 的位置。
        2. p++：先假设 * 匹配零个字符。
        3. retry = s：记住当前字符串的位置
        */
        else if (*p == '*') { star = p++; retry = s; }
        /*
        匹配失败时回退
        如果当前字符不匹配，而且之前遇到过 *，就尝试让 * 多匹配一个字符
        */
        else if (star) { p = star + 1; s = ++retry; }
        else return false;
    }
    while (*p == '*') p++; /* 字符串已经结束，但模式可能还有 * ，例如：pattern: abc**, string: abc， 剩余的 * 都可以匹配零个字符，因此跳过它们 */
    return !*p; /* 只有模式也完全结束，才算匹配成功 */
}

static const char *fstype(long type) {
    switch (type) {
        /* https://www.man7.org/linux/man-pages/man2/statfs.2.html */
        case 0xef53: return "ext4";
        case 0x58465342: return "xfs";
        case 0x9123683e: return "btrfs";
        case 0x01021994: return "tmpfs";
        case 0x9fa0 : return "proc";
        case 0x62656572: return "sysfs";
        case 0x794c7630: return "overlay";
        case 0x6969: return "nfs";
        case 0x4d44: return "vfat";
        case 0x5346544e: return "ntfs";
        case 0x786f4256: return "vboxsf";
        default: return NULL;
    }
}

static int list_dir(const char *dir, const char *pat, bool bare, bool recur, int depth, int *pnfiles, long *pnbytes, int *pndirs) {
    unsigned long long avail = 0;
    if (!bare && depth == 0) {
        struct statfs st = {};
        if (statfs(dir, &st) < 0) trace_error();
        avail = (unsigned long long)st.f_bavail * st.f_bsize;
#ifndef FSLABEL_MAX
#define FSLABEL_MAX 256
#endif
#ifndef FS_IOC_GETFSLABEL
#define FS_IOC_GETFSLABEL _IOR(0x94, 49, char[FSLABEL_MAX])
#endif
        char label[FSLABEL_MAX] = {};
        int fd = open(dir, O_RDONLY | O_DIRECTORY);
        if (fd < 0) trace_error();
        if (ioctl(fd, FS_IOC_GETFSLABEL, label) == 0) printf("Volume label is %s\n", label);
        else printf("Volume has no label.\n");
        const char *type = fstype(st.f_type);
        if (type) printf("Volume file system is %s\n", type);
        else printf("Volume file system is 0x%lx\n", st.f_type);
        close(fd);
    }
    DIR *dp = opendir(dir);
    if (!dp) error_return(errno);
    struct dirent *de = NULL;
    bool matched = false; /* 同时也表示“标题是否已打印”状态 */
    int nf = 0, nd = 0;
    long nb = 0;
    while ((de = readdir(dp)) != NULL) {
        if (!wildmatch(pat, de->d_name)) continue;
        if (!matched) {
            if (!bare) printf("Directory of %s\n", dir);
            matched = true;
        }
        if (bare) {
            if (de->d_type == DT_DIR && (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)) continue;
            printf("%s%s%s\n", dir, strcmp(dir, "/") ? "/" : "", de->d_name);
            continue;
        }
        struct stat st = {};
        if (fstatat(dirfd(dp), de->d_name, &st, AT_SYMLINK_NOFOLLOW) < 0) trace_error();
        struct tm tm = {};
        if (!localtime_r(&st.st_mtime, &tm)) trace_error();
        char ts[32] = {};
        if (!strftime(ts, sizeof ts, "%Y/%m/%d %H:%M", &tm)) trace_error();
        if (de->d_type == DT_DIR) {
            nd++;
            printf("%s %4o %3u %3u %-10s %s\n", ts, st.st_mode & 07777, st.st_uid, st.st_gid, "<DIR>", de->d_name);
        } else {
            nf++;
            if (S_ISREG(st.st_mode)) {
                /*
                只统计普通文件大小，否则比如 /dev/core 128T 之巨毫无意义
                DT_UNKNOWN 是允许出现的，因此 d_type 不能作为可靠的唯一判断依据
                */
                nb += st.st_size;
                printf("%s %4o %3u %3u %10ld %s\n", ts, st.st_mode & 07777, st.st_uid, st.st_gid, st.st_size, de->d_name);
            } else {
                static const char *typestrs[] = {
                    [DT_BLK] = "BLK",
                    [DT_CHR] = "CHR",
                    [DT_FIFO] = "FIFO",
                    [DT_LNK] = "LNK",
                    [DT_SOCK] = "SOCK",
                    [DT_UNKNOWN] = "UNKNOWN",
                };
                const char *typestr = (de->d_type < countof(typestrs)) ? typestrs[de->d_type] : typestrs[DT_UNKNOWN];
                if (!typestr) typestr = typestrs[DT_UNKNOWN];
                printf("%s %4o %3u %3u %10s %s\n", ts, st.st_mode & 07777, st.st_uid, st.st_gid, typestr, de->d_name);
            }
        }
    }
    if (!bare && matched) {
        printf("%d File(s)    %ld Bytes\n", nf, nb);
        if (!recur) printf("%d Dir(s)    %llu bytes free\n", nd, avail);
    }
    if (recur) {
        rewinddir(dp);
        while ((de = readdir(dp)) != NULL) {
            if (de->d_type != DT_DIR || strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
            char subdir[PATH_MAX] = {};
            snprintf(subdir, sizeof subdir, "%s%s%s", dir, strcmp(dir, "/") ? "/" : "", de->d_name);
            if (list_dir(subdir, pat, bare, recur, depth + 1, pnfiles, pnbytes, pndirs) != EXIT_SUCCESS) {
                closedir(dp);
                return EXIT_FAILURE;
            }
        }
    }
    closedir(dp);
    *pnfiles += nf; *pnbytes += nb; *pndirs += nd;
    if (!bare && depth == 0) {
        if (!*pnfiles && !*pndirs) {
            puts("File Not Found");
        } else if (recur) {
            puts("Total Files Listed:");
            printf("%d File(s)    %ld Bytes\n", *pnfiles, *pnbytes);
            printf("%d Dir(s)    %llu bytes free\n", *pndirs, avail);
        }
    }
    return EXIT_SUCCESS;
}

static int dir(int argc, char **argv) {
    bool bare = false, recur = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-b") == 0) bare = true;
        else if (strcmp(argv[i], "-s") == 0) recur = true;
    }
    char resolv[PATH_MAX] = {};
    int listed = 0;
    int nf = 0, nd = 0;
    long nb = 0;
    for (int i = 1; i < argc; i++) {
        char *path = argv[i];
        if (path[0] == '-') continue;
        char *dir = NULL, *pat = NULL;
        struct stat st = {};
        if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) { /* 结尾无/也有可能是目录 */
            dir = path;
            pat = "*";
        } else {
            char *sep = strrchr(path, '/');
            if (sep) {
                *sep = '\0';
                dir = path;
                pat = sep + 1;
                if (!*dir) dir = "/";
                if (!*pat) pat = "*";
            } else {
                dir = ".";
                pat = path;
            }
        }
        dir = realpath(dir, resolv);
        if (!dir) error_return(errno);
        int ret = list_dir(dir, pat, bare, recur, 0, &nf, &nb, &nd);
        if (ret != EXIT_SUCCESS) return ret;
        listed++;
    }
    if (!listed) { /* 默认打印当前目录 */
        char *dir = realpath(".", resolv);
        if (!dir) error_return(errno);
        return list_dir(dir, "*", bare, recur, 0, &nf, &nb, &nd);
    }
    return EXIT_SUCCESS;
}

static int del(int argc, char **argv) {
    if (argc < 2) error_return(EINVAL);
    else if (unlink(argv[1]) < 0) error_return(errno);
    return EXIT_SUCCESS;
}

static bool no_exit = false;

static int __exit(int argc, char **argv) {
    if (no_exit) {
        return EXIT_FAILURE;
    } else exit(EXIT_SUCCESS);
}

static const struct cmd_entry *find_entry(char *cmd) {
    for (int i = 0; i < cmd_table_count; i++) {
        if (strcmp(cmd, cmd_table[i].cmd) == 0) return cmd_table + i;
    }
    return NULL;
}

static int show_help(char *cmd) {
    const struct cmd_entry *entry = find_entry(cmd);
    if (!entry) {
        puts("This command is not supported by help.");
        return EXIT_FAILURE;
    }
    printf("%s %s\n%s\n", entry->cmd, entry->param, entry->descr);
    return EXIT_SUCCESS;
}

static int help(int argc, char **argv) {
    if (argc < 2) {
        fputs("Command-line syntax follows basic conventions of Windows command interpreter.\nBasic usage:\n* Command prompt is displayed in format 'uid:euid:current_directory>'\n* Press 'Tab' key to automatically complete file paths.\n* Use 'Up' and 'Down' arrow keys to navigate command history.\n* Enclose paths containing spaces in double quotes.\n* To include double quote within quoted path, use two consecutive double quotes (\"\").\nFor detailed information about internal command, type 'help' followed by command name.\nAvailable internal commands:\n", stdout);
        for (int i = 0; i < cmd_table_count; i++) {
            if (i) fputs(", ", stdout);
            fputs(cmd_table[i].cmd, stdout);
        }
        putchar('\n');
        return EXIT_SUCCESS;
    } else return show_help(argv[1]);
}

static int _log(int argc, char **argv) {
    int size = syscall(SYS_syslog, 10, NULL, 0);
    if (size <= 0) error_return(errno);
    char *buf = calloc(size + 1, 1); /* 确保以\0结尾 */
    if (!buf) error_return(errno);
    int n = syscall(SYS_syslog, 3, buf, size);
    if (n < 0) {free(buf); error_return(errno);}
    const char *sep = "\n";
    char *tok = strtok(buf, sep);
    while (tok) {
        if (argc < 2 || wildmatch(argv[1], tok)) puts(tok);
        tok = strtok(NULL, sep);
    }
    free(buf);
    return EXIT_SUCCESS;
}

static int md(int argc, char **argv) {
    if (argc < 2) error_return(EINVAL);
    else if (mkdir(argv[1], 0777) < 0) error_return(errno);
    return EXIT_SUCCESS;
}

static int mem(int argc, char **argv) {
    struct sysinfo si;
    if (syscall(SYS_sysinfo, &si) < 0) error_return(errno);
    printf(" Total memory: %llu\n", (unsigned long long)si.totalram * si.mem_unit);
    printf("  Free memory: %llu\n", (unsigned long long)si.freeram * si.mem_unit);
    printf("Shared memory: %llu\n", (unsigned long long)si.sharedram * si.mem_unit);
    printf("Buffer memory: %llu\n", (unsigned long long)si.bufferram * si.mem_unit);
    printf("   Total swap: %llu\n", (unsigned long long)si.totalswap * si.mem_unit);
    printf("    Free swap: %llu\n", (unsigned long long)si.freeswap * si.mem_unit);
    return EXIT_SUCCESS;
}

static int rd(int argc, char **argv) {
    if (argc < 2) error_return(EINVAL);
    else if (rmdir(argv[1]) < 0) error_return(errno);
    return EXIT_SUCCESS;
}

static int _shutdown(int argc, char **argv) {
    if (argc < 2) error_return(EINVAL);
    int op;
    if (strcmp(argv[1], "-p") == 0) {
        op = RB_POWER_OFF;
    } else if (strcmp(argv[1], "-r") == 0) {
        op = RB_AUTOBOOT;
    } else error_return(EINVAL);
    sync();
    if (syscall(SYS_reboot, 0xfee1dead, 0x28121969, op, NULL) < 0) error_return(errno);
    return EXIT_SUCCESS;
    /*
    重启太快可能会报错 FATAL: Keyboard error: 995
    ReactOS 曾经专门记录过这个问题（CORE-13991）。ReactOS 开发者 HBelusca 给出的解释是：
    - VirtualBox 启动时，模拟 BIOS 会检查键盘状态。
    - 如果检测到不应该存在的按键按下状态，就会显示该错误
    - 这是 VirtualBox 的竞态问题（race condition）。
    - 例如重启过程中连续按 F12，就可能触发。
    https://reactos.org/archives/public/ros-bugs/2017-November/136438.html
    */
}

static int type(int argc, char **argv) {
    if (argc < 2) error_return(EINVAL);
    FILE *fp = fopen(argv[1], "r");
    if (!fp) error_return(EINVAL);
    int c = 0;
    while ((c = fgetc(fp)) != EOF) putchar(c);
    fflush(stdout);
    fclose(fp);
    return EXIT_SUCCESS;
}

static int ver(int argc, char **argv) {
    struct utsname uts = {};
    if (syscall(SYS_uname, &uts) < 0) error_return(errno);
    printf("System name: %s\n", uts.sysname);
    printf("  Node name: %s\n", uts.nodename);
    printf("    Release: %s\n", uts.release);
    printf("    Version: %s\n", uts.version);
    printf("    Machine: %s\n", uts.machine);
#ifdef _GNU_SOURCE
    printf("Domain name: %s\n", uts.domainname);
#endif
    return EXIT_SUCCESS;
}

static const struct cmd_entry cmd_table[] = {
    {"cd", cd, "<path>", "Changes current directory."},
    {"cls", cls, "", "Clears screen."},
    {"dir", dir, "[directory][filename] [...] [-b] [-s]", "Displays list of files and subdirectories in directory. To use multiple filename parameters, separate each file name with space. You can use wildcard characters (* or ?), to represent one or more characters of a file name and to display a subset of files or subdirectories."},
    {"del", del, "<path>", "Deletes one file."},
    {"exit", __exit, "", "Quits this shell program."},
    {"help", help, "[command]", "Provides help information for builtin commands."},
    {"log", _log, "[pattern]", "Shows system logs."},
    {"md", md, "<path>", "Creates directory."},
    {"mem", mem, "", "Displays memory statistics in this system."},
    {"rd", rd, "<path>", "Removes (deletes) directory."},
    {"shutdown", _shutdown, "<-p|-r>", "Powers off or restarts computer."},
    {"type", type, "<filename>", "Displays contents of text file."},
    {"ver", ver, "", "Displays system version."},
};

static const int cmd_table_count = countof(cmd_table);

static int exec(int argc, char **argv) {
    pid_t pid = fork();
    if (pid == 0) { /* Child process */
        signal(SIGINT, SIG_DFL);
        char path[PATH_MAX] = {};
        if (!strchr(argv[0], '/')) {
            snprintf(path, sizeof(path), "./%s", argv[0]);
            execv(path, argv);
            if (errno == ENOENT) execvp(argv[0], argv);
        } else {
            execv(argv[0], argv);
        }
        trace_error();
        _exit(errno == ENOENT ? 127 : 126);
    }
    /* Parent process */
    int status = 0;
    waitpid(pid, &status, 0);
    return status;
}

static DIR *cmpl_dp;
static char *cmpl_saved_line;
static char cmpl_dirname[PATH_MAX];
static char cmpl_prefix[NAME_MAX + 1];
static size_t cmpl_start;

/* 清理补全状态 */
static void cmpl_clear(void) {
    if (cmpl_dp)
        closedir(cmpl_dp);
    cmpl_dp = NULL;
    free(cmpl_saved_line);
    cmpl_saved_line = NULL;
    cmpl_dirname[0] = cmpl_prefix[0] = '\0';
    cmpl_start = 0;
}

/* 提取最后一个参数，并拆分目录和文件名前缀 */
static int cmpl_parse_path(const char *line) {
    char path[PATH_MAX];
    size_t n = 0;
    int quote = 0, overflow = 0;
    for (size_t i = 0; line[i]; i++) {
        char c = line[i];
        if (c == '"') {
            if (quote && line[i + 1] == '"') {
                i++;
                c = '"';
            } else {
                quote = !quote;
                continue;
            }
        } else if (c == ' ' && !quote) {
            n = overflow = 0;
            cmpl_start = i + 1;
            continue;
        }
        if (n < sizeof(path) - 1)
            path[n++] = c;
        else
            overflow = 1;
    }
    if (overflow)
        return -1;
    path[n] = '\0';
    char *slash = strrchr(path, '/');
    size_t len = slash ? (size_t)(slash - path + 1) : 0;
    if (len >= sizeof(cmpl_dirname) ||
        n - len >= sizeof(cmpl_prefix))
        return -1;
    memcpy(cmpl_dirname, path, len);
    cmpl_dirname[len] = '\0';
    memcpy(cmpl_prefix, path + len, n - len + 1);
    return 0;
}

/* 保留命令行前缀，拼接并编码补全路径 */
static char *cmpl_make_path(const char *name) {
    size_t a = strlen(cmpl_dirname);
    size_t b = strlen(name);
    if (a > SIZE_MAX - b)
        return NULL;
    size_t n = a + b;
    if (n > (SIZE_MAX - 3) / 2)
        return NULL;
    size_t extra = n * 2 + 3;
    if (cmpl_start > SIZE_MAX - extra)
        return NULL;
    int quote = strpbrk(cmpl_dirname, " \"") ||
        strpbrk(name, " \"");
    char *out = malloc(cmpl_start + extra);
    if (!out)
        return NULL;
    memcpy(out, cmpl_saved_line, cmpl_start);
    size_t j = cmpl_start;
    if (quote)
        out[j++] = '"';
    const char *parts[] = { cmpl_dirname, name };
    for (size_t k = 0; k < 2; k++) {
        for (const char *p = parts[k]; *p; p++) {
            out[j++] = *p;
            if (quote && *p == '"')
                out[j++] = '"';
        }
    }
    if (quote)
        out[j++] = '"';
    out[j] = '\0';
    return out;
}

/*
 * line != NULL：开始新一轮补全
 * line == NULL：继续当前补全
 *
 * 返回完整命令行，调用者负责 free()。
 *
 * 每次调用最多遍历目录一整圈。
 * 无匹配项时返回原始命令行副本。
 * 到达目录末尾时自动 rewinddir()。
 */
char *completion(const char *line) {
    struct dirent *de;
    size_t n;
    int wrapped = 0;
    if (line) {
        cmpl_clear();
        cmpl_saved_line = strdup(line);
        if (!cmpl_saved_line)
            return NULL;
        if (cmpl_parse_path(cmpl_saved_line) < 0 ||
            !(cmpl_dp = opendir(cmpl_dirname[0] ?
            cmpl_dirname : "."))) {
            cmpl_clear();
            return NULL;
        }
    }
    if (!cmpl_dp || !cmpl_saved_line)
        return NULL;
    n = strlen(cmpl_prefix);
    for (;;) {
        errno = 0;
        de = readdir(cmpl_dp);
        if (!de) {
            if (errno) {
                cmpl_clear();
                return NULL;
            }
            rewinddir(cmpl_dp);
            if (wrapped)
                return strdup(cmpl_saved_line);
            wrapped = 1;
            continue;
        }
        if (!strncmp(de->d_name, cmpl_prefix, n)) {
            char *result = cmpl_make_path(de->d_name);
            if (result)
                return result;
            cmpl_clear();
            return NULL;
        }
    }
}

static int shell_main(int argc, char *argv[]) {
    signal(SIGINT, SIG_IGN);
    puts("World's simplest shell. Type 'help' for help.");
    set_readline_tab_function(completion); /* tab补全 */
    for (;;) {
        char prompt[PATH_MAX + 32] = {};
        int offs = snprintf(prompt, sizeof prompt, "%d:%d:", getuid(), geteuid());
        if (offs < 0) error_return(errno);
        if (!getcwd(prompt + offs, sizeof(prompt) - offs)) error_return(errno);
        size_t len = strlen(prompt);
        if (len > sizeof(prompt) - 3) error_return(ENAMETOOLONG);
        prompt[len] = '>';
        prompt[len + 1] = ' ';
        char *line = readline(prompt);
        if (!line) continue;
        char *vec[ARG_MAX] = {};
        int cnt = command_line_to_argv(line, vec, countof(vec));
        if (!cnt) continue;
        const struct cmd_entry *entry = find_entry(vec[0]);
        if (entry) {
            if (cnt >= 2 && (strcmp(vec[1], "-h") == 0 || strcmp(vec[1], "-?") == 0 || strcmp(vec[1], "--help") == 0)) {
                show_help(vec[0]);
            } else {
                entry->func(cnt, vec);
            }
        } else {
            // debug();
            exec(cnt, vec);
        }
        free(line);
    }
    return EXIT_SUCCESS;
}

int main(int argc, char *argv[]) {
    // for (int i = 0; i < argc; i++) {
    // trace("argv[%d] = %s", i, argv[i]);
    // }
    if (!setlocale(LC_ALL, "C.UTF-8")) posix_die(errno);
    pid_t pid = getpid();
    if (pid == 1) {
        /* 关闭内核控制台日志 */
        if (syscall(SYS_syslog, 6, 0, 0) < 0) posix_die(errno);
        /* 确保自己是 session leader */
        if (getpgrp() != pid) {
            if (setsid() < 0) posix_die(errno);
        } else if (getsid(0) != pid) posix_die(EPERM);
        /* 确保 stdin 是终端 */
        if (!isatty(STDIN_FILENO)) posix_die(ENOTTY);
        /* 检查是否已经拥有控制终端 */
        pid_t sid = tcgetsid(STDIN_FILENO);
        if (sid < 0) {
            if (errno != ENOTTY) posix_die(errno);
            if (ioctl(STDIN_FILENO, TIOCSCTTY, 0) < 0) posix_die(errno);
        } else if (sid != pid) posix_die(EPERM);
        /* 确保自己处于终端前台进程组 */
        pid_t fg = tcgetpgrp(STDIN_FILENO);
        if (fg < 0) posix_die(errno);
        if (fg != getpgrp()) posix_die(EPERM);
        /* 分裂自己以便执行下一步初始化 */
        pid = fork();
        if (pid < 0) posix_die(errno);
        if (pid == 0) {
            /* 尝试执行 inittab */
            char script_path[PATH_MAX] = {};
            if (!realpath(argv[0], script_path)) posix_die(errno);
            if (!splitpath(script_path)) posix_die(errno);
            if (!joinpath(script_path, "inittab")) posix_die(errno);
            // trace_expr("%s", script_path);
            struct parser ps = {};
            if (parse_by_file_name(&ps, script_path)) {
                struct vm vm = {.pbc = &(ps.bc), .pdbg = &(ps.dbg)};
                add_preloaded_vars(&vm, argc, argv);
                run_default(&vm);
            }
            /* 脚本执行失败也可以 fallback 进入 Shell */
            no_exit = true;
            return shell_main(argc, argv);
        }
        /* PID 1：回收所有子进程，直到无子进程或发生错误 */
        for (;;) {
            pid_t child = waitpid(-1, NULL, 0);
            if (child < 0 && errno != EINTR) posix_die(errno);
        }
    }
    /* pid != 1, 作为普通 shell 运行 */
    return shell_main(argc, argv);
}

#else
int main() {return 0;}
#endif