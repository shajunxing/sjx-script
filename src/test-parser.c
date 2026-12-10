/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "compiler.h"

void print_comp(struct bytecode *pbc, struct debug_info *pdbg) {
    printf("bytecode length=%u\n", pbc->length);
    printm(pbc->base, pbc->length);
    printf("line_mapping length=%u\n", pdbg->line_mapping.length);
    printf("    offset file_id line\n");
    printf("    ------ ------- ----\n");
    for_each_list_element(&(pdbg->line_mapping), i, plme, {
        printf("    %6u %7u %4u\n", plme->offset, plme->file_id, plme->line);
    });
    printf("file_names length=%u\n", pdbg->file_names.length);
    for_each_list_element(&(pdbg->file_names), i, ppfn, {
        printf("    %2u %s\n", i, *ppfn);
    });
    printf("assembly\n");
    print_asm(pbc, pdbg);
}

int main(int argc, char *argv[]) {
    // if (argc < 2) {
    //     printf("Usage: %s <src> [src] [src] ...\n", argv[0]);
    //     return EXIT_FAILURE;
    // }
    // struct parser ps = {};
    // for (int i = 1; i < argc; i++) {
    //     trace("%s", argv[i]);
    //     ps.lx = read_source_file(argv[i]);
    //     add_dbg_file_name(&(ps.dbg), argv[i]);
    //     if (!parse(&ps)) {
    //         trace("Syntax error at line %u: %.*s", ps.cur.line + 1, (int)ps.cur.len, ps.cur.start);
    //         return EXIT_FAILURE;
    //     }
    //     free(ps.lx.src);
    // }
    // print_comp(&(ps.bc), &(ps.dbg));
    // printf("\n");
    // const char *fname = "temp.bin.txt";
    // FILE *fp = fopen(fname, "w");
    // fwrite_bin(fp, &(ps.bc), &(ps.dbg));
    // fclose(fp);
    // /**/
    // struct string cont = {};
    // fp = fopen(fname, "r");
    // fread_to_string(&cont, fp);
    // fclose(fp);
    // puts(cont.base);
    // free_list(&cont);
    // /**/
    // struct bytecode bc = {};
    // struct debug_info dbg = {};
    // fp = fopen(fname, "r");
    // fread_bin(fp, &bc, &dbg);
    // fclose(fp);
    // print_comp(&bc, &dbg);
    // printf("\n");
    // remove(fname);
    return EXIT_SUCCESS;
}