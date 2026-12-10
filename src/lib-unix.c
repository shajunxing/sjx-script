/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef _WIN32

#include "lib.h"
#include "path.h"
#include <dlfcn.h>
#include <elf.h>
#include <link.h>
#include <sys/auxv.h> /* getauxval */

bool reveal_exepath(const char *arg0) {
    if (exepath) {free(exepath); exepath = NULL;}
    if (exedir) {free(exedir); exedir = NULL;}
    if (exeexe) {free(exeexe); exeexe = NULL;}
    char path[PATH_MAX] = {};
    if (readlink("/proc/self/exe", path, countof(path)) > 0) goto next;
    char *execfn = (char *)getauxval(AT_EXECFN);
    if (!execfn) execfn = arg0;
    if (realpath(execfn, path)) goto next;
    /* if there are other detecting ways, add below */
    return false;
next:
    exepath = strdup(path);
    char *base = splitpath(path);
    if (!base) return false;
    exedir = strdup(path);
    exeexe = strdup(base);
    return true;
}

#if __SIZEOF_POINTER__ == 8
    #define ST_BIND ELF64_ST_BIND
    #define ST_TYPE ELF64_ST_TYPE
    #define ST_VIS  ELF64_ST_VISIBILITY
#else
    #define ST_BIND ELF32_ST_BIND
    #define ST_TYPE ELF32_ST_TYPE
    #define ST_VIS  ELF32_ST_VISIBILITY
#endif

struct enum_data {
    struct link_map *map;
    struct vm *pvm;
    struct var_scope *pvarsc;
    char *path;
};

/* Check a readable range in this object's PT_LOAD segments. */
static int elf_range(struct dl_phdr_info *p, uintptr_t a, size_t n) {
    for (ElfW(Half) i = 0; i < p->dlpi_phnum; i++) {
        const ElfW(Phdr) *h = &p->dlpi_phdr[i];
        uintptr_t lo, hi;
        if (h->p_type != PT_LOAD || !(h->p_flags & PF_R) ||
            h->p_vaddr > UINTPTR_MAX - p->dlpi_addr)
            continue;
        lo = p->dlpi_addr + h->p_vaddr;
        if (h->p_memsz > UINTPTR_MAX - lo) continue;
        hi = lo + h->p_memsz;
        if (a >= lo && a <= hi && n <= hi - a) return 1;
    }
    return 0;
}

/* Dynamic pointers can be relocated already or still be ELF virtual addresses. */
static void *elf_ptr(struct dl_phdr_info *p, ElfW(Addr) v, size_t n) {
    uintptr_t a = (uintptr_t)v;
    if (elf_range(p, a, n)) return (void *)a;
    if (v > UINTPTR_MAX - p->dlpi_addr) return NULL;
    a = p->dlpi_addr + v;
    return elf_range(p, a, n) ? (void *)a : NULL;
}

static size_t sym_limit(struct dl_phdr_info *p, ElfW(Sym) *symtab) {
    uintptr_t a = (uintptr_t)symtab;
    for (ElfW(Half) i = 0; i < p->dlpi_phnum; i++) {
        const ElfW(Phdr) *h = &p->dlpi_phdr[i];
        uintptr_t lo, hi;
        if (h->p_type != PT_LOAD || !(h->p_flags & PF_R) ||
            h->p_vaddr > UINTPTR_MAX - p->dlpi_addr)
            continue;
        lo = p->dlpi_addr + h->p_vaddr;
        if (h->p_memsz > UINTPTR_MAX - lo) continue;
        hi = lo + h->p_memsz;
        if (a >= lo && a < hi) return (hi - a) / sizeof(*symtab);
    }
    return 0;
}

static size_t gnu_count(struct dl_phdr_info *p, uint32_t *h, size_t limit) {
    uint32_t nb = h[0], off = h[1], bloom = h[2];
    size_t word = sizeof(ElfW(Addr)) / sizeof(uint32_t);
    size_t boff, coff, count = off;
    uint32_t *buckets;
    if (!nb || off > limit || bloom > (SIZE_MAX / 4 - 4) / word)
        return 0;
    boff = 4 + (size_t)bloom * word;
    if (nb > SIZE_MAX / 4 - boff) return 0;
    coff = boff + nb;
    if (!elf_range(p, (uintptr_t)h, coff * 4)) return 0;
    buckets = h + boff;
    for (uint32_t i = 0; i < nb; i++) {
        uint32_t s = buckets[i];
        if (!s) continue;
        if (s < off) return 0;
        for (;;) {
            uintptr_t ca;
            uint32_t c;
            size_t index = (size_t)(s - off);
            uintptr_t chains = (uintptr_t)(h + coff);
            if (s >= limit || index > (UINTPTR_MAX - chains) / 4) return 0;
            ca = chains + index * 4;
            if (!elf_range(p, ca, 4)) return 0;
            c = *(uint32_t *)ca;
            if ((size_t)s + 1 > count) count = (size_t)s + 1;
            if (c & 1) break;
            if (s == UINT32_MAX) return 0;
            s++;
        }
    }
    return count;
}

static void module_dtor(void *mod) {
    dlclose(mod);
}

static int enum_callback(struct dl_phdr_info *p, size_t size, void *arg) {
    struct enum_data *d = arg;
    ElfW(Dyn) *dyn = NULL;
    ElfW(Sym) *symtab = NULL;
    char *strtab = NULL;
    uint32_t *hash = NULL, *gnu = NULL;
    size_t ndyn = 0, strsz = 0, syment = sizeof(ElfW(Sym));
    int terminated = 0;
    (void)size;
    for (ElfW(Half) i = 0; i < p->dlpi_phnum; i++) {
        const ElfW(Phdr) *h = &p->dlpi_phdr[i];
        uintptr_t a;
        if (h->p_type != PT_DYNAMIC || h->p_vaddr > UINTPTR_MAX - p->dlpi_addr ||
            h->p_memsz > SIZE_MAX)
            continue;
        a = p->dlpi_addr + h->p_vaddr;
        if (a == (uintptr_t)d->map->l_ld && elf_range(p, a, h->p_memsz)) {
            dyn = (void *)a;
            ndyn = h->p_memsz / sizeof(*dyn);
            break;
        }
    }
    if (!dyn) return 0;
    for (size_t i = 0; i < ndyn; i++) {
        if (dyn[i].d_tag == DT_NULL) { terminated = 1; break; }
        switch (dyn[i].d_tag) {
            case DT_SYMTAB: symtab = elf_ptr(p, dyn[i].d_un.d_ptr, sizeof(*symtab)); break;
            case DT_STRTAB: strtab = elf_ptr(p, dyn[i].d_un.d_ptr, 1); break;
            case DT_STRSZ: strsz = dyn[i].d_un.d_val; break;
            case DT_SYMENT: syment = dyn[i].d_un.d_val; break;
            case DT_HASH: hash = elf_ptr(p, dyn[i].d_un.d_ptr, 2 * sizeof(uint32_t)); break;
            case DT_GNU_HASH: gnu = elf_ptr(p, dyn[i].d_un.d_ptr, 4 * sizeof(uint32_t)); break;
        }
    }
    if (!terminated || !symtab || !strtab || !strsz ||
        syment != sizeof(*symtab) || !elf_range(p, (uintptr_t)strtab, strsz))
        return 1;
    size_t limit = sym_limit(p, symtab), count = 0;
    if (!limit) return 1;
    if (hash) {
        if (!elf_range(p, (uintptr_t)hash, 2 * sizeof(uint32_t))) return 1;
        count = hash[1];
    } else if (gnu) {
        count = gnu_count(p, gnu, limit);
    }
    if (!count || count > limit) return 1;
    for (size_t i = 0; i < count; i++) {
        ElfW(Sym) *s = &symtab[i];
        unsigned b = ST_BIND(s->st_info), t = ST_TYPE(s->st_info);
        unsigned v = ST_VIS(s->st_other);
        uintptr_t a;
        char *name;
        if (!elf_range(p, (uintptr_t)s, sizeof(*s))) break;
        if (s->st_shndx == SHN_UNDEF || s->st_shndx == SHN_XINDEX ||
            s->st_shndx == SHN_COMMON || (b != STB_GLOBAL && b != STB_WEAK) ||
            (v != STV_DEFAULT && v != STV_PROTECTED) ||
            (t != STT_FUNC && t != STT_OBJECT && t != STT_NOTYPE) ||
            s->st_name >= strsz)
            continue;
        name = strtab + s->st_name;
        if (!*name || !memchr(name, 0, strsz - s->st_name)) continue;
        if (s->st_shndx == SHN_ABS) a = s->st_value;
        else {
            if (s->st_value > UINTPTR_MAX - p->dlpi_addr) continue;
            a = p->dlpi_addr + s->st_value;
            if (!elf_range(p, a, 1)) continue;
        }
        void *addr = (void *)a;
        // trace("%s %p", name, addr);
        decl_var_sz(d->pvm, d->pvarsc, name, alloc_value(d->pvm, vt_c_function, addr,
            dlopen(d->path, 0), module_dtor));
    }
    return 1;
}

bool import_external_module_file(struct vm *pvm, struct var_scope *pvarsc, const char *path) {
    void *handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!handle) return false;
    struct link_map *map = NULL;
    if (!handle || dlinfo(handle, RTLD_DI_LINKMAP, &map) || !map) goto failed;
    struct enum_data d = { .map = map, .pvm = pvm, .pvarsc = pvarsc, .path = (char *)path };
    dl_iterate_phdr(enum_callback, &d);
    dlclose(handle);
    return true;
failed:
    dlclose(handle);
    return false;
}

struct c_export unix_exports[] = {
    {},
};

#endif
