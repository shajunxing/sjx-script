/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "instr.h"

// #define X(opd, name) [opd] = name,
// static char *operand_type_names[] = {operand_type_list};
// #undef X

#define X(name, ...) [op_##name] = #name,
static char *opcode_names[] = {instr_list};
#undef X

#define X(name, ...) [op_##name] = {__VA_ARGS__},
static uint8_t instr_table[][8] = {instr_list};
#undef X

#define is_little_endian() (*(uint8_t *)&((uint16_t){1}) == 1)

#ifdef _WIN32
    #include <stdlib.h>
    #define bswap_16 _byteswap_ushort
    #define bswap_32 _byteswap_ulong
    #define bswap_64 _byteswap_uint64
#else
    #include <byteswap.h>
#endif

static void write_u8(struct bytecode *pbc, uint32_t *ppc, uint8_t v) {
    uint32_t len = sizeof(uint8_t);
    put_n_values_to_list(pbc, *ppc, (uint8_t *)&v, len);
    *ppc += len;
}

static void write_u16(struct bytecode *pbc, uint32_t *ppc, uint16_t v) {
    if (!is_little_endian()) {
        v = bswap_16(v);
    }
    uint32_t len = sizeof(uint16_t);
    put_n_values_to_list(pbc, *ppc, (uint8_t *)&v, len);
    *ppc += len;
}

static void write_u32(struct bytecode *pbc, uint32_t *ppc, uint32_t v) {
    if (!is_little_endian()) {
        v = bswap_32(v);
    }
    uint32_t len = sizeof(uint32_t);
    put_n_values_to_list(pbc, *ppc, (uint8_t *)&v, len);
    *ppc += len;
}

static void write_u64(struct bytecode *pbc, uint32_t *ppc, uint64_t v) {
    if (!is_little_endian()) {
        v = bswap_64(v);
    }
    uint32_t len = sizeof(uint64_t);
    put_n_values_to_list(pbc, *ppc, (uint8_t *)&v, len);
    *ppc += len;
}

__attribute__((optimize("-fno-strict-aliasing"))) void vwrite_instr(struct bytecode *pbc, struct debug_info *pdbg, uint32_t *ppc, uint16_t line, uint8_t op, va_list args) {
    if (op >= countof(instr_table)) {
        posix_die(ERANGE);
    }
    write_u8(pbc, ppc, op);
    for (int i = 0; i < countof(instr_table[op]); i++) {
        uint8_t opdt = instr_table[op][i];
        /* do not use switch-case, because needs break loop */
        if (opdt == opd_none) {
            break;
        } else if (opdt == opd_u8) {
            write_u8(pbc, ppc, (uint8_t)va_arg(args, uint32_t));
        } else if (opdt == opd_u16) {
            write_u16(pbc, ppc, (uint16_t)va_arg(args, uint32_t));
        } else if (opdt == opd_u32) {
            write_u32(pbc, ppc, (uint32_t)va_arg(args, uint32_t));
        } else if (opdt == opd_u64) {
            write_u64(pbc, ppc, (uint64_t)va_arg(args, uint64_t));
        } else if (opdt == opd_dbl) {
            double d = (double)va_arg(args, double);
            write_u64(pbc, ppc, *((uint64_t *)&d));
        } else if (opdt == opd_str) {
            char *p = (char *)va_arg(args, char *);
            uint32_t len = (uint32_t)va_arg(args, uint32_t);
            write_u32(pbc, ppc, len);
            for (uint32_t j = 0; j < len; j++) {
                write_u8(pbc, ppc, (uint8_t)p[j]);
            }
        } else {
            posix_die(EINVAL);
        }
    }
    /* add debug line mapping */
    if (pdbg && pdbg->file_names.length > 0) {
        push_to_list(&(pdbg->line_mapping),
            &((struct debug_line_mapping_element){
                .offset = *ppc,
                .file_id = pdbg->use_custom_file_id ? pdbg->custom_file_id : pdbg->file_names.length - 1,
                .line = line}));
    }
}

void write_instr(struct bytecode *pbc, struct debug_info *pdbg, uint32_t *ppc, uint16_t line, uint8_t op, ...) {
    va_list args;
    va_start(args, op);
    vwrite_instr(pbc, pdbg, ppc, line, op, args);
    va_end(args);
}

uint8_t read_u8(struct bytecode *pbc, uint32_t *ppc) {
    if (*ppc >= pbc->length) {
        return 0;
    }
    uint32_t len = min(pbc->length - *ppc, sizeof(uint8_t));
    uint8_t v = 0;
    memcpy(&v, pbc->base + *ppc, len);
    *ppc += len;
    return v;
}

uint16_t read_u16(struct bytecode *pbc, uint32_t *ppc) {
    if (*ppc >= pbc->length) {
        return 0;
    }
    uint32_t len = min(pbc->length - *ppc, sizeof(uint16_t));
    uint16_t v = 0;
    memcpy(&v, pbc->base + *ppc, len);
    if (!is_little_endian()) {
        v = bswap_16(v);
    }
    *ppc += len;
    return v;
}

uint32_t read_u32(struct bytecode *pbc, uint32_t *ppc) {
    if (*ppc >= pbc->length) {
        return 0;
    }
    uint32_t len = min(pbc->length - *ppc, sizeof(uint32_t));
    uint32_t v = 0;
    memcpy(&v, pbc->base + *ppc, len);
    if (!is_little_endian()) {
        v = bswap_32(v);
    }
    *ppc += len;
    return v;
}

uint64_t read_u64(struct bytecode *pbc, uint32_t *ppc) {
    if (*ppc >= pbc->length) {
        return 0;
    }
    uint32_t len = min(pbc->length - *ppc, sizeof(uint64_t));
    uint64_t v = 0;
    memcpy(&v, pbc->base + *ppc, len);
    if (!is_little_endian()) {
        v = bswap_64(v);
    }
    *ppc += len;
    return v;
}

__attribute__((optimize("-fno-strict-aliasing"))) double read_dbl(struct bytecode *pbc, uint32_t *ppc) {
    uint64_t v = read_u64(pbc, ppc);
    return *((double *)&v);
}

char *read_str(struct bytecode *pbc, uint32_t *ppc, uint32_t *poffs, uint32_t *plen) {
    uint32_t len = read_u32(pbc, ppc);
    if (poffs) {
        *poffs = *ppc;
    }
    char *str = (char *)(pbc->base + *ppc);
    *ppc += len;
    if (plen) {
        *plen = len;
    }
    return str;
}

uint8_t add_dbg_file_name(struct debug_info *pdbg, const char *file_name) {
    push_to_list(&(pdbg->file_names), &((char *){strdup(file_name)}));
    return pdbg->file_names.length - 1;
}

bool is_dbg_file_name_exists(struct debug_info *pdbg, const char *file_name) {
    for_each_list_element(&(pdbg->file_names), i, pp, {
        if (strcmp(*pp, file_name) == 0) return true;
    });
    return false;
}

static int line_mapping_comparator(const void *lhs, const void *rhs) {
    return ((const struct debug_line_mapping_element *)lhs)->offset -
           ((const struct debug_line_mapping_element *)rhs)->offset;
}

bool search_dbg(struct debug_info *pdbg, uint32_t offset, uint16_t *pline, const char **pfile_name) {
    struct debug_line_mapping_element *p = bsearch(
        &((struct debug_line_mapping_element){.offset = offset}),
        pdbg->line_mapping.base,
        pdbg->line_mapping.length,
        sizeof(struct debug_line_mapping_element),
        line_mapping_comparator);
    if (p) {
        if (pline) {
            *pline = p->line;
        }
        if (pfile_name && pdbg->file_names.length > p->file_id) {
            *pfile_name = pdbg->file_names.base[p->file_id];
        }
        return true;
    } else {
        return false;
    }
}

void free_dbg(struct debug_info *pdbg) {
    free_list(&(pdbg->line_mapping));
    for_each_list_element(&(pdbg->file_names), i, ppfn, {
        free(*ppfn);
    });
    free_list(&(pdbg->file_names));
}

void fprint_asm(FILE *fp, struct bytecode *pbc, struct debug_info *pdbg) {
    struct debug_line_mapping_element *plme = NULL;
    if (pdbg && pdbg->line_mapping.length) plme = pdbg->line_mapping.base;
    int last_file_id = -1, last_line = -1;
    for (uint32_t pc = 0; pc < pbc->length;) {
        int w = fprintf(fp, "%5u  ", pc);
        uint8_t op = read_u8(pbc, &pc);
        if (op >= countof(instr_table)) {
            w += fprintf(fp, "Invalid opcode %u\n", op);
            goto failed;
        }
        w += fprintf(fp, "%19s  ", opcode_names[op]);
        for (int i = 0; i < countof(instr_table[op]); i++) {
            uint8_t opdt = instr_table[op][i];
            if (opdt == opd_none) {
                break;
            }
            if (i > 0) {
                w += fprintf(fp, ", ");
            }
            if (opdt == opd_u8) {
                w += fprintf(fp, "%u", read_u8(pbc, &pc));
            } else if (opdt == opd_u16) {
                w += fprintf(fp, "%u", read_u16(pbc, &pc));
            } else if (opdt == opd_u32) {
                w += fprintf(fp, "%u", read_u32(pbc, &pc));
            } else if (opdt == opd_u64) {
                w += fprintf(fp, "%" PRIu64, read_u64(pbc, &pc));
            } else if (opdt == opd_dbl) {
                w += fprintf(fp, "%g", read_dbl(pbc, &pc));
            } else if (opdt == opd_str) {
                uint32_t len;
                char *str = read_str(pbc, &pc, NULL, &len);
                char *esc = memesc(str, len);
                w += fprintf(fp, "\"%s\"", esc);
                free(esc);
            } else {
                w += fprintf(fp, "Invalid operand type %u\n", opdt);
                goto failed;
            }
        }
        while (plme && plme->offset < pc) {
            plme++;
            if (plme >= pdbg->line_mapping.base + pdbg->line_mapping.length) {
                plme = NULL;
                break;
            }
        }
        if (plme && plme->offset == pc) {
            if (plme->line != last_line) {
                last_line = plme->line;
                if (plme->file_id != last_file_id) {
                    last_file_id = plme->file_id;
                    fprintf(fp, "%*s; %s:%u", 40 - w, "",
                        pdbg->file_names.base[plme->file_id], plme->line + 1);
                } else {
                    fprintf(fp, "%*s; %u", 40 - w, "", plme->line + 1);
                }
            }
        }
        fputs("\n", fp);
    }
failed:
    (void)0;
}

const char *version = "sjx script 2";
static const char *begin_bc = "byte code";
static const char *begin_lm = "line mapping";
static const char *begin_fn = "file names";
// static const char *end = "end";
static const char *indent = "    ";

void fwrite_bin(FILE *fp, struct bytecode *pbc, struct debug_info *pdbg) {
    static char hex[] = "0123456789abcdef";
    fprintf(fp, "%s\n", version);
    if (pbc) {
        fprintf(fp, "%s\n", begin_bc);
        fputs(indent, fp);
        for_each_list_element(pbc, i, pbyte, {
            if (i > 0) {
                if (i % 16 == 0) {
                    fputc('\n', fp);
                    fputs(indent, fp);
                } else fputc(',', fp);
            }
            uint8_t hi = *pbyte >> 4;
            if (hi) fputc(hex[hi], fp);
            fputc(hex[*pbyte & 0b1111], fp);
        });
        fputc('\n', fp);
        // fprintf(fp, "%s\n", end);
    }
    if (pdbg) {
        fprintf(fp, "%s\n", begin_lm);
        fputs(indent, fp);
        for_each_list_element(&(pdbg->line_mapping), i, plme, {
            if (i > 0) {
                if (i % 4 == 0) {
                    fputc('\n', fp);
                    fputs(indent, fp);
                } else fputc(';', fp);
            }
            fprintf(fp, "%u,%u,%u", plme->offset, plme->file_id, plme->line);
        });
        fputc('\n', fp);
        // fprintf(fp, "%s\n", end);
        fprintf(fp, "%s\n", begin_fn);
        for_each_list_element(&(pdbg->file_names), i, ppfn, {
            fputs(indent, fp);
            fputs(*ppfn, fp);
            fputc('\n', fp);
        });
        // fprintf(fp, "%s\n", end);
    }
}

#ifndef _WIN32
    #define strtok_s strtok_r /* gcc has no strtok_s even if #define __STDC_WANT_LIB_EXT1__ 1 */
#endif

void fread_bin(FILE *fp, struct bytecode *pbc, struct debug_info *pdbg) {
    struct string line = {};
    if (freadline_to_string(&line, fp) == EOF) posix_die(EINVAL);
    if (strcmp(line.base, version)) posix_die(EINVAL);
    enum { none,
        bc,
        lm,
        fn } stat = none;
    for (;;) {
        clear_list(&line);
        if (freadline_to_string(&line, fp) == EOF) break;
        if (strcmp(line.base, begin_bc) == 0) {
            stat = bc;
        } else if (strcmp(line.base, begin_lm) == 0) {
            stat = lm;
        } else if (strcmp(line.base, begin_fn) == 0) {
            stat = fn;
            // } else if (strcmp(line.base, end) == 0) {
            //     stat = none;
        } else if (strncmp(line.base, indent, strlen(indent)) == 0) {
            char *start = line.base + strlen(indent);
            if (stat == bc && pbc) {
                char *ctx = NULL;
                char *tok = strtok_s(start, ",", &ctx);
                while (tok) {
                    errno = 0; /* since several bugs appears in windows/linux, prevent here */
                    long b = strtol(tok, NULL, 16);
                    if (errno) posix_die(errno);
                    push_to_list(pbc, &((uint8_t){(uint8_t)b}));
                    tok = strtok_s(NULL, ",", &ctx);
                }
            } else if (stat == lm && pdbg) {
                char *ctx = NULL;
                char *tok = strtok_s(start, ";", &ctx);
                while (tok) {
                    char *ctx2 = NULL;
                    char *tok2 = strtok_s(tok, ",", &ctx2);
                    if (tok2) {
                        long offset = atol(tok2);
                        tok2 = strtok_s(NULL, ",", &ctx2);
                        if (tok2) {
                            long file_id = atol(tok2);
                            tok2 = strtok_s(NULL, ",", &ctx2);
                            if (tok2) {
                                long line = atol(tok2);
                                push_to_list(&(pdbg->line_mapping),
                                    &((struct debug_line_mapping_element){
                                        .offset = (uint32_t)offset,
                                        .file_id = (uint8_t)file_id,
                                        .line = (uint16_t)line}));
                            }
                        }
                    }
                    tok = strtok_s(NULL, ";", &ctx);
                }
            } else if (stat == fn && pdbg) {
                push_to_list(&(pdbg->file_names), &((char *){strdup(start)}));
            }
        } else {
            stat = none;
        }
    }
    free_list(&line);
}