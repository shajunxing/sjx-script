/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef SJX_COMPILER_H
#define SJX_COMPILER_H

#include "algo.h"
#include "instr.h"
#include <setjmp.h>

#define token_list \
    X(eof) \
    X(error) \
    X(ident) \
    X(number) \
    X(string) \
    X(plus) \
    X(plus_plus) \
    X(plus_asgn) \
    X(minus) \
    X(minus_minus) \
    X(minus_asgn) \
    X(mul) \
    X(exp) \
    X(exp_asgn) \
    X(mul_asgn) \
    X(div) \
    X(div_asgn) \
    X(comment) \
    X(mod) \
    X(mod_asgn) \
    X(asgn) \
    X(eq) \
    X(gt) \
    X(ge) \
    X(lt) \
    X(le) \
    X(not) \
    X(ne) \
    X(and) \
    X(and_asgn) \
    X(or) \
    X(or_asgn) \
    X(member_access) \
    X(spread) \
    X(question) \
    X(optional_chaining) \
    X(colon) \
    X(double_colon) \
    X(l_paren) \
    X(r_paren) \
    X(l_bracket) \
    X(r_bracket) \
    X(l_brace) \
    X(r_brace) \
    X(comma) \
    X(semicolon)

/* make sure they are sorted, for bsearch() */
#define keyword_list \
    Y(break) \
    Y(catch) \
    Y(continue) \
    Y(delete) \
    Y(do) \
    Y(else) \
    Y(false) \
    Y(finally) \
    Y(for) \
    Y(function) \
    Y(if) \
    Y(in) \
    Y(let) \
    Y(null) \
    Y(of) \
    Y(return) \
    Y(throw) \
    Y(true) \
    Y(try) \
    Y(typeof) \
    Y(while)

#define X(name) tok_##name,
#define Y(name) tok_##name,
enum token_type { token_list keyword_list };
#undef Y
#undef X

struct lexer {
    char *src;
    uint32_t len;
    uint32_t cap;
    char *cur;
    uint16_t line;
};

struct token {
    enum token_type type;
    char *start;
    uint32_t len;
    uint16_t line;
    double num;
};

extern struct token next_token(struct lexer *plx);
// shared struct lexer read_source_file(const char *fname);

struct parser {
    jmp_buf jb;
    struct lexer lx;
    struct token cur;
    struct bytecode bc;
    struct debug_info dbg;
};

shared bool parse(struct parser *pps);
// shared char *fread_src(FILE *fp, uint32_t *plen);
// shared int default_parse(struct parser *pps, int argc, char *argv[]);

shared bool recur_parse_by_file_path(struct parser *pps, char *fqfn);
shared bool parse_by_file_name(struct parser *pps, const char *fn);

#endif