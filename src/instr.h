/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef SJX_INSTR_H
#define SJX_INSTR_H

#include "algo.h"

#define operand_type_list \
    X(opd_none, "") \
    X(opd_u8, "u8") \
    X(opd_u16, "u16") \
    X(opd_u32, "u32") \
    X(opd_u64, "u64") \
    X(opd_dbl, "double") \
    X(opd_str, "string")

#define X(opd, name) opd,
enum operand_type { operand_type_list };
#undef X

#define instr_list \
    X(nop) \
    X(test, opd_u8, opd_u16, opd_u32, opd_u64, opd_dbl, opd_str) \
    X(push_null) \
    X(push_true) \
    X(push_false) \
    X(push_number, opd_dbl) \
    X(push_string, opd_str) \
    X(push_empty_array) \
    X(push_empty_object) \
    X(push_function, opd_u32) \
    X(push_try_scope, opd_u32) \
    X(push_block_scope) \
    X(push_loop_scope, opd_u32, opd_u32) \
    X(pop, opd_u8) \
    X(pop_while, opd_u8) \
    X(pop_until, opd_u8) \
    X(declare_variable, opd_str) \
    X(put_variable, opd_str) \
    X(get_variable, opd_str) \
    X(jump, opd_u32) \
    X(jump_if_true, opd_u32) \
    X(jump_if_false, opd_u32) \
    X(call) \
    X(return) \
    X(get_argument, opd_u8, opd_str) \
    X(get_rest_arguments, opd_u8, opd_str) \
    X(catch, opd_str, opd_u32) \
    X(throw) \
    X(put_member) \
    X(get_member) \
    X(append_array) \
    X(spread_array) \
    X(optional_chaining) \
    X(add) \
    X(sub) \
    X(mul) \
    X(pow) \
    X(div) \
    X(mod) \
    X(eq) \
    X(ne) \
    X(lt) \
    X(le) \
    X(gt) \
    X(ge) \
    X(and) \
    X(or) \
    X(not) \
    X(typeof) \
    X(dupe, opd_u8) \
    X(swap, opd_u8, opd_u8) \
    X(break) \
    X(continue) \
    X(for_in_next, opd_u8, opd_u32) \
    X(for_of_next, opd_u8, opd_u32)

#define X(name, ...) op_##name,
enum opcode { instr_list };
#undef X

#pragma pack(push, 1)
struct bytecode {
    uint8_t *base;
    uint32_t length;
    uint32_t capacity;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct debug_line_mapping_element {
    uint32_t offset;
    uint8_t file_id;
    uint16_t line;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct debug_info {
    struct {
        struct debug_line_mapping_element *base;
        uint32_t length;
        uint32_t capacity;
    } line_mapping;
    struct {
        char **base;
        uint8_t length;
        uint8_t capacity;
    } file_names;
    bool use_custom_file_id; /* vwrite_instr用 */
    uint8_t custom_file_id; /* vwrite_instr用 */
};
#pragma pack(pop)

#define stack_frame_type_list \
    X(value, 0b1) \
    X(function_scope, 0b10) \
    X(try_scope, 0b100) \
    X(block_scope, 0b1000) \
    X(loop_scope, 0b10000)

#define X(name, value) sf_##name = value,
enum stack_frame_type { stack_frame_type_list };
#undef X

extern void vwrite_instr(struct bytecode *pbc, struct debug_info *pdbg, uint32_t *ppc, uint16_t line, uint8_t op, va_list args);
extern void write_instr(struct bytecode *pbc, struct debug_info *pdbg, uint32_t *ppc, uint16_t line, uint8_t op, ...);
extern uint8_t read_u8(struct bytecode *pbc, uint32_t *ppc);
extern uint16_t read_u16(struct bytecode *pbc, uint32_t *ppc);
extern uint32_t read_u32(struct bytecode *pbc, uint32_t *ppc);
extern uint64_t read_u64(struct bytecode *pbc, uint32_t *ppc);
extern double read_dbl(struct bytecode *pbc, uint32_t *ppc);
extern char *read_str(struct bytecode *pbc, uint32_t *ppc, uint32_t *poffs, uint32_t *plen);
shared uint8_t add_dbg_file_name(struct debug_info *pdbg, const char *file_name);
extern bool is_dbg_file_name_exists(struct debug_info *pdbg, const char *file_name);
extern bool search_dbg(struct debug_info *pdbg, uint32_t offset, uint16_t *pline, const char **pfile_name);
extern void free_dbg(struct debug_info *pdbg);
shared void fprint_asm(FILE *fp, struct bytecode *pbc, struct debug_info *pdbg);
#define print_asm(...) fprint_asm(stdout, ##__VA_ARGS__)
extern const char *version;
shared void fwrite_bin(FILE *fp, struct bytecode *pbc, struct debug_info *pdbg);
#define write_bin(...) fwrite_bin(stdout, ##__VA_ARGS__)
shared void fread_bin(FILE *fp, struct bytecode *pbc, struct debug_info *pdbg);

#endif