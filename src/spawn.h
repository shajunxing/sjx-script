/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

/*
spawn的改进，仿python的subprocess.Popen风格
*/

#ifndef SJX_SPAWN_H
#define SJX_SPAWN_H

#include "algo.h"

#define CMDLINE_MAX 32767 /* 兼容windows的定义 */

enum endpoint_type { ET_FILE, ET_PIPE };

struct endpoint {
    enum endpoint_type type;
    char *filename;
    char *mode;
#ifdef _WIN32
    HANDLE parent; /* 仅et_pipe有效，为下一次spawn准备，或者在父进程转为FILE *使用 */
#else
    int parent; /* 父进程持有/使用 0 = none, n = actual fd + 1 */
#endif
};

#ifdef _WIN32
/*
CreateProcess使用第一个参数，与execve行为保持一致
exe 不包含目录时，究竟怎么查找？
行为	Windows CreateProcessW	Linux execve
当前工作目录	查找	查找
调用程序所在目录	不查找	不查找
PATH	不查找	不查找
系统目录	不查找	不查找
自动补 .exe	不补	不补
两者的核心规则一致：将不包含目录的文件名作为相对于当前工作目录的路径来解析。
注意：spawn不按照脚本对外接口规则解析exe路径，因为在此处并不知道当前进程的映像位置
*/
/* 为了能正确捕获子进程退出状态，windows版本返回HANDLE，用完务必CloseHandle，waitpid也不做抽象了，请使用WaitForSingleObject */
shared HANDLE spawn(const char *exe, const char *args, struct endpoint *pin, struct endpoint *pout, struct endpoint *perr);
#else
#include <sys/wait.h>
shared int command_line_to_argv(char *p, char **argv, int max_args);
shared pid_t spawn(const char *exe, const char *args, struct endpoint *pin, struct endpoint *pout, struct endpoint *perr);
#endif

shared FILE *getfp(struct endpoint *pe);

#endif