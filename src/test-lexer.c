/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "compiler.h"

#define X(name) #name,
#define Y(name) #name,
static const char *const token_names[] = {token_list keyword_list};
#undef Y
#undef X

static void print_token(struct token t) {
    char *ts = memesc(t.start, t.len);
    printf("    %02u %-17s \"%.*s\"\n", t.line + 1, token_names[t.type], (int)strlen(ts), ts);
    free(ts);
}

// static void print_literal_tokens_internal(const char *src, size_t len) {
//     char *esc = memesc(src, len);
//     puts(esc);
//     free(esc);
//     printm(src, len);
//     struct lexer lx = (struct lexer){.src = (char *)src, .len = (uint32_t)len, .cur = (char *)src};
//     for (;;) {
//         struct token t = next_token(&lx);
//         print_token(t);
//         if (t.type == tok_eof) break;
//     }
// }

// #define print_literal_tokens(__arg_src) print_literal_tokens_internal(__arg_src, sizeof(__arg_src) - 1)

int main(int argc, char *argv[]) {
    //     print_literal_tokens("hello");
    //     print_literal_tokens("//hello");
    //     print_literal_tokens("hello \0 \0 world");
    //     print_literal_tokens("/");
    //     print_literal_tokens("//");
    //     print_literal_tokens("///");
    //     print_literal_tokens("////");
    //     print_literal_tokens("////\n");
    //     print_literal_tokens("/*");
    //     print_literal_tokens("/**");
    //     print_literal_tokens("/***");
    //     print_literal_tokens("/****");
    //     print_literal_tokens("/*/");
    //     print_literal_tokens("/**/");
    //     print_literal_tokens("/***/");
    //     print_literal_tokens("/****/");
    //     print_literal_tokens("/*\'\"\?\\\a\b\f\n\r\t\v\x1b*/");
    //     print_literal_tokens("/*\'\"\?\\\a\b\f\n\r\t\v\x1b*");
    //     print_literal_tokens("/*\'\"\?\\\a\b\f\n\r\t\v\x1b");
    //     print_literal_tokens("/*foo*///bar\n/*baz*//*qux*/=/=");
    //     print_literal_tokens("12foo");
    //     print_literal_tokens("12.34foo");
    //     print_literal_tokens("12e56foo");
    //     print_literal_tokens("12.34e56foo");
    //     print_literal_tokens("+12.34e+56foo");
    //     print_literal_tokens("-12.34e-56foo");
    //     print_literal_tokens("123.456e789foo");
    //     print_literal_tokens("1.foo");
    //     print_literal_tokens("1efoo");
    //     print_literal_tokens("1.2efoo");
    //     print_literal_tokens("1.2e+foo");
    //     print_literal_tokens("1.2e-foo");
    //     print_literal_tokens("++++=+++=++=+=");
    //     print_literal_tokens("----=---=--=-=");
    //     print_literal_tokens("****=***=**=*=");
    //     print_literal_tokens("////=///=//=/=");
    //     print_literal_tokens("%%%%=%%%=%%=%=");
    //     print_literal_tokens("===");
    //     print_literal_tokens(">=>>==>>>===<=<<==<<<===");
    //     print_literal_tokens("&&&&=&&&=&&=&=");
    //     print_literal_tokens("||||=|||=||=|=");
    //     print_literal_tokens("....?...??..???.????:::::");
    //     print_literal_tokens("()[]{},;");
    // #define Y(name) #name "\n"
    //     print_literal_tokens(keyword_list);
    // #undef Y
    //     print_literal_tokens("\"\"\"foo\\n\\t\"\"");
    //     print_literal_tokens("\"你好\"\"foo\0\"");
    // set_utf8_locale();
    // if (argc < 2) {
    //     printf("Usage: %s <src> [src] [src] ...\n", argv[0]);
    //     return EXIT_FAILURE;
    // }
    // for (int i = 1; i < argc; i++) {
    //     trace("%s", argv[i]);
    //     struct lexer lx = read_source_file(argv[i]);
    //     for (;;) {
    //         struct token t = next_token(&lx);
    //         print_token(t);
    //         if (t.type == tok_eof) break;
    //     }
    //     free(lx.src);
    // }
    return EXIT_SUCCESS;
}