
/*
 * Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "path.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    TEST_REALPATH,
    TEST_NORMPATH,
    TEST_SPLITPATH,
    TEST_JOINPATH
};

enum {
    TEST_ALLOC = 1,
    TEST_B_ALIAS = 2,
    TEST_MAX_PATH_INPUT = 4,
    TEST_MAX_SPLIT_INPUT = 8,
    TEST_MAX_BASE_INPUT = 16,
    TEST_SPLIT_OVERFLOW_INPUT = 32,
    TEST_NORM_OVERFLOW_INPUT = 64,
    TEST_JOIN_OVERFLOW_INPUT = 128
};

enum {
    TEST_EXACT,
    TEST_NONEMPTY,
    TEST_NULL,
    TEST_MAX_PATH_RESULT,
    TEST_MAX_SPLIT_RESULT,
    TEST_MAX_BASE_RESULT
};

struct test_case {
    int op;
    const char *a;
    const char *b;
    const char *ret;
    const char *base;
    unsigned flags;
    int error;
    int result_type;
};

static const struct test_case tests[] = {
#ifdef _WIN32
    { TEST_REALPATH, ".", NULL, NULL, NULL, 0, 0, TEST_NONEMPTY },
    { TEST_REALPATH, "", NULL, NULL, NULL, 0, ENOENT, TEST_NULL },

    { TEST_NORMPATH, "C:/foo/../bar", NULL, "\\\\?\\C:\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "C:foo/../bar", NULL, "C:bar", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "C:\\", NULL, "\\\\?\\C:\\", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "\\\\server\\share\\foo\\..", NULL, "\\\\?\\UNC\\server\\share", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "\\\\server\\share", NULL, "\\\\?\\UNC\\server\\share", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "\\\\?\\C:\\foo\\bar", NULL, "\\\\?\\C:\\foo\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "\\\\server", NULL, "\\\\server", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "foo/../bar", NULL, "bar", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "", NULL, ".", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, NULL, NULL, NULL, NULL, 0, EINVAL, TEST_NULL },

    /* splitpath */
    { TEST_SPLITPATH, "", NULL, ".", ".", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo", NULL, ".", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo\\", NULL, ".", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo\\bar", NULL, "foo", "bar", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo\\bar\\", NULL, "foo", "bar", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "C:", NULL, "C:", "", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "C:foo", NULL, "C:", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "C:\\foo", NULL, "C:\\", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "C:\\foo\\bar", NULL, "C:\\foo", "bar", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "C:\\", NULL, "C:\\", "C:\\", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "\\foo", NULL, "\\", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "\\\\server\\share\\file", NULL, "\\\\server\\share", "file", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "\\\\server\\share", NULL, "\\\\server\\share", "\\\\server\\share", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "\\\\?\\UNC\\server\\share\\file", NULL, "\\\\?\\UNC\\server\\share", "file", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "\\\\?\\C:\\foo", NULL, "\\\\?\\C:\\", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "\\\\.\\PhysicalDrive0", NULL, "\\\\.\\", "PhysicalDrive0", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, NULL, NULL, NULL, NULL, 0, EINVAL, TEST_NULL },

    { TEST_JOINPATH, "C:\\foo", "bar", "C:\\foo\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "C:\\foo", "\\bar", "C:\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "C:\\foo", "C:bar", "C:\\foo\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "C:\\foo", "C:\\bar", "C:\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "C:\\foo", "D:bar", "D:bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "C:\\foo", "D:\\bar", "D:\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "C:foo", "bar", "C:foo\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "C:", "bar", "C:bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "\\foo", "bar", "\\foo\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "\\\\server\\share\\foo", "\\bar", "\\\\server\\share\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "foo", "bar", "foo\\bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "foo", "", "foo\\", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "foo", NULL, NULL, NULL, 0, EINVAL, TEST_NULL },
    { TEST_JOINPATH, NULL, "bar", NULL, NULL, 0, EINVAL, TEST_NULL },

    { TEST_JOINPATH, "foo/bar", "bar", "foo/bar\\bar", NULL, TEST_B_ALIAS, 0, TEST_EXACT },

#else
    { TEST_REALPATH, ".", NULL, NULL, NULL, 0, 0, TEST_NONEMPTY },
    { TEST_REALPATH, "", NULL, NULL, NULL, 0, ENOENT, TEST_NULL },

    { TEST_NORMPATH, "/foo//bar/../baz", NULL, "/foo/baz", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "foo/../../bar", NULL, "../bar", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "foo/.", NULL, "foo", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "foo/..", NULL, ".", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "/..", NULL, "/", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "//foo/bar", NULL, "//foo/bar", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "///foo/bar", NULL, "/foo/bar", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, "", NULL, ".", NULL, 0, 0, TEST_EXACT },
    { TEST_NORMPATH, NULL, NULL, NULL, NULL, 0, EINVAL, TEST_NULL },

    /* splitpath: POSIX dirname/basename semantics */
    { TEST_SPLITPATH, "", NULL, ".", ".", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, ".", NULL, ".", ".", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "..", NULL, ".", "..", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo", NULL, ".", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo/", NULL, ".", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo///", NULL, ".", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo/bar", NULL, "foo", "bar", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo/bar/", NULL, "foo", "bar", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo///bar///", NULL, "foo", "bar", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo/..", NULL, "foo", "..", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "foo/.", NULL, "foo", ".", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "/foo", NULL, "/", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "/foo/bar", NULL, "/foo", "bar", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "/", NULL, "/", "/", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "//", NULL, "//", "//", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "///", NULL, "/", "/", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "//foo", NULL, "//", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "//foo/bar", NULL, "//foo", "bar", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "///foo", NULL, "/", "foo", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "///foo/bar", NULL, "/foo", "bar", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, "///foo///bar///", NULL, "/foo", "bar", 0, 0, TEST_EXACT },
    { TEST_SPLITPATH, NULL, NULL, NULL, NULL, 0, EINVAL, TEST_NULL },

    { TEST_JOINPATH, "foo", "bar", "foo/bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "foo", "/bar", "/bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "/", "bar", "/bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "foo/", "bar", "foo/bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "foo", "", "foo/", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "", "bar", "bar", NULL, 0, 0, TEST_EXACT },
    { TEST_JOINPATH, "foo", NULL, NULL, NULL, 0, EINVAL, TEST_NULL },
    { TEST_JOINPATH, NULL, "bar", NULL, NULL, 0, EINVAL, TEST_NULL },

    { TEST_JOINPATH, "foo/bar", "bar", "foo/bar/bar", NULL, TEST_B_ALIAS, 0, TEST_EXACT },
#endif

    { TEST_REALPATH, ".", NULL, NULL, NULL, TEST_ALLOC, 0, TEST_NONEMPTY },

    /* Boundary tests. */
    { TEST_NORMPATH, NULL, NULL, NULL, NULL, TEST_MAX_PATH_INPUT, 0, TEST_MAX_PATH_RESULT },
    { TEST_SPLITPATH, NULL, NULL, NULL, "x", TEST_MAX_SPLIT_INPUT, 0, TEST_MAX_SPLIT_RESULT },
    { TEST_SPLITPATH, NULL, NULL, ".", NULL, TEST_MAX_BASE_INPUT, 0, TEST_MAX_BASE_RESULT },
    { TEST_SPLITPATH, NULL, NULL, NULL, NULL, TEST_SPLIT_OVERFLOW_INPUT, ENAMETOOLONG, TEST_NULL },
    { TEST_JOINPATH, NULL, "x", NULL, NULL, TEST_JOIN_OVERFLOW_INPUT, ENAMETOOLONG, TEST_NULL },

#ifdef _WIN32
    { TEST_NORMPATH, NULL, NULL, NULL, NULL, TEST_NORM_OVERFLOW_INPUT, ENAMETOOLONG, TEST_NULL },
#endif
};

int main(void)
{
    char buf[PATH_MAX], before[PATH_MAX];
    const struct test_case *t;
    const char *a, *b;
    char *p;
    size_t i, j, count, offset;
    unsigned flags;
    int ok, failed = 0, have_before;
    count = sizeof(tests) / sizeof(tests[0]);
    for (i = 0; i < count; i++) {
        t = &tests[i];
        flags = t->flags;
        a = t->a;
        b = t->b;
        p = NULL;
        ok = 1;
        have_before = 0;
        errno = 0;
        buf[0] = '\0';
        /* Generate boundary-test inputs. */
        if (flags & TEST_MAX_PATH_INPUT) {
            memset(buf, 'a', PATH_MAX - 1);
            buf[PATH_MAX - 1] = '\0';
            a = buf;
        }
        else if (flags & TEST_MAX_SPLIT_INPUT) {
            memset(buf, 'a', PATH_MAX - 3);
#ifdef _WIN32
            buf[PATH_MAX - 3] = '\\';
#else
            buf[PATH_MAX - 3] = '/';
#endif
            buf[PATH_MAX - 2] = 'x';
            buf[PATH_MAX - 1] = '\0';
            a = buf;
        }
        else if (flags & TEST_MAX_BASE_INPUT) {
            memset(buf, 'a', PATH_MAX - 3);
            buf[PATH_MAX - 3] = '\0';
            a = buf;
        }
        else if (flags & TEST_SPLIT_OVERFLOW_INPUT) {
            memset(buf, 'a', PATH_MAX - 2);
            buf[PATH_MAX - 2] = '\0';
            a = buf;
        }
        else if (flags & TEST_NORM_OVERFLOW_INPUT) {
            memcpy(buf, "C:\\", 3);
            memset(buf + 3, 'a', PATH_MAX - 4);
            buf[PATH_MAX - 1] = '\0';
            a = buf;
        }
        else if (flags & TEST_JOIN_OVERFLOW_INPUT) {
            memset(buf, 'a', PATH_MAX - 2);
            buf[PATH_MAX - 2] = '\0';
            a = buf;
        }
        else if (t->op != TEST_REALPATH && a) {
            strcpy(buf, a);
            a = buf;
        }
        if (a == buf) {
            strcpy(before, buf);
            have_before = 1;
        }
        switch (t->op) {
            case TEST_REALPATH:
                p = realpath(a, flags & TEST_ALLOC ? NULL : buf);
                break;
            case TEST_NORMPATH:
                p = normpath((char *)a);
                break;
            case TEST_JOINPATH:
                if (flags & TEST_B_ALIAS) {
                    size_t n = strlen(b);
                    size_t len = strlen(buf);
                    if (n > len || strcmp(buf + len - n, b)) {
                        ok = 0;
                        break;
                    }
                    b = buf + len - n;
                }
                p = joinpath((char *)a, b);
                break;
            case TEST_SPLITPATH:
                p = splitpath((char *)a);
                break;
            default:
                ok = 0;
                break;
        }
        /* Check returned pointers. */
        if (p && t->op != TEST_REALPATH &&
            t->op != TEST_SPLITPATH && p != buf)
            ok = 0;
        if (p && t->op == TEST_REALPATH &&
            !(flags & TEST_ALLOC) && p != buf)
            ok = 0;
        /* Check NUL termination within the buffer. */
        if (p && t->op == TEST_SPLITPATH) {
            if (p < buf || p >= buf + PATH_MAX) {
                ok = 0;
            }
            else {
                offset = (size_t)(p - buf);
                if (!memchr(buf, '\0', PATH_MAX) ||
                    !memchr(p, '\0', PATH_MAX - offset))
                    ok = 0;
            }
        }
        else if (p && !memchr(p, '\0', PATH_MAX)) {
            ok = 0;
        }
        /* Check the expected splitpath result. */
        if (t->op == TEST_SPLITPATH) {
            if (t->result_type == TEST_EXACT && p) {
                if (!t->ret || !t->base ||
                    strcmp(buf, t->ret) ||
                    strcmp(p, t->base))
                    ok = 0;
            }
            else if (t->result_type == TEST_MAX_SPLIT_RESULT) {
                if (!p || strlen(buf) != PATH_MAX - 3 ||
                    strcmp(p, "x"))
                    ok = 0;
                else {
                    for (j = 0; j < PATH_MAX - 3; j++)
                        if (buf[j] != 'a')
                            ok = 0;
                }
            }
            else if (t->result_type == TEST_MAX_BASE_RESULT) {
                if (!p || strcmp(buf, ".") ||
                    strlen(p) != PATH_MAX - 3)
                    ok = 0;
                else {
                    for (j = 0; j < PATH_MAX - 3; j++)
                        if (p[j] != 'a')
                            ok = 0;
                }
            }
            else if (t->result_type == TEST_NULL && p) {
                ok = 0;
            }
        }
        else {
            switch (t->result_type) {
                case TEST_EXACT:
                    if (!p || !t->ret || strcmp(p, t->ret))
                        ok = 0;
                    break;
                case TEST_NONEMPTY:
                    if (!p || !*p)
                        ok = 0;
                    break;
                case TEST_NULL:
                    if (p)
                        ok = 0;
                    break;
                case TEST_MAX_PATH_RESULT:
                    if (!p || strlen(p) != PATH_MAX - 1)
                        ok = 0;
                    else {
                        for (j = 0; j < PATH_MAX - 1; j++)
                            if (p[j] != 'a')
                                ok = 0;
                    }
                    break;
                default:
                    ok = 0;
                    break;
            }
        }
        if (t->error && errno != t->error)
            ok = 0;
        /*
         * Failed splitpath operations are allowed to modify the input.
         * Other in-place operations retain the original test condition.
         */
        if (!p && have_before && t->op != TEST_SPLITPATH &&
            strcmp(buf, before))
            ok = 0;
        if (!ok) {
            printf("FAIL %zu: %s", i,
                have_before ? before : (a ? a : "(null)"));
            if (t->error)
                printf(" (errno: expected %d, got %d)",
                    t->error, errno);
            if (t->op == TEST_SPLITPATH && p) {
                printf(" (dir: \"%s\", base: \"%s\")", buf, p);
            }
            else if (p) {
                printf(" (result: \"%s\")", p);
            }
            putchar('\n');
            failed++;
        }
        else {
            printf("PASS %zu\n", i);
        }
        if (flags & TEST_ALLOC)
            free(p);
    }
    printf("\n%zu tests, %d failed\n", count, failed);
    return failed != 0;
}
