/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "lib.h"

static struct result c_ceil(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
    return success(alloc_number(pvm, ceil(argv[0]->body.number)));
}

static struct result c_floor(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
    return success(alloc_number(pvm, floor(argv[0]->body.number)));
}

static struct result c_modf(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
    double inte = 0;
    double frac = modf(argv[0]->body.number, &inte);
    struct value *pv = alloc_array(pvm);
    append_to_array_value(pv, alloc_number(pvm, inte));
    append_to_array_value(pv, alloc_number(pvm, frac));
    return success(pv);
}

static struct result c_round(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
    return success(alloc_number(pvm, round(argv[0]->body.number)));
}

static struct result c_trunc(struct vm *pvm, uint8_t argc, struct value **argv) {
    if (argc < 1) return failure_einval(pvm);
    if (argv[0]->body.type != vt_number) return failure_einval(pvm);
    return success(alloc_number(pvm, trunc(argv[0]->body.number)));
}

struct c_export math_exports[] = {
    {"ceil", c_func, .func = c_ceil},
    {"floor", c_func, .func = c_floor},
    {"modf", c_func, .func = c_modf},
    {"round", c_func, .func = c_round},
    {"trunc", c_func, .func = c_trunc},
    {},
};
