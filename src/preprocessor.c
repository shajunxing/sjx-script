/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "compiler.h"
#include "path.h"
#include "re.h"

/*
处理#include的时候，如果按照既定的dbg的file_id是最末一个的规则（参见instr.c的vwrite_instr()），必须先深搜索再add_dbg_file_name，那么将无法发现循环引用（circular reference）。所以应该先add_dbg_file_name再先深搜索，那么搜索期间就可以比对dbg的file_names发现循环引用。但vwrite_instr就需要做微调，dbg里面加两个字段（bool use_custom_file_id; uint8_t custom_file_id），然后add_dbg_file_name()应该返回file_id供保存下来之后parse之前赋给custom_file_id。

TODO:
循环引用检测还有一个细节
realpath() 可以消除符号链接造成的路径别名，但不能识别硬链接。
例如两个不同路径指向同一个 inode：
/include/a.h
/include/b.h
即使经过 realpath()，它们仍然是两个不同的路径。
如果你只想防止通常的头文件递归包含，绝对路径一般已经够用；如果想严格识别同一个文件，可以在打开文件后通过 fstat() 比较：
st_dev
st_ino
还有一个实际问题：先 realpath() 再 fopen() 存在文件被替换的竞态。如果需要严格保证路径与打开的文件是同一个对象，应当考虑打开后再对文件描述符进行身份检查。（这个情况太苛刻不需要吧？）

TODO:
预处理部分允许出现注释
*/

bool recur_parse_by_file_path(struct parser *pps, char *fqfn) {
    // trace("Parsing \"%s\"", fqfn);
    FILE *fp = NULL;
    struct string src = {};
    bool result = false;
    fp = fopen(fqfn, "r");
    if (fp == NULL) goto cleanup;
    uint8_t file_id = add_dbg_file_name(&(pps->dbg), fqfn);
    size_t lineno = 0;
    char dir[PATH_MAX] = {};
    strcpy(dir, fqfn);
    if (!splitpath(dir)) goto cleanup;
    for (;; lineno++) {
        clear_list(&src);
        if (freadline_to_string(&src, fp) == EOF) break;
        if (lineno == 0 && match_regex(src.base, "^\\s*#![^\\s]+.*$", NULL)) continue;
        if (match_regex(src.base, "^\\s*$", NULL)) continue;
        struct regex_capture cap = {};
        if (match_regex(src.base, "^\\s*#include\\s+\"([^\"]+)\"\\s*$", &cap)) {
            struct regex_capture *pc = cap.subs.base;
            if (pc->head && pc->tail) {
                char inc[PATH_MAX] = {};
                int n = snprintf(inc, sizeof(inc), "%.*s", (int)(pc->tail - pc->head), pc->head);
                if (n >= sizeof(inc) || n < 0) goto cleanup;
                if (!dirfind(inc, dir) && !pathfind(inc, getenv("PATH"))) {
                    trace("Preprocessing error at file \"%s\": Failed to find \"%s\": %s", fqfn, inc, posix_error_string(errno));
                    exit(EXIT_FAILURE);
                }
                if (is_dbg_file_name_exists(&(pps->dbg), inc)) {
                    trace("Preprocessing error at file \"%s\": Cicular reference of \"%s\"", fqfn, inc);
                    exit(EXIT_FAILURE);
                }
                if (!recur_parse_by_file_path(pps, inc)) goto cleanup;
            }
            /* check cicular reference */
            free_regex_capture(&cap);
            continue;
        }
        puts_to_string(&src, "\n");
        break;
    }
    safe_cast(pps->lx.line, lineno);
    fread_to_string(&src, fp);
    safe_cast(pps->lx.len, src.length);
    safe_cast(pps->lx.cap, src.capacity);
    pps->lx.src = src.base;
    src = (struct string) {};
    pps->lx.cur = pps->lx.src;
    pps->dbg.use_custom_file_id = true;
    pps->dbg.custom_file_id = file_id;
    if (!parse(pps)) {
        trace("Syntax error at file \"%s\" line %u: %.*s", fqfn, pps->cur.line + 1, (int)pps->cur.len, pps->cur.start);
        goto cleanup;
    }
    result = true;
cleanup:
    if (fp) { fclose(fp); fp = NULL; }
    free_list(&src);
    if (pps->lx.src) { free(pps->lx.src); pps->lx.src = NULL; }
    return result;
}

bool parse_by_file_name(struct parser *pps, const char *fn) {
    char fqfn[PATH_MAX] = {};
    if (!realpath(fn, fqfn)) return false;
    return recur_parse_by_file_path(pps, fqfn);
}

