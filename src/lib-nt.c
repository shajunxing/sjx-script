/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#ifdef _WIN32

#include "lib.h"
#include "path.h"
#include <mmsystem.h>

bool reveal_exepath(const char *arg0) {
    if (exepath) {free(exepath); exepath = NULL;}
    if (exedir) {free(exedir); exedir = NULL;}
    if (exeexe) {free(exeexe); exeexe = NULL;}
    SetLastError(ERROR_SUCCESS);
    WCHAR wpath[PATH_MAX] = {};
    GetModuleFileNameW(NULL, wpath, countof(wpath));
    DWORD last_error = GetLastError();
    if (last_error) {winerr_to_errno(last_error); return false;}
    char path[PATH_MAX] = {};
    if (!u16s2u8s(wpath, path, countof(path))) return false;
    exepath = strdup(path);
    char *base = splitpath(path);
    if (!base) return false;
    exedir = strdup(path);
    exeexe = strdup(base);
    return true;
}

static int pe_range(size_t size, DWORD rva, size_t len) {
    return (size_t)rva <= size && len <= size - (size_t)rva;
}

static int pe_array(size_t size, DWORD rva, size_t count, size_t item) {
    return (!item || count <= SIZE_MAX / item) && pe_range(size, rva, count * item);
}

static void module_dtor(void *mod) {
    FreeLibrary((HANDLE)mod);
}

bool import_external_module_file(struct vm *pvm, struct var_scope *pvarsc, const char *path) {
    WCHAR wpath[PATH_MAX] = {};
    if (!u8s2u16s(path, wpath, countof(wpath))) return false;
    HMODULE module = LoadLibraryW(wpath);
    if (!module) {winerr_to_errno(GetLastError()); return false;}
    unsigned char *base = (unsigned char *)module;
    IMAGE_DOS_HEADER *dos = (void *)base;
    IMAGE_NT_HEADERS *nt = NULL;
    IMAGE_DATA_DIRECTORY *dir = NULL;
    IMAGE_EXPORT_DIRECTORY *exp = NULL;
    DWORD *names, *funcs = NULL;
    WORD *ords = NULL;
    size_t size = 0;
    if (!module || dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0) goto failed;
    nt = (void *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.SizeOfOptionalHeader <
        offsetof(IMAGE_OPTIONAL_HEADER, DataDirectory) + sizeof(IMAGE_DATA_DIRECTORY) * (IMAGE_DIRECTORY_ENTRY_EXPORT + 1))
        goto failed;
#ifdef _WIN64
    if (nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) goto failed;
#else
    if (nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) goto failed;
#endif
    size = nt->OptionalHeader.SizeOfImage;
    if (!size || !pe_range(size, (DWORD)dos->e_lfanew, offsetof(IMAGE_NT_HEADERS, OptionalHeader) +
        nt->FileHeader.SizeOfOptionalHeader))
        goto failed;
    dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dir->VirtualAddress || dir->Size < sizeof(*exp) || !pe_range(size, dir->VirtualAddress, dir->Size))
        goto failed;
    exp = (void *)(base + dir->VirtualAddress);
    if (!pe_array(size, exp->AddressOfNames, exp->NumberOfNames, sizeof(DWORD)) ||
        !pe_array(size, exp->AddressOfNameOrdinals, exp->NumberOfNames, sizeof(WORD)) ||
        !pe_array(size, exp->AddressOfFunctions, exp->NumberOfFunctions, sizeof(DWORD)))
        goto failed;
    names = (void *)(base + exp->AddressOfNames);
    ords = (void *)(base + exp->AddressOfNameOrdinals);
    funcs = (void *)(base + exp->AddressOfFunctions);
    for (DWORD i = 0; i < exp->NumberOfNames; i++) {
        DWORD nrva = names[i], rva;
        WORD ord = ords[i];
        char *name;
        if (ord >= exp->NumberOfFunctions || !pe_range(size, nrva, 1))
            continue;
        name = (char *)(base + nrva);
        if (!memchr(name, 0, size - nrva))
            continue;
        rva = funcs[ord];
        if (!rva || !pe_range(size, rva, 1) ||
            (rva >= dir->VirtualAddress && rva - dir->VirtualAddress < dir->Size))
            continue;
        void *addr = base + rva;
        // trace("%s %p", name, addr);
        decl_var_sz(pvm, pvarsc, name, alloc_c_function(pvm, addr,
            (void *)LoadLibraryW(wpath), module_dtor));
    }
    FreeLibrary(module);
    return true;
failed:
    FreeLibrary(module);
    return false;
}

static struct result c_PlaySound(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (PlaySoundA(argv[0]->body.string.base, NULL, SND_FILENAME | SND_NODEFAULT) == FALSE) {
        return failure_win(pvm);
    }
    return success(alloc_null(pvm));
}

static struct result c_SetConsoleTitle(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_string) return failure_einval(pvm);
    if (SetConsoleTitleA(argv[0]->body.string.base) == 0) return failure_win(pvm);
    return success(alloc_null(pvm));
}

static struct result c_GetProcessId(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_c_data) return failure_einval(pvm);
    if (argv[0]->body.c_data.destructor != nt_handle_dtor) return failure_einval(pvm);
    return success(alloc_number(pvm, (double)GetProcessId((HANDLE)argv[0]->body.c_data.data)));
}

static struct result c_GetLastError(struct vm *pvm, uint8_t argc, struct value **argv) {
    return success(alloc_number(pvm, (double)GetLastError()));
}

static struct result c_FormatMessage(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
    DWORD e = (DWORD)argv[0]->body.number;
    char *buf = NULL;
    DWORD len = FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL, e, 1033, (char *)&buf, 0, NULL);
    if (!len) return failure_win(pvm);
    while (len && (buf[len - 1] == '\r' || buf[len - 1] == '\n')) buf[--len] = 0;
    struct value *pv = alloc_sz(pvm, buf);
    LocalFree(buf);
    return success(pv);
}

static struct result c_CloseHandle(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) goto error;
    if (argv[0]->body.type != vt_c_data) goto error;
    if (argv[0]->body.c_data.destructor != nt_handle_dtor) goto error;
    if (!argv[0]->body.c_data.data) goto error;
    BOOL ret = CloseHandle(argv[0]->body.c_data.data);
    argv[0]->body.c_data.data = NULL; /* 务必置空 */
    if (ret) trace("CloseHandle error: %s", windows_error_string(GetLastError()));
    return success(alloc_null(pvm));
error:
    trace("Invalid argument, nothing to CloseHandle");
    return success(alloc_null(pvm)); /* 资源释放函数永不抛出异常 */
}

struct c_export nt_exports[] = {
    {"PlaySound", c_func, .func = c_PlaySound},
    {"SetConsoleTitle", c_func, .func = c_SetConsoleTitle},
    {"GetProcessId", c_func, .func = c_GetProcessId},
    {"GetLastError", c_func, .func = c_GetLastError},
    {"FormatMessage", c_func, .func = c_FormatMessage},
    {"CloseHandle", c_func, .func = c_CloseHandle},
    {},
};

#endif
