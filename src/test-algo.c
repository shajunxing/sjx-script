/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "algo.h"
#include <locale.h>
#include <time.h>

struct some_data {
    char a;
    short b;
    struct link node;
    int c;
    long d;
};

// static size_t hash_code(void *__ret) {
// return 0;
// }

// static bool equals(void *__arg_l, void *__arg_r) {
// return *((char *)__arg_l) == *((char *)__arg_r);
// }

// static struct hash_config hash_config = {
// .payload_size = 1,
// .hash_code = hash_code,
// .equals = equals};

// static void test_strntod(const char *str) {
// char *end;
// double num = strntod(str, strlen(str), &end);
// puts(str);
// printf("    num=%g err=%s end=%s\n", num, posix_error_string(errno), end);
// }

// sizeof include \0
#define test_strnncmp(__arg_l, __arg_r) \
    printf("strnncmp %s vs %s is: %d\n", #__arg_l, #__arg_r, strnncmp(__arg_l, sizeof(__arg_l) - 1, __arg_r, sizeof(__arg_r) - 1))
#define test_memncmp(__arg_l, __arg_r) \
    printf("memncmp %s vs %s is: %d\n", #__arg_l, #__arg_r, memncmp(__arg_l, sizeof(__arg_l) - 1, __arg_r, sizeof(__arg_r) - 1))

struct a {
    char a;
    short b;
    int c;
    long d;
};

struct b {
    char a;
    short b;
    int c;
    long d;
};

#pragma pack(push, 1)
struct c {
    char a;
    short b;
    int c;
    long d;
};
#pragma pack(pop)

// static void print_link(const char *name, struct link *head) {
// printf("%s: %p\n", name, head);
// for_each_link_node(head, pn, {
// struct some_data *pdata = containerof(pn, struct some_data, node);
// printf("    %p <- %p(%d,%d,%d,%ld) -> %p\n", pn->previous, pn, pdata->a, pdata->b, pdata->c, pdata->d, pn->next);
//         // for_each_link_node(&head_2, p2, {}); /* test if __COUNTER__ works correct */
// });
// }

struct row {
    char **base; /* columns */
    size_t length;
    size_t capacity;
};

struct table {
    struct row *base;
    size_t length;
    size_t capacity;
};

// static int comp(const void *lhs, const void *rhs) {
//     return strcmp_nat(*((char **)lhs), *((char **)rhs));
// }

// static int rev_comp(const void *lhs, const void *rhs) {
//     return comp(rhs, lhs);
// }

int main() {
    {
        // trace("This is a debug message");
        // trace_expr("%d", 1 + 1);
        // errno = EINVAL;
        // posix_die(errno);
        // posix_die(ERANGE);
    }
    {
        // char str[] = "This single intentionally verbose sentence is constructed to be approximately two hundred and fifty six bytes in plain ASCII form, including letters, spaces, commas, and a final period, so that when you load it into a buffer and inspect the resulting hexadecimal memory dump you can clearly observe byte boundaries, alignment behavior, offset calculations, and any unintended padding or truncation effects during careful low level debugging analysis.";
        // size_t lens[] = {0, 1, 15, 16, 17, sizeof(str)};
        // for (size_t i = 0; i < countof(lens); i++) {
        // printf("len= %zu\n", lens[i]);
        // printm(str, lens[i]);
        // }
    }
    {
        // printf("%d\n", max_of_type((uint8_t)0));
        // char a;
        // safe_cast(a, 10);
        // safe_cast(a, -10);
        // // safe_cast(a, 10000000);
        // safe_cast(a, -10000000);
        // printf("%d\n", is_same_type(1, 2));
        // printf("%d\n", is_same_type((int)1, (char)'c'));
        // printf("%d\n", is_same_type('c', "hello"));
        // struct a a;
        // struct b b;
        // struct c c;
        // printf("%d\n", is_same_type(a, b));
        // printf("%d\n", is_same_type(a, c));
        // printf("%d\n", is_same_type(b, c));
    }
    {
        // char buf[100] = {};
        // memcpy(buf, &((int){0x1234}), sizeof(int));
        // printm(buf, 100);
    }
#define print_buf() \
    do { \
        printf("length=%3u, capacity=%3u\n", buf.length, buf.capacity); \
        printm(buf.base, buf.length * sizeof(buf.base[0])); \
    } while (0)
    {
        // struct {
        // uint64_t *base;
        // uint8_t length;
        // uint8_t capacity;
        // } buf = {};
        //         // put_values_to_list(&buf, 3, ((uint32_t[]){4, 5, 6})); // EINVAL
        //         // put_values_to_list(&buf, 256, ((uint64_t[]){})); // ERANGE
        // put_values_to_list(&buf, 3, ((uint64_t[]){4, 5, 6}));
        // print_buf();
        // put_values_to_list(&buf, 0, ((uint64_t[]){1, 2}));
        // print_buf();
        // put_values_to_list(&buf, 1, ((uint64_t[]){9, 9, 9, 9, 9, 9, 9, 9}));
        // print_buf();
        // uint64_t v = 9;
        // put_to_list(&buf, 0, &v);
        // print_buf();
        // push_n_values_to_list(&buf, ((uint64_t[]){8, 8, 8}), 3);
        // push_values_to_list(&buf, ((uint64_t[]){7, 7}));
        // v = 6;
        // push_to_list(&buf, &v);
        // print_buf();
        // printf("for_each_list_element\n");
        // for_each_list_element(&buf, i, pv, {
        // printf("%2u: %llu\n", i, *pv);
        // });
        // printf("for_each_list_element_reverse\n");
        // for_each_list_element_reverse(&buf, i, pv, {
        // printf("%2u: %llu\n", i, *pv);
        // });
        // clear_list(&buf);
        // print_buf();
        // #undef print_buf
    }
    {
        // struct table t = {};
        // struct row r0 = {};
        // push_values_to_list(&r0, ((char *[]){"Hello", "World"}));
        // struct row r1 = {};
        // push_values_to_list(&r1, ((char *[]){"Tom", "Jerry", "Spike"}));
        // push_values_to_list(&t, ((struct row []){r0, r1}));
        // for_each_list_element(&t, i, prow, {
        // printf("%zu: ", i);
        // for_each_list_element(prow, j, pcol, {
        // printf("%s ", *pcol);
        // });
        // printf("\n");
        // });
    }
    {
        // struct {
        // long long *base;
        // size_t length;
        // size_t capacity;
        // } arr = {};
        // srand((unsigned)time(NULL));
        // for (;;) {
        // arr.length = rand() % 10;
        // if (arr.length) {
        // alloc_list(&arr, arr.length);
        // trim_list(&arr);
        // } else {
        // free_list(&arr);
        // }
        // printf("length= %zu capacity= %zu\n", arr.length, arr.capacity);
        // printm(arr.base, arr.capacity * sizeof(arr.base[0]));
        // }
    }
    {
        // struct {
        // uint64_t *base;
        // uint8_t length;
        // uint8_t capacity;
        // } arr = {};
        // size_t req_caps[] = {0, 9, 25, 64, 126, 127, 128, 255, 256};
        // for (int i = 0; i < countof(req_caps); i++) {
        // alloc_list(&arr, req_caps[i]);
        // printf("%zu -> %" PRIu8 "\n", req_caps[i], arr.capacity);
        // }
    }
#define test_get(__arg_ch) \
    do { \
        char __ch = __arg_ch; \
        char *__ret = (char *)get_from_hash(&hash, &hash_config, &__ch); \
        printf("get %c: %s\n", __ch, __ret == NULL ? "NULL" : (*__ret == __ch ? "EQUAL" : "NOT EQUAL")); \
    } while (0)
#define test() \
    do { \
        test_get(a); \
        test_get(b); \
        test_get(c); \
        printf("length= %zu, capacity= %zu\n", hash.length, hash.capacity); \
        printm(hash.base, hash_entry_size(&hash_config) * hash.capacity); \
        printf("\n"); \
    } while (0)
    {
        // struct hash hash = {};
        // char a = 'a';
        // char b = 'b';
        // char c = 'c';
        // puts("put a b c");
        // put_to_hash(&hash, &hash_config, &a, NULL);
        // put_to_hash(&hash, &hash_config, &b, NULL);
        // put_to_hash(&hash, &hash_config, &c, NULL);
        // test();
        // puts("delete b");
        // delete_from_hash(&hash, &hash_config, &b, NULL);
        // test();
        // puts("put c again");
        // put_to_hash(&hash, &hash_config, &c, NULL);
        // test();
        // puts("delete c");
        // delete_from_hash(&hash, &hash_config, &c, NULL);
        // test();
        // puts("put c again");
        // put_to_hash(&hash, &hash_config, &c, NULL);
        // test();
        // #undef test
        // #undef test_get
    }
    {
        // /* test hash consistency */
        // struct {
        // char ch;
        // int num_expected;
        // int num_actual;
        // } char_table[] = {
        // {'a', 0, 0},
        // {'b', 0, 0},
        // {'c', 0, 0},
        // {'d', 0, 0},
        // };
        // struct hash hash_table = {};
        // srand((unsigned int)time(NULL));
        // for (;;) {
        // enum { put,
        // del } op = rand() % 2;
        // int opd = rand() % countof(char_table);
        // if (op == put) {
        // printf("put %c\n", char_table[opd].ch);
        // put_to_hash(&hash_table, &hash_config, &(char_table[opd].ch), NULL);
        // char_table[opd].num_expected = 1;
        // } else {
        // printf("delete %c\n", char_table[opd].ch);
        // delete_from_hash(&hash_table, &hash_config, &(char_table[opd].ch), NULL);
        // char_table[opd].num_expected = 0;
        // }
        //     /* check consistency */
        // printm(hash_table.base, hash_entry_size(&hash_config) * hash_table.capacity);
        // for (int i = 0; i < countof(char_table); i++) {
        // char_table[i].num_actual = 0;
        // }
        // for_each_hash_entry(&hash_table, &hash_config, p, {
        // char ch = *((char *)p);
        // for (int i = 0; i < countof(char_table); i++) {
        // if (char_table[i].ch == ch) {
        // char_table[i].num_actual++;
        // };
        // }
        // });
        // for (int i = 0; i < countof(char_table); i++) {
        // if (char_table[i].num_actual != char_table[i].num_expected) {
        // printf("consistency error:  %c %d %d\n", char_table[i].ch, char_table[i].num_expected, char_table[i].num_actual);
        // break;
        // }
        // if (char_table[i].num_actual) {
        // char *p = (char *)get_from_hash(&hash_table, &hash_config, &(char_table[i].ch));
        // if (!p || *p != char_table[i].ch) {
        // printf("get error:  %c\n", char_table[i].ch);
        // break;
        // }
        // }
        // }
        // }
    }
    {
        // struct link head_1 = {};
        // struct link head_2 = {};
        // struct some_data data_1 = {.a = 1, .b = 2, .c = 3, .d = 4};
        // struct some_data data_2 = {.a = 2, .b = 4, .c = 6, .d = 8};
        // printf("%p %p %p %p \n", data_1.node.previous, data_1.node.next, data_2.node.previous, data_2.node.next);
        // printf("----------------------------------------\n");
        // add_to_link(&head_1, &(data_1.node));
        // add_to_link(&head_1, &(data_2.node));
        // print_link("head_1", &head_1);
        // print_link("head_2", &head_2);
        // printf("----------------------------------------\n");
        // add_to_link(&head_2, &(data_1.node));
        // add_to_link(&head_2, &(data_2.node));
        // add_to_link(&head_2, &(data_1.node));
        // print_link("head_1", &head_1);
        // print_link("head_2", &head_2);
        // printf("----------------------------------------\n");
        // delete_from_link(&(data_1.node));
        // delete_from_link(&(data_2.node));
        // print_link("head_1", &head_1);
        // print_link("head_2", &head_2);
        // printf("----------------------------------------\n");
        // printf("%p %p %p %p \n", data_1.node.previous, data_1.node.next, data_2.node.previous, data_2.node.next);
    }
    {
        /* test nested for_each_link_node */
        // struct link h1 = {}, h2 = {};
        // struct {
        // struct link node;
        // char ch;
        // } data[] = {{.ch = 'a'}, {.ch = 'b'}, {.ch = 'c'}, {.ch = 'd'}};
        // for (int i = 0; i < countof(data); i++) {
        // add_to_link(&h1, &(data[i].node));
        // }
        // for_each_link_node(&h1, pn, {
        // typeof(data[0]) *pd = containerof(pn, typeof(data[0]), node);
        // printf("%c ", pd->ch);
        // });
        // printf("\n");
        // for_each_link_node(&h1, pn, {
        // add_to_link(&h2, pn);
        // for_each_link_node(&h1, pn1, {
        // typeof(data[0]) *pd1 = containerof(pn1, typeof(data[0]), node);
        // printf("%c ", pd1->ch);
        // });
        // printf("\n");
        // for_each_link_node(&h2, pn2, {
        // typeof(data[0]) *pd2 = containerof(pn2, typeof(data[0]), node);
        // printf("%c ", pd2->ch);
        // });
        // printf("\n");
        // });
    }
    {
        // const char origin[] = "\'\"\?\\\a\b\x1b\f\n\r\t\v\0FOOBAR";
        // char *escaped = memesc(origin, sizeof(origin) - 1);
        // printm(escaped, memlen(escaped));
        // size_t unlen;
        // char *unescaped = struesc(escaped, &unlen);
        // printf("unlen = %zu\n", unlen);
        // printm(unescaped, memlen(unescaped));
        // free(unescaped);
        // free(escaped);
    }
    {
        // test_strntod("-foo");
        // test_strntod("+foo");
        // test_strntod(".foo");
        // test_strntod("-.foo");
        // test_strntod("+.foo");
        // test_strntod("+-.foo");
        // test_strntod("-1.2e-3foo");
        // test_strntod(".3foo");
        // test_strntod("+.3foo");
        // test_strntod("1.18973e+4932foo");
    }
    {
        // test_strnncmp("foo", "foo");
        // test_strnncmp("foo", "bar");
        // test_strnncmp("foo", "foobar");
        // test_strnncmp("foo", "\0foobar");
        // test_strnncmp("foo", "f\0oobar");
        // test_strnncmp("foo", "fo\0obar");
        // test_strnncmp("foo", "foo\0bar");
        // test_strnncmp("bar", "foobar");
        // test_memncmp("foo", "foo");
        // test_memncmp("foo", "bar");
        // test_memncmp("foo", "foobar");
        // test_memncmp("bar", "foobar");
    }
    {
        // char *list[] = {
        // "1000X Radonius Maximus",
        // "10X Radonius",
        // "200X Radonius",
        // "20X Radonius",
        // "20X Radonius Prime",
        // "30X Radonius",
        // "40X Radonius",
        // "Allegia 50 Clasteron",
        // "Allegia 500 Clasteron",
        // "Allegia 50B Clasteron",
        // "Allegia 51 Clasteron",
        // "Allegia 6R Clasteron",
        // "Alpha 100",
        // "Alpha 2",
        // "Alpha 200",
        // "Alpha 2A",
        // "Alpha 2A-8000",
        // "Alpha 2A-900",
        // "Callisto Morphamax",
        // "Callisto Morphamax 500",
        // "Callisto Morphamax 5000",
        // "Callisto Morphamax 600",
        // "Callisto Morphamax 6000 SE",
        // "Callisto Morphamax 6000 SE2",
        // "Callisto Morphamax 700",
        // "Callisto Morphamax 7000",
        // "Xiph Xlater 10000",
        // "Xiph Xlater 2000",
        // "Xiph Xlater 300",
        // "Xiph Xlater 40",
        // "Xiph Xlater 5",
        // "Xiph Xlater 50",
        // "Xiph Xlater 500",
        // "Xiph Xlater 5000",
        // "Xiph Xlater 58",
        // };
        // qsort(list, countof(list), sizeof(char *), comp);
        // for (size_t i = 0; i < countof(list); i++) {
        // puts(list[i]);
        // }
        // puts("");
        // qsort(list, countof(list), sizeof(char *), rev_comp);
        // for (size_t i = 0; i < countof(list); i++) {
        // puts(list[i]);
        // }
    }
    {
        // double d = 12345.6789;
        // printm(&d, sizeof(d));
        // uint64_t *i = (uint64_t *)&d;
        // printm(i, sizeof(*i));
    }
    {
        // struct string str = {};
        // puts_to_string(&str, "Hello, ");
        // puts_to_string(&str, "World!\n");
        // printf_to_string(&str, "Hello\n");
        // puts(str.base);
        // trace_expr("%zu %zu", str.length, str.capacity);
        // printm(str.base, str.capacity);
        // #if defined(_WIN32) && !defined(fcloseall)
        // #define fcloseall _fcloseall
        // #endif
        // FILE *fp = fopen("makefile", "r");
        // if (fp) fread_to_string(&str, fp);
        // fp = fopen("test-vm.bat", "r");
        // if (fp) fread_to_string(&str, fp);
        // fcloseall();
        // trace_expr("%zu %zu", str.length, str.capacity);
        // printm(str.base, str.capacity);
        // puts(str.base);
    }
    {
        // FILE *fp = fopen("examples/unipath/zß水🍌.txt", "r");
        // if (fp == NULL) return EXIT_FAILURE;
        // struct string str = {};
        // int lineno = 0;
        // while (freadline_to_string(&str, fp) != EOF) {
        // printf("%4d: %s\n", lineno++, str.base);
        // clear_list(&str);
        // }
        // trace("%zu, %zu", str.length, str.capacity);
        // printm(str.base, str.capacity);
        // free_list(&str);
        // fcloseall();
    }
    {
        // setlocale(LC_ALL, ".UTF-8");
        // SetConsoleCP(CP_UTF8);
        // SetConsoleOutputCP(CP_UTF8);
        // struct string str = {};
        // while (freadline_to_string(&str, stdin) != EOF) {
        // trace("%zu,%zu: %s", str.length, str.capacity, str.base);
        // printm(str.base, str.capacity);
        // clear_list(&str);
        // }
        // free_list(&str);
    }
    {
// puts("POSIX:");
// for (int i = 0; i < 10; i++) {
// errno = i;
// puts(posix_error_string(i));
// }
// #ifdef _WIN32
// puts("WINDOWS:");
// for (DWORD i = 0; i < 10; i++) {
// SetLastError(i);
// puts(windows_error_string(i));
// }
// #endif
    }
    {
//         char resolved[PATH_MAX];
// #ifdef _WIN32
        /*
        normpath输入	预期输出
        ""	.
        .	.
        ./	.
        foo/..	.
        foo/./bar	foo\bar
        foo/bar/../baz	foo\baz
        ../../foo	..\..\foo
        foo/../../../bar	..\..\bar
        C:	C:
        C:foo/../bar	C:bar
        C:/foo/../bar	\\?\C:\bar
        C:/../../foo	\\?\C:\foo
        /foo/../bar	\bar
        \\server\share\foo\..	\\?\UNC\server\share
        */
//         const char *paths[] = {"C:\\", "c:\\Program Files", "C:\\Linux", "c:\\windows\\explorer.exe", "C:/Windows/../Program Files", "", ".", "./", "./.././../", "foo/..", "foo/./bar", "foo/bar/../baz", "../../foo", "foo/../../../bar", "C:", "C:foo/../bar", "C:foo/../../bar", "C:/foo/../bar", "C:/../../foo", "/foo/../bar", "\\\\server\\share\\foo\\..", "//?/C:/foo"};
// #else
        /*
        normpath输入	输出
        ""	.
        .	.
        ./	.
        foo/..	.
        foo/./bar	foo/bar
        foo//bar///baz	foo/bar/baz
        foo/bar/../baz	foo/baz
        ../../foo	../../foo
        foo/../../../bar	../../bar
        /foo/../bar	/bar
        /../../foo	/foo
        /	/
        ///	/
        //	//
        //server/share/../foo	//server/foo*/
//         const char *paths[] = {"", ".", "./", "foo/..", "foo/./bar", "foo//bar///baz", "foo/bar/../baz", "../../foo", "foo/../../../bar", "/foo/../bar", "/../../foo", "/", "///", "//", "//server/share/../foo"};
// #endif
//         for (int i = 0; i < countof(paths); i++) {
//             printf("      %2d. %s\n", i, paths[i]);
//             char *result = realpath(paths[i], resolved);
//             printf("realpath: %s\n", result ? result : posix_error_string(errno));
//             result = normpath(paths[i], resolved);
//             printf("normpath: %s\n", result ? result : posix_error_string(errno));
//             putchar('\n');
//         }
//         printf("  getcwd: %s\n\n", getcwd(resolved, sizeof resolved));
    }
    return EXIT_SUCCESS;
}