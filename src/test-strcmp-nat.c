/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "algo.h"
#include <assert.h>

#define TEST(a, b, expected) do {             \
    int r = strcmp_nat((a), (b));             \
    assert((expected) == 0 ? r == 0 :         \
           (expected) < 0 ? r < 0 : r > 0);   \
} while (0)

int main(void) {
    /* NULL 和空字符串 */
    TEST(NULL, NULL, 0);
    TEST(NULL, "", -1);
    TEST("", NULL, 1);
    TEST("", "", 0);
    /* 自然数字排序 */
    TEST("file2", "file10", -1);
    TEST("file10", "file2", 1);
    TEST("a9", "a10", -1);
    TEST("a10", "a5", 1);
    /* 前导零 */
    TEST("a1", "a01", -1);
    TEST("a01", "a001", -1);
    TEST("a0", "a00", -1);
    /* 大小写：小写优先 */
    TEST("a", "A", -1);
    TEST("A", "a", 1);
    TEST("a", "B", -1);
    /* 数字与普通字符 */
    TEST("a1", "aA", -1);
    /* 字符串长度 */
    TEST("abc", "abcd", -1);
    TEST("abcd", "abc", 1);
    /* UTF-8：中(U+4E2D) 小于 文(U+6587) */
    TEST("\xE4\xB8\xAD", "\xE6\x96\x87", -1);
    /* é 与 e + 组合重音不是同一个字符串 */
    TEST("e\xCC\x81", "\xC3\xA9", -1);
    /* 非法 UTF-8 字节 */
    {
        const char a[] = { (char)0xFE, 0 };
        const char b[] = { (char)0xFF, 0 };
        TEST(a, b, -1);
    }
    /* 截断的 UTF-8 序列 */
    {
        const char a[] = { (char)0xE2, 0 };
        const char b[] = { (char)0xE2, (char)0x82, 0 };
        TEST(a, b, -1);
    }
    puts("All tests passed.");
    return 0;
}