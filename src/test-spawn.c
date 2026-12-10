/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "spawn.h"

int main() {
#ifdef _WIN32
    {
        // HANDLE h = spawn("..\\c-tests\\bin\\print_args.exe", "foo \"ba r\" \"qu\"\"x\"", NULL, NULL, NULL);
        // if (!h) posix_die(errno);
        // trace_expr("%lu", WaitForSingleObject(h, INFINITE));
        // CloseHandle(h); /* Windows版本注意关闭 */
        // trace("Parent is alive.\n");
    }
    {
        /*
        父进程读写子进程，stderr合并到stdout
        */
        // struct endpoint in = {.type = ET_PIPE};
        // struct endpoint out = {.type = ET_PIPE};
        // HANDLE h = spawn("c:\\windows\\system32\\cmd.exe", NULL, &in, &out, &out);
        // if (!h) posix_die(errno);
        // FILE *fin = getfp(&in);
        // fputs("dir c:\n", fin);
        // fputs("dir z:\n", fin);
        // fputs("ver\n", fin);
        // fputs("exit\n", fin);
        // fclose(fin);
        // char buf[1024];
        // FILE *fout = getfp(&out);
        // while (fgets(buf, sizeof(buf), fout)) printf("-> %s", buf);
        // fclose(fout);
        // trace_expr("%lu", GetProcessId(h));
        // trace_expr("%lu", WaitForSingleObject(h, INFINITE));
        // DWORD exit_code = 0;
        // trace_expr("%d", GetExitCodeProcess(h, &exit_code));
        // trace_expr("%lu", exit_code);
        // CloseHandle(h);
    }
    {
        /*
        以下代码相当于：
        cmd /c "echo dir /b %windir% & echo exit" > in.txt && cmd < in.txt | sort /r >> out.txt
        sort可能会把非ascii比如中文行末变成乱码，应该是sort.exe的bug
        */
        // trace_expr("%u", GetACP());
        // trace_expr("%u", GetOEMCP());
        // trace_expr("%u", GetConsoleOutputCP());
        // struct endpoint in = {.type = ET_FILE, .filename = "in.txt", .mode = "w"};
        // HANDLE h = spawn("C:\\Windows\\System32\\cmd.exe", "/c \"echo dir /b %windir% & echo exit\"", NULL, &in, NULL);
        // trace_expr("%lu", GetProcessId(h));
        // trace_expr("%lu", WaitForSingleObject(h, INFINITE));
        // DWORD exit_code = 0;
        // trace_expr("%d", GetExitCodeProcess(h, &exit_code));
        // trace_expr("%lu", exit_code);
        // CloseHandle(h);
        // in.mode = "r";
        // struct endpoint pipe = {.type = ET_PIPE};
        // struct endpoint out = {.type = ET_FILE, .filename = "out.txt", .mode = "a"};
        // HANDLE h1 = spawn("C:\\Windows\\System32\\cmd.exe", NULL, &in, &pipe, NULL);
        // HANDLE h2 = spawn("C:\\Windows\\System32\\sort.exe", "/r", &pipe, &out, NULL);
        // trace_expr("%lu", WaitForSingleObject(h1, INFINITE));
        // trace_expr("%lu", WaitForSingleObject(h2, INFINITE));
        // CloseHandle(h1);
        // CloseHandle(h2);
    }
#else
    {
        waitpid(spawn("../c_tests/bin/print_args", "foo \"ba r\" \"qu\"\"x\"", NULL, NULL, NULL), NULL, 0);
    }
    {
        /*
        父进程读写子进程，stderr合并到stdout
        */
        struct endpoint in = {.type = ET_PIPE};
        struct endpoint out = {.type = ET_PIPE};
        pid_t pid = spawn("/bin/sh", NULL, &in, &out, &out);
        FILE *fin = getfp(&in);
        fputs("ls -l\n", fin);
        fputs("ls /no_such_dir\n", fin);
        fputs("exit\n", fin);
        fclose(fin);
        char buf[1024];
        FILE *fout = getfp(&out);
        while (fgets(buf, sizeof(buf), fout)) printf("-> %s", buf);
        fclose(fout);
        int status;
        waitpid(pid, &status, 0);
        printf("%d %d\n", pid, status);
    }
    /*
    相当于：
    */
    struct endpoint out = {.type = ET_FILE, .filename = "out.txt", .mode = "a"};
    /*
    如果ls的输出不是终端，则一行一个文件名，参见
    https://www.gnu.org/software/coreutils/manual/html_node/General-output-formatting.html
    ‘--format=single-column’
        List one file name per line, with no other information. This is the default for ls when standard output is not a terminal.
    ‘-C’
    ‘--format=vertical’
        List files in columns, sorted vertically, with no other information. This is the default for ls if standard output is a terminal. It is always the default for the dir program. GNU ls uses variable width columns to display as many files as possible in the fewest lines.
    */
    pid_t pid = spawn("/bin/sh", "-c \"ls -l\"", NULL, &out, NULL);
    if (pid > 0) waitpid(pid, NULL, 0);
    trace("Done.");
#endif
    return EXIT_SUCCESS;
}