/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "readline.h"

#ifdef _WIN32

/*
getchar读取字符串有两大问题：1、鼠标右键菜单和滚轮失效；2、不支持中文，console内部会强制转换，只能读到“PPPPP...”
经测试，ReadConsoleW缓冲区参数大小直接影响能够输入/粘贴的文字数量，最小数量固定是254（除去\r\n的数量），如果缓冲区小于此值，就必须读取多次才能保证完整，而cmd.exe的值为8190。
*/

/*
让 ReadConsoleW() 自己报告被 Ctrl-C 中断，而不是额外设计一套线程同步机制 （CtrlHandler是另一个线程）
https://github.com/microsoft/terminal/issues/334
https://fuchsia.googlesource.com/third_party/rust/%252B/fd19773d2f8a070dc03f0072f9bc41a65fd04fed/library/std/src/sys/pal/windows/stdio.rs
*/

static BOOL WINAPI CtrlHandler(DWORD type) {
    return type == CTRL_C_EVENT;
}

static BOOL registered = FALSE;

#define windows_die() \
    do { \
        trace("%s", windows_error_string(GetLastError())); \
        exit(EXIT_FAILURE); \
    } while (0)

char *readline(const char *prompt) {
    if (!registered) {
        if (!SetConsoleCtrlHandler(NULL, FALSE)) windows_die();
        if (!SetConsoleCtrlHandler(CtrlHandler, TRUE)) windows_die();
        registered = TRUE;
    }
    if (prompt) fputs(prompt, stdout);
    WCHAR buf[8192] = {};
    DWORD len = 0;
    SetLastError(ERROR_SUCCESS);
    BOOL ok = ReadConsoleW(GetStdHandle(STD_INPUT_HANDLE), buf, countof(buf), &len, NULL);
    DWORD err = GetLastError();
    // Ctrl-C interrupts ReadConsoleW.
    if (len == 0 && err == ERROR_OPERATION_ABORTED) {
        putchar('\n');
        errno = EINTR;
        return NULL;
    }
    if (!ok) windows_die();
    // Remove CRLF, if present.
    if (len >= 2 && buf[len - 2] == L'\r' && buf[len - 1] == L'\n')
        len -= 2;
    buf[len] = L'\0';
    /*
    unicode 0x0800-0xffff have 3 utf-8 bytes, test case: 大部分汉字.
    all 4 utf-8 bytes chars are above bmp, which utf-16 has 2 spaces
    */
    int mbcap = len * 3 + 1;
    char *mbs = calloc(mbcap, 1);
    if (!mbs) posix_die(errno);
    if (!WideCharToMultiByte(CP_UTF8, 0, buf, -1, mbs, mbcap, NULL, NULL)) windows_die();
    return mbs;
}

#else

#include <signal.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

struct coord {
    int row;
    int col;
};

static const char *g_prompt = NULL;
static struct termios g_orig_cfg = {};
static void (*g_orig_ph)(int) = NULL;
struct winsize g_ws = {};
static int g_orig_cur_col = 0;
static int g_curr_cur_col = 0;
/*
想过另一种方式，比如 g_lines[max_num_history][max_line_length]，然后当前行游标始终在上面滑动，但有个问题，就是在编辑某行历史行之后，而之前的该历史行就丢失了。
*/
static char g_line[4096] = {}; /* same as linux tty N_TTY_BUF_SIZE 4096, that's enough */
static char g_tmp_line[countof(g_line)] = {};
static int g_tmp_backcur = 0;
static size_t g_llen = 0;
static int g_cur = 0;
static int g_cur_down = 0;
static char *g_history[50] = {}; /* default doskey history count */
static size_t g_hislen = 0;
static int g_hiscur = -1;
static char *(*g_tabfunc)(const char *) = NULL;

#define die(...) \
        do { \
            tcsetattr(0, TCSANOW, &g_orig_cfg); \
            signal(SIGWINCH, g_orig_ph); \
            puts(""); \
            posix_die(__VA_ARGS__); \
        } while (0)

static void write_c(const char c) {
    if (write(STDOUT_FILENO, &c, 1) == -1) die();
}

static void write_s(const char *s) {
    if (write(STDOUT_FILENO, s, strlen(s)) == -1) die();
}

static void write_f(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(NULL, 0, fmt, args);
    va_end(args);
    if (len < 0) die();
    char *buf = calloc(len + 1, 1);
    if (buf == NULL) die();
    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
    if (write(STDOUT_FILENO, buf, strlen(buf)) == -1) die();
    free(buf);
}

static struct coord get_cursor() {
    char buf[32] = {};
    write_s("\x1b[6n");
    if (read(STDIN_FILENO, buf, sizeof(buf)) == -1) die();
    struct coord ret = {};
    if (sscanf(buf, "\x1b[%d;%dR", &(ret.row), &(ret.col)) != 2) die(EBADMSG);
    return ret;
}

static size_t print_forward(char *s) {
    if (s == NULL) return 0;
    // int col = get_cursor().col;
    // if (col != g_curr_cur_col) {
    // printf("col=%d g_curr_cur_col=%d\n", col, g_curr_cur_col);
    // fflush(stdout);
    // die(EFAULT);
    // }
    char *p = s;
    for (; *p != '\0'; p++) {
        write_c(*p);
        g_curr_cur_col++;
        if (g_curr_cur_col > g_ws.ws_col) {
            write_s("\r\n");
            g_curr_cur_col = 1;
            g_cur_down++;
        }
    }
    return p - s;
}

static void move_forward(int n) {
    for (int i = 0; i < n; i++) {
        if (g_curr_cur_col == g_ws.ws_col) {
            write_s("\r\n");
            g_curr_cur_col = 1;
            g_cur_down++;
        } else {
            write_s("\x1b[1C"); /* move right */
            g_curr_cur_col++;
        }
    }
}

static void move_backward(int n) {
    for (int i = 0; i < n; i++) {
        if (g_curr_cur_col == 1) {
            write_f("\x1bM\x1b[%dG", g_ws.ws_col); /* move up right */
            g_curr_cur_col = g_ws.ws_col;
            g_cur_down--;
            if (g_cur_down < 0) die(EFAULT);
        } else {
            write_s("\x1b[1D"); /* move left */
            g_curr_cur_col--;
        }
    }
}

static void erase_afterward() {
    write_s("\x1b[0J"); /* clear from cursor to end of screen */
}

static void refresh(int sig) {
    /* get window size */
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &g_ws) < 0) die();
    if (g_cur_down) {
        /* move up code is at lease 1 line, so have to be put into 'if' statement */
        // write_f("\x1b[%dA\x1b[%dG", g_cur_down, g_orig_cur_col);
        for (int i = 0; i < g_cur_down; i++) {
            write_s("\x1bM");
        }
        g_cur_down = 0;
    }
    write_f("\x1b[%dG", g_orig_cur_col);
    g_curr_cur_col = g_orig_cur_col;
    print_forward((char *)g_prompt);
    print_forward(g_line);
    erase_afterward();
    move_backward(g_llen - g_cur);
}

void load_line(char *pl, int backcur) {
    move_backward(g_cur);
    memset(g_line, 0, sizeof(g_line));
    strcpy(g_line, pl);
    g_llen = print_forward(g_line);
    erase_afterward();
    move_backward(backcur);
    g_cur = g_llen - backcur;
}

// static void debug(const char *s) {
//     /* save cursor position, set position, erase line, red color */
// write_s("\x1b[s\x1b[1;1H\x1b[2K\x1b[1;31m");
// for (const char *p = s; *p != '\0'; p++) {
// if (isprint(*p)) write_c(*p);
// else write_f("\\x%x", *p);
// }
//     /* default color, restore cursor position */
// write_s("\x1b[0m\x1b[u");
// }

/*
before insertion:
    g_line
        AAAAAAAAAAAAAAAAAAAABBBBBBBBBBB
        |<----- g_cur ----->|          |
        |<---------- g_llen ---------->|
after insertion:
    g_line
        AAAAAAAAAAAAAAAAAAAACCCCCCBBBBBBBBBBB
        |<-------- g_cur -------->|          |
        |<------------- g_llen ------------->|
*/
char *readline(const char *prompt) {
    g_prompt = prompt;
    g_orig_ph = signal(SIGWINCH, refresh);
    tcgetattr(0, &g_orig_cfg);
    struct termios cfg = g_orig_cfg;
    // Ctrl-S (XOFF) and Ctrl-Q (XON) break/resume read()
    // see https://github.com/antirez/linenoise/blob/master/linenoise.c
    // and https://www.man7.org/linux/man-pages/man3/termios.3.html
    // use cfmakeraw() is much more simple
    cfmakeraw(&cfg);
    cfg.c_cc[VMIN] = 1;
    cfg.c_cc[VTIME] = 0;
    tcsetattr(0, TCSANOW, &cfg);
    g_orig_cur_col = get_cursor().col; /* only used col */
    g_curr_cur_col = g_orig_cur_col;
    refresh(0);
    bool reset_tab = true;
    for (;;) {
        errno = 0;
        char buf[32] = {};
        if (read(STDIN_FILENO, buf, sizeof(buf)) == -1) die();
        // debug(buf);
        if (strcmp(buf, "\x3") == 0) { /* ctrl-c */
            move_forward(g_llen - g_cur);
            errno = EINTR;
            break;
        } else if (strcmp(buf, "\xd") == 0) { /* enter */
            move_forward(g_llen - g_cur);
            break;
        } else if (strcmp(buf, "\x1b[A") == 0) { /* up */
            reset_tab = true;
            if (g_hislen > 0) {
                if (g_hiscur == -1) {
                    /* save current editing line content for up/down */
                    memcpy(g_tmp_line, g_line, g_llen + 1);
                    g_tmp_backcur = g_llen - g_cur;
                    g_hiscur = g_hislen - 1;
                    load_line(g_history[g_hiscur], 0);
                } else if (g_hiscur > 0) {
                    g_hiscur--;
                    load_line(g_history[g_hiscur], 0);
                }
            }
        } else if (strcmp(buf, "\x1b[B") == 0) { /* down */
            reset_tab = true;
            if (g_hislen > 0 && g_hiscur != -1) {
                if (g_hiscur < g_hislen - 1) {
                    g_hiscur++;
                    load_line(g_history[g_hiscur], 0);
                } else {
                    g_hiscur = -1;
                    load_line(g_tmp_line, g_tmp_backcur);
                }
            }
        } else if (strcmp(buf, "\x1b[C") == 0) { /* right */
            if (g_cur < g_llen) {
                g_cur++;
                move_forward(1);
            }
        } else if (strcmp(buf, "\x1b[D") == 0) { /* left */
            if (g_cur > 0) {
                g_cur--;
                move_backward(1);
            }
        } else if (strcmp(buf, "\x9") == 0) { /* tab */
            if (g_tabfunc) {
                char *result = g_tabfunc(reset_tab ? g_line : NULL);
                if (result) {
                    load_line(result, 0);
                    free(result);
                }
            }
            reset_tab = false;
        } else if (isprint(*buf)) {
            reset_tab = true;
            // size_t oldcap = g_lcap;
            size_t buflen = strlen(buf);
            // while (g_llen + buflen + 1 > g_lcap) {
            // size_t nextcap = (g_lcap << 1) | 1;
            // if (nextcap == g_lcap) die(ENOMEM);
            // g_lcap = nextcap;
            // }
            // g_line = realloc(g_line, g_lcap);
            // if (g_line == NULL) die(ENOMEM);
            // memset(g_line + oldcap, 0, g_lcap - oldcap);
            if (g_llen + buflen > countof(g_line) - 1) {
                write_c('\x7'); /* bell */
            } else {
                memmove(g_line + g_cur + buflen, g_line + g_cur, g_llen - g_cur);
                memcpy(g_line + g_cur, buf, buflen);
                g_llen += buflen;
                print_forward(g_line + g_cur);
                g_cur += buflen;
                move_backward(g_llen - g_cur);
            }
        } else if (strcmp(buf, "\x8") == 0 || strcmp(buf, "\x7f") == 0) { /* backspace */
            reset_tab = true;
            if (g_cur > 0) {
                memmove(g_line + g_cur - 1, g_line + g_cur, g_llen - g_cur);
                g_llen--;
                g_line[g_llen] = '\0';
                g_cur--;
                move_backward(1);
                erase_afterward();
                print_forward(g_line + g_cur);
                move_backward(g_llen - g_cur);
            }
        } else if (strcmp(buf, "\x1b[3~") == 0) { /* del */
            reset_tab = true;
            if (g_cur < g_llen) {
                memmove(g_line + g_cur, g_line + g_cur + 1, g_llen - g_cur - 1);
                g_llen--;
                g_line[g_llen] = '\0';
                erase_afterward();
                print_forward(g_line + g_cur);
                move_backward(g_llen - g_cur);
            }
        }
    }
    tcsetattr(0, TCSANOW, &g_orig_cfg);
    signal(SIGWINCH, g_orig_ph);
    puts("");
    if (errno == EINTR) return NULL;
    /* add to history */
    if (strlen(g_line) > 0 && (g_hislen == 0 || strcmp(g_line, g_history[g_hislen - 1]) != 0)) {
        if (g_hislen < countof(g_history)) {
            g_history[g_hislen++] = strdup(g_line);
        } else {
            free(g_history[0]);
            memmove(g_history, g_history + 1, sizeof(g_history) - sizeof(g_history[0]));
            g_history[g_hislen - 1] = strdup(g_line);
        }
    }
    // puts("=== HISTORY ===");
    // for (size_t i = 0; i < g_hislen; i++) printf("%2zu: %s\n", i, g_history[i]);
    // puts("===== END =====");
    char *ret = strdup(g_line);
    memset(g_line, 0, g_llen);
    g_llen = 0;
    g_cur = 0;
    g_cur_down = 0;
    g_hiscur = -1;
    return ret;
}

void set_readline_tab_function(char *(*func)(const char *)) {
    g_tabfunc = func;
}

#endif