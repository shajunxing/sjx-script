/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "instr.h"

int main() {
//     for (;;) { // test memory leak
//         struct bytecode bc = {};
//         struct debug_info dbg = {};
//         double d = 1.234567e89;
//         printf("memory map of double %g\n", d);
//         printm(&d, sizeof(d));
//         uint32_t pc = 0;
//         add_dbg_file_name(&dbg, "test.js");
//         write_instr(&bc, &dbg, &pc, 0, op_test, 1, 2, 3, 4ull, d, "Hello,World!", 12);
//         write_instr(&bc, &dbg, &pc, 1, op_nop);
//         write_instr(&bc, &dbg, &pc, 2, op_nop);
//         write_instr(&bc, &dbg, &pc, 3, op_nop);
//         printf("bytecode length = %u\n", bc.length);
//         printm(bc.base, bc.length);
//         print_asm(&bc, &dbg);
// #define search(__arg_offset) \
//     do { \
//         uint16_t __offset = __arg_offset; \
//         uint16_t __line = 0; \
//         char *__file_name = NULL; \
//         if (search_dbg(&dbg, __offset, &__line, (const char **)&__file_name)) { \
//             printf("search offset %2u ok, line= %u, file_name= \"%s\"\n", __offset, __line, __file_name); \
//         } else { \
//             printf("search offset %2u failed\n", __offset); \
//         } \
//     } while (0)
//         search(0);
//         search(1);
//         search(2);
//         search(3);
//         search(40);
//         search(41);
//         search(42);
//         search(43);
// #undef search
//         free_list(&bc);
//         free_dbg(&dbg);
//     }
    return EXIT_SUCCESS;
}