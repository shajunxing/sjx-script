/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "compiler.h"

#define error(__arg_pps) longjmp((__arg_pps)->jb, 1) /* syntax error */
#define save_ident(__arg_pps, __arg_id, __arg_idlen) \
    do { \
        __arg_id = __arg_pps->cur.start; \
        __arg_idlen = __arg_pps->cur.len; \
        if (__arg_idlen > UINT8_MAX) { \
            error(__arg_pps); /* too long */ \
        } \
    } while (0)

static enum token_type peek(struct parser *pps) {
    return pps->cur.type;
}

static enum token_type advance(struct parser *pps) {
    enum token_type last = pps->cur.type;
    do {
        pps->cur = next_token(&(pps->lx));
        // printf("pps->cur: %u %.*s\n", pps->cur.type, (int)pps->cur.len, pps->cur.start);
    } while (pps->cur.type == tok_comment);
    if (pps->cur.type == tok_error) {
        error(pps);
    }
    return last;
}

// static bool accept(struct parser *pps, enum token_type t) {
//     if (peek(pps) == t) {
//         advance(pps);
//         return true;
//     }
//     return false;
// }

static void expect(struct parser *pps, enum token_type t) {
    if (peek(pps) != t) {
        error(pps);
    };
    advance(pps);
}

static void patch(struct parser *pps, uint32_t pc, uint8_t op, ...) {
    va_list args;
    va_start(args, op);
    vwrite_instr(&(pps->bc), NULL, &pc, 0, op, args);
    va_end(args);
}

static void emit(struct parser *pps, uint8_t op, ...) {
    va_list args;
    va_start(args, op);
    uint32_t pc = pps->bc.length;
    vwrite_instr(&(pps->bc), &(pps->dbg), &pc, pps->lx.line, op, args);
    va_end(args);
}

static void parse_statement(struct parser *pps, bool is_in_loop);

static void parse_expression(struct parser *pps);

static void parse_function(struct parser *pps) {
    uint32_t d0, d1, d2; /* d means delta */
    char *id;
    uint32_t idlen;
    uint16_t idx;
    d0 = pps->bc.length;
    emit(pps, op_jump, 0);
    d1 = pps->bc.length;
    expect(pps, tok_l_paren);
    if (peek(pps) == tok_r_paren) {
        advance(pps);
    } else {
        // emit(pps, op_first_argument);
        // for (;;) {
        //     if (peek(pps) == tok_spread) {
        //         advance(pps);
        //         if (peek(pps) != tok_ident) {
        //             error(pps);
        //         }
        //         emit(pps, op_get_rest_arguments, pps->cur.start, pps->cur.len);
        //         advance(pps);
        //         expect(pps, tok_r_paren);
        //         break;
        //     } else {
        //         if (peek(pps) != tok_ident) {
        //             error(pps);
        //         }
        //         save_ident(pps, id, idlen);
        //         advance(pps);
        //         if (peek(pps) == tok_asgn) {
        //             advance(pps);
        //             parse_expression(pps);
        //         }
        //         emit(pps, op_get_next_argument, id, idlen);
        //         if (peek(pps) == tok_comma) {
        //             advance(pps);
        //             continue;
        //         } else if (peek(pps) == tok_r_paren) {
        //             advance(pps);
        //             break;
        //         } else {
        //             error(pps);
        //         }
        //     }
        // }
        for (idx = 0;; idx++) {
            // printf("%u ", idx);
            if (idx > (UINT8_MAX - 1)) { /* idx is 255, from 0-254 are 255 numbers, and next is 256, illegal */
                error(pps); /* too much arguments */
            }
            if (peek(pps) == tok_spread) {
                advance(pps);
                if (peek(pps) != tok_ident) {
                    error(pps);
                }
                emit(pps, op_get_rest_arguments, (uint8_t)idx, pps->cur.start, pps->cur.len);
                advance(pps);
                expect(pps, tok_r_paren);
                break;
            } else {
                if (peek(pps) != tok_ident) {
                    error(pps);
                }
                save_ident(pps, id, idlen);
                advance(pps);
                if (peek(pps) == tok_asgn) {
                    advance(pps);
                    parse_expression(pps);
                }
                emit(pps, op_get_argument, (uint8_t)idx, id, idlen);
                if (peek(pps) == tok_comma) {
                    advance(pps);
                    continue;
                } else if (peek(pps) == tok_r_paren) {
                    advance(pps);
                    break;
                } else {
                    error(pps);
                }
            }
        }
    }
    expect(pps, tok_l_brace);
    while (peek(pps) != tok_r_brace) {
        parse_statement(pps, false);
    }
    advance(pps);
    emit(pps, op_return); /* add a default 'return' at function end */
    d2 = pps->bc.length;
    emit(pps, op_push_function, d1);
    patch(pps, d0, op_jump, d2);
}

static void parse_value(struct parser *pps) {
    char *unesc;
    size_t unlen;
    uint32_t unlen32;
    switch (peek(pps)) {
    case tok_null:
        emit(pps, op_push_null);
        advance(pps);
        break;
    case tok_true:
        emit(pps, op_push_true);
        advance(pps);
        break;
    case tok_false:
        emit(pps, op_push_false);
        advance(pps);
        break;
    case tok_number:
        emit(pps, op_push_number, pps->cur.num);
        advance(pps);
        break;
    case tok_string:
        if (pps->cur.len < 2) {
            error(pps);
        }
        unesc = memuesc(pps->cur.start + 1, pps->cur.len - 2, &unlen);
        safe_cast(unlen32, unlen);
        emit(pps, op_push_string, unesc, unlen);
        free(unesc);
        advance(pps);
        break;
    case tok_l_bracket:
        emit(pps, op_push_empty_array);
        advance(pps);
        if (peek(pps) == tok_r_bracket) {
            advance(pps);
        } else {
            for (;;) {
                if (peek(pps) == tok_spread) {
                    advance(pps);
                    parse_expression(pps);
                    emit(pps, op_spread_array);
                } else {
                    parse_expression(pps);
                    emit(pps, op_append_array);
                }
                if (peek(pps) == tok_comma) {
                    advance(pps);
                    continue;
                } else if (peek(pps) == tok_r_bracket) {
                    advance(pps);
                    break;
                } else {
                    error(pps);
                }
            }
        }
        break;
    case tok_l_brace:
        emit(pps, op_push_empty_object);
        advance(pps);
        if (peek(pps) == tok_r_brace) {
            advance(pps);
        } else {
            for (;;) {
                if (peek(pps) == tok_string) {
                    if (pps->cur.len < 2) {
                        error(pps);
                    }
                    unesc = memuesc(pps->cur.start + 1, pps->cur.len - 2, &unlen);
                    safe_cast(unlen32, unlen);
                    emit(pps, op_push_string, unesc, unlen);
                    free(unesc);
                } else if (peek(pps) == tok_ident) {
                    emit(pps, op_push_string, pps->cur.start, pps->cur.len);
                } else {
                    error(pps);
                }
                advance(pps);
                expect(pps, tok_colon);
                parse_expression(pps);
                emit(pps, op_put_member);
                if (peek(pps) == tok_comma) {
                    advance(pps);
                    continue;
                } else if (peek(pps) == tok_r_brace) {
                    advance(pps);
                    break;
                } else {
                    error(pps);
                }
            }
        }
        break;
    case tok_function:
        advance(pps);
        parse_function(pps);
        break;
    default:
        error(pps);
    }
}

#define accessor_type_list \
    X(at_value) \
    X(at_identifier) \
    X(at_member_access) \
    X(at_optional_chaining)

#define X(name) name,
enum accessor_type { accessor_type_list };
#undef X

#pragma pack(push, 1)
struct accessor {
    enum accessor_type type;
    char *ident_start;
    uint32_t ident_len;
};
#pragma pack(pop)

static void accessor_put(struct parser *pps, struct accessor acc) {
    switch (acc.type) { /* previous parsed type */
    case at_identifier:
        emit(pps, op_put_variable, acc.ident_start, acc.ident_len);
        break;
    case at_member_access:
        emit(pps, op_put_member);
        emit(pps, op_pop, 1); /* is lvalue, cleanup evstack */
        break;
    default:
        error(pps);
    }
}

static void accessor_get(struct parser *pps, struct accessor acc) {
    switch (acc.type) { /* previous parsed type */
    case at_identifier:
        emit(pps, op_get_variable, acc.ident_start, acc.ident_len);
        break;
    case at_member_access:
        emit(pps, op_get_member);
        break;
    case at_optional_chaining:
        emit(pps, op_optional_chaining);
        break;
    default:
        break;
    }
}

static void parse_additive_expression(struct parser *pps);

static void parse_accessor(struct parser *pps, struct accessor *acc /* out */) {
    uint16_t idx;
    bool bind = false; /* indicate next chaining function call must consume binding value */
beginning:
    if (peek(pps) == tok_l_paren) {
        advance(pps);
        parse_expression(pps);
        expect(pps, tok_r_paren);
        acc->type = at_value;
    } else if (peek(pps) == tok_ident) {
        acc->ident_start = pps->cur.start;
        acc->ident_len = pps->cur.len;
        advance(pps);
        acc->type = at_identifier;
    } else {
        parse_value(pps);
        acc->type = at_value;
    }
    for (;;) {
        if (peek(pps) == tok_l_bracket) {
            advance(pps);
            accessor_get(pps, *acc);
            parse_additive_expression(pps);
            expect(pps, tok_r_bracket);
            acc->type = at_member_access;
        } else if (peek(pps) == tok_member_access) {
            advance(pps);
            accessor_get(pps, *acc);
            if (peek(pps) == tok_ident) {
                emit(pps, op_push_string, pps->cur.start, pps->cur.len);
                advance(pps);
                acc->type = at_member_access;
            } else {
                error(pps);
            }
        } else if (peek(pps) == tok_optional_chaining) {
            advance(pps);
            accessor_get(pps, *acc);
            if (peek(pps) == tok_ident) {
                emit(pps, op_push_string, pps->cur.start, pps->cur.len);
                advance(pps);
                acc->type = at_optional_chaining;
            } else {
                error(pps);
            }
        } else if (peek(pps) == tok_double_colon) {
            advance(pps);
            accessor_get(pps, *acc);
            bind = true;
            goto beginning; /* following parse must reset to beginning state */
        } else if (peek(pps) == tok_l_paren) {
            advance(pps); /* function call */
            accessor_get(pps, *acc);
            emit(pps, op_push_empty_array);
            idx = 0;
            if (bind) { /* treat bind (::) value as first argument */
                emit(pps, op_swap, 0, 2);
                emit(pps, op_swap, 1, 2);
                emit(pps, op_append_array);
                idx++;
            }
            bind = false; /* bind value is consumed */
            if (peek(pps) == tok_r_paren) {
                advance(pps);
            } else {
                for (;;) {
                    // printf("%u ", idx);
                    if (idx > (UINT8_MAX - 1)) { /* idx is 255, from 0-254 are 255 numbers, and next is 256, illegal */
                        error(pps); /* too much arguments (num of spread arguments overflow will be checked at runtime) */
                    }
                    if (peek(pps) == tok_spread) {
                        advance(pps);
                        parse_expression(pps);
                        emit(pps, op_spread_array);
                        idx++;
                    } else {
                        parse_expression(pps);
                        emit(pps, op_append_array);
                        idx++;
                    }
                    if (peek(pps) == tok_comma) {
                        advance(pps);
                        continue;
                    } else if (peek(pps) == tok_r_paren) {
                        advance(pps);
                        break;
                    } else {
                        error(pps);
                    }
                }
            }
            emit(pps, op_call); /* return address is always next of call */
            acc->type = at_value; /* it is value now */
        } else {
            break;
        }
    }
    if (bind) {
        error(pps);
    }
}

static void parse_access_call_expression(struct parser *pps) {
    struct accessor acc;
    parse_accessor(pps, &acc);
    accessor_get(pps, acc);
}

static bool is_prefix_operator(enum token_type tok) {
    return tok == tok_not || tok == tok_plus || tok == tok_minus || tok == tok_typeof;
}

static void parse_prefix_expression(struct parser *pps) {
    enum token_type tok = peek(pps);
    if (is_prefix_operator(tok)) {
        if (tok == tok_minus) {
            emit(pps, op_push_number, 0.0);
        }
        advance(pps);
        parse_access_call_expression(pps);
        switch (tok) {
        case tok_typeof:
            emit(pps, op_typeof);
            break;
        case tok_not:
            emit(pps, op_not);
            break;
        case tok_minus:
            emit(pps, op_sub);
            break;
        default:
            break;
        }
    } else {
        parse_access_call_expression(pps);
    }
}

static void parse_exponential_expression(struct parser *pps) {
    parse_prefix_expression(pps);
    while (peek(pps) == tok_exp) {
        advance(pps);
        parse_prefix_expression(pps);
        emit(pps, op_pow);
    }
}

static void parse_multiplicative_expression(struct parser *pps) {
    enum token_type tok;
    parse_exponential_expression(pps);
    while (peek(pps) == tok_mul || peek(pps) == tok_div || peek(pps) == tok_mod) {
        tok = peek(pps);
        advance(pps);
        parse_exponential_expression(pps);
        switch (tok) {
        case tok_mul:
            emit(pps, op_mul);
            break;
        case tok_div:
            emit(pps, op_div);
            break;
        case tok_mod:
            emit(pps, op_mod);
            break;
        default:
            break;
        }
    }
}

/* needed by parse_accessor() */
static void parse_additive_expression(struct parser *pps) {
    enum token_type tok;
    parse_multiplicative_expression(pps);
    while (peek(pps) == tok_plus || peek(pps) == tok_minus) {
        tok = peek(pps);
        advance(pps);
        parse_multiplicative_expression(pps);
        switch (tok) {
        case tok_plus:
            emit(pps, op_add);
            break;
        case tok_minus:
            emit(pps, op_sub);
            break;
        default:
            break;
        }
    }
}

static void parse_relational_expression(struct parser *pps) {
    enum token_type tok;
    parse_additive_expression(pps);
    tok = peek(pps);
    if (tok == tok_eq || tok == tok_ne || tok == tok_lt || tok == tok_le || tok == tok_gt || tok == tok_ge) {
        advance(pps);
        parse_additive_expression(pps);
        switch (tok) {
        case tok_eq:
            emit(pps, op_eq);
            break;
        case tok_ne:
            emit(pps, op_ne);
            break;
        case tok_lt:
            emit(pps, op_lt);
            break;
        case tok_le:
            emit(pps, op_le);
            break;
        case tok_gt:
            emit(pps, op_gt);
            break;
        case tok_ge:
            emit(pps, op_ge);
            break;
        default:
            break;
        }
    }
}

static void parse_logical_and_expression(struct parser *pps) {
    struct {
        uint32_t *base;
        uint8_t length;
        uint8_t capacity;
    } darr = {};
    uint32_t d0;
    parse_relational_expression(pps);
    while (peek(pps) == tok_and) { /* if some expression is false, remained will be skipped */
        emit(pps, op_dupe, 0); /* jump will eat value, so dupe one */
        push_to_list(&darr, &(pps->bc.length));
        emit(pps, op_jump_if_false, 0);
        advance(pps);
        parse_relational_expression(pps);
        emit(pps, op_and);
    }
    d0 = pps->bc.length;
    for_each_list_element(&darr, i, pd, {
        patch(pps, *pd, op_jump_if_false, d0);
    });
    free_list(&darr);
}

static void parse_logical_or_expression(struct parser *pps) {
    struct {
        uint32_t *base;
        uint8_t length;
        uint8_t capacity;
    } darr = {};
    uint32_t d0;
    parse_logical_and_expression(pps);
    while (peek(pps) == tok_or) { /* if some expression is true, remained will be skipped */
        emit(pps, op_dupe, 0); /* jump will eat value, so dupe one */
        push_to_list(&darr, &(pps->bc.length));
        emit(pps, op_jump_if_true, 0);
        advance(pps);
        parse_logical_and_expression(pps);
        emit(pps, op_or);
    }
    d0 = pps->bc.length;
    for_each_list_element(&darr, i, pd, {
        patch(pps, *pd, op_jump_if_true, d0);
    });
    free_list(&darr);
}

/* parse ternary expression at first */
static void parse_expression(struct parser *pps) {
    uint32_t d0, d1, d2, d3;
    parse_logical_or_expression(pps);
    if (peek(pps) == tok_question) {
        /* op_ternary wrongly run both sides of ':', for example, 'a == null ? "Hello" : "Hello, " + a' will failed if a is null, now op_ternary removed and replaced with op_jump family */
        d0 = pps->bc.length;
        emit(pps, op_jump_if_false, 0); /* jmp_f to right side of ':' */
        advance(pps);
        parse_logical_or_expression(pps);
        d1 = pps->bc.length;
        emit(pps, op_jump, 0); /* jmp to last instruction + 1 */
        d2 = pps->bc.length;
        expect(pps, tok_colon);
        parse_logical_or_expression(pps);
        d3 = pps->bc.length; /* last instruction + 1 */
        patch(pps, d0, op_jump_if_false, d2);
        patch(pps, d1, op_jump, d3);
    }
}

static void parse_assignment_expression(struct parser *pps) {
    enum token_type tok;
    struct accessor acc;
    parse_accessor(pps, &acc);
    tok = peek(pps);
    if (tok == tok_asgn) { /* assignment is optional, for example, function call is l-value but not need assignment */
        if (acc.type != at_identifier && acc.type != at_member_access) {
            error(pps);
        }
        advance(pps);
        parse_expression(pps);
        accessor_put(pps, acc);
    } else if (tok == tok_plus_asgn || tok == tok_minus_asgn || tok == tok_mul_asgn || tok == tok_exp_asgn || tok == tok_div_asgn || tok == tok_mod_asgn || tok == tok_and_asgn || tok == tok_or_asgn || tok == tok_plus_plus || tok == tok_minus_minus) {
        if (acc.type != at_identifier && acc.type != at_member_access) {
            error(pps);
        }
        /* first, get value */
        if (acc.type == at_member_access) {
            emit(pps, op_dupe, 1);
            emit(pps, op_dupe, 1);
        }
        accessor_get(pps, acc);
        advance(pps);
        switch (tok) {
        case tok_plus_asgn:
            parse_expression(pps);
            emit(pps, op_add);
            break;
        case tok_minus_asgn:
            parse_expression(pps);
            emit(pps, op_sub);
            break;
        case tok_mul_asgn:
            parse_expression(pps);
            emit(pps, op_mul);
            break;
        case tok_exp_asgn:
            parse_expression(pps);
            emit(pps, op_pow);
            break;
        case tok_div_asgn:
            parse_expression(pps);
            emit(pps, op_div);
            break;
        case tok_mod_asgn:
            parse_expression(pps);
            emit(pps, op_mod);
            break;
        case tok_and_asgn:
            parse_expression(pps);
            emit(pps, op_and);
            break;
        case tok_or_asgn:
            parse_expression(pps);
            emit(pps, op_or);
            break;
        case tok_plus_plus:
            emit(pps, op_push_number, 1.0);
            emit(pps, op_add);
            break;
        case tok_minus_minus:
            emit(pps, op_push_number, 1.0);
            emit(pps, op_sub);
            break;
        default:
            break;
        }
        accessor_put(pps, acc);
    } else { // no assignment, just clear stack
        switch (acc.type) {
        case at_value:
            emit(pps, op_pop, 1);
            break;
        case at_member_access:
        case at_optional_chaining:
            emit(pps, op_pop, 2);
            break;
        default:
            break;
        }
    }
}

static void parse_declaration_expression(struct parser *pps) {
    // printf("parse_declaration_expression\n");
    char *id;
    uint32_t idlen;
    expect(pps, tok_let);
    for (;;) {
        if (peek(pps) != tok_ident) {
            error(pps);
        }
        save_ident(pps, id, idlen);
        advance(pps);

        // if (peek(pps) == tok_asgn) {
        //     advance(pps);
        //     parse_expression(pps);
        // } else {
        //     emit(pps, op_push_null);
        // }
        // emit(pps, op_declare_variable, id, idlen);

        /* 2026-08-31 解决函数闭包不包含自己的问题 */
        emit(pps, op_push_null);
        emit(pps, op_declare_variable, id, idlen);
        if (peek(pps) == tok_asgn) {
            advance(pps);
            parse_expression(pps);
            emit(pps, op_put_variable, id, idlen);
        }

        if (peek(pps) == tok_comma) {
            advance(pps);
            continue;
        } else {
            break;
        }
    }
}

/* to avoid such as "if(...)let a...;" "while(...)let a...;" */
static void parse_embedded_statement(struct parser *pps, bool is_in_loop) {
    if (peek(pps) == tok_let) {
        error(pps);
    }
    parse_statement(pps, is_in_loop);
}

/* needed by parse_function() */
static void parse_statement(struct parser *pps, bool is_in_loop) {
    // printf("parse_statement\n");
    uint32_t d0, d1, d2, d3, d4, d5, d6, d7;
    char *id;
    uint32_t idlen;
    enum { classic_for,
        for_in,
        for_of } for_type;
    struct accessor acc;
    if (peek(pps) == tok_semicolon) {
        advance(pps);
    } else if (peek(pps) == tok_l_brace) { /* DONT use accept(), _stack_forward will record token */
        emit(pps, op_push_block_scope);
        advance(pps);
        while (peek(pps) != tok_r_brace) {
            parse_statement(pps, is_in_loop);
        }
        emit(pps, op_pop, 1);
        advance(pps);
    } else if (peek(pps) == tok_if) {
        advance(pps);
        expect(pps, tok_l_paren);
        parse_expression(pps);
        d0 = pps->bc.length;
        emit(pps, op_jump_if_false, 0); /* jmp_f to 'else' or last instruction + 1 */
        expect(pps, tok_r_paren);
        parse_embedded_statement(pps, is_in_loop);
        d1 = pps->bc.length;
        emit(pps, op_jump, 0); /* jmp tp last instruction + 1 */
        d2 = pps->bc.length;
        if (peek(pps) == tok_else) {
            advance(pps);
            parse_embedded_statement(pps, is_in_loop);
        }
        d3 = pps->bc.length; /* last instruction + 1 */
        patch(pps, d0, op_jump_if_false, d2);
        patch(pps, d1, op_jump, d3);
    } else if (peek(pps) == tok_while) {
        advance(pps);
        d0 = pps->bc.length;
        emit(pps, op_push_loop_scope, 0, 0);
        expect(pps, tok_l_paren);
        d1 = pps->bc.length; /* loop entry */
        parse_expression(pps);
        d2 = pps->bc.length;
        emit(pps, op_jump_if_false, 0);
        expect(pps, tok_r_paren);
        parse_embedded_statement(pps, true);
        emit(pps, op_jump, d1);
        d3 = pps->bc.length;
        emit(pps, op_pop, 1);
        d4 = pps->bc.length;
        patch(pps, d0, op_push_loop_scope, d1, d4);
        patch(pps, d2, op_jump_if_false, d3);
    } else if (peek(pps) == tok_do) {
        advance(pps);
        d0 = pps->bc.length;
        emit(pps, op_push_loop_scope, 0, 0);
        d1 = pps->bc.length;
        parse_embedded_statement(pps, true);
        expect(pps, tok_while);
        expect(pps, tok_l_paren);
        parse_expression(pps);
        emit(pps, op_jump_if_true, d1);
        expect(pps, tok_r_paren);
        expect(pps, tok_semicolon);
        emit(pps, op_pop, 1);
        d2 = pps->bc.length;
        patch(pps, d0, op_push_loop_scope, d1, d2);
    } else if (peek(pps) == tok_for) {
        advance(pps);
        d0 = pps->bc.length;
        emit(pps, op_push_loop_scope, 0, 0);
        expect(pps, tok_l_paren);
        if (peek(pps) == tok_let) {
            advance(pps);
            if (peek(pps) != tok_ident) {
                error(pps);
            }
            save_ident(pps, id, idlen);
            advance(pps);
            if (peek(pps) == tok_asgn) {

                // advance(pps);
                // parse_expression(pps);
                // emit(pps, op_declare_variable, id, idlen);

                /* 2026-08-31 解决函数闭包不包含自己的问题 */
                emit(pps, op_push_null);
                emit(pps, op_declare_variable, id, idlen);
                advance(pps);
                parse_expression(pps);
                emit(pps, op_put_variable, id, idlen);

                expect(pps, tok_semicolon);
                for_type = classic_for;
            } else if (peek(pps) == tok_in) {
                advance(pps);
                emit(pps, op_push_null);
                emit(pps, op_declare_variable, id, idlen);
                acc.type = at_identifier;
                acc.ident_start = id;
                acc.ident_len = idlen;
                for_type = for_in;
            } else if (peek(pps) == tok_of) {
                advance(pps);
                emit(pps, op_push_null);
                emit(pps, op_declare_variable, id, idlen);
                acc.type = at_identifier;
                acc.ident_start = id;
                acc.ident_len = idlen;
                for_type = for_of;
            } else {
                error(pps);
            }
        } else if (peek(pps) == tok_semicolon) {
            advance(pps);
            for_type = classic_for;
        } else {
            parse_accessor(pps, &acc);
            if (peek(pps) == tok_asgn) {
                advance(pps);
                parse_expression(pps);
                accessor_put(pps, acc);
                expect(pps, tok_semicolon);
                for_type = classic_for;
            } else if (peek(pps) == tok_in) {
                advance(pps);
                for_type = for_in;
            } else if (peek(pps) == tok_of) {
                advance(pps);
                for_type = for_of;
            } else {
                error(pps);
            }
        }
        if (for_type == classic_for) {
            d1 = pps->bc.length;
            if (peek(pps) == tok_semicolon) { /* section 2 has no content, default value is null */
                advance(pps);
                emit(pps, op_push_true);
            } else {
                parse_expression(pps);
                expect(pps, tok_semicolon);
            }
            d2 = pps->bc.length;
            emit(pps, op_jump_if_false, 0);
            d3 = pps->bc.length;
            emit(pps, op_jump, 0);
            d4 = pps->bc.length;
            if (peek(pps) == tok_r_paren) { /* section 3 has no contents */
                advance(pps);
            } else {
                parse_assignment_expression(pps);
                expect(pps, tok_r_paren);
            }
            emit(pps, op_jump, d1);
            d5 = pps->bc.length;
            parse_embedded_statement(pps, true);
            emit(pps, op_jump, d4);
            d6 = pps->bc.length;
            emit(pps, op_pop, 1);
            d7 = pps->bc.length;
            patch(pps, d0, op_push_loop_scope, d4, d7);
            patch(pps, d2, op_jump_if_false, d6);
            patch(pps, d3, op_jump, d5);
        } else {
            d7 = pps->bc.length;
            parse_access_call_expression(pps); /* restrict array or object */
            // emit(pps, op_push_number, 0.0); /* iterator */
            d1 = pps->bc.length;
            emit(pps, for_type == for_in ? op_for_in_next : op_for_of_next, 0, 0);
            if (acc.type == at_identifier) {
                accessor_put(pps, acc);
            } else {
                emit(pps, op_dupe, 3);
                emit(pps, op_dupe, 3);
                emit(pps, op_dupe, 2);
                accessor_put(pps, acc);
                emit(pps, op_pop, 1);
            }
            expect(pps, tok_r_paren);
            parse_embedded_statement(pps, true);
            emit(pps, op_jump, d1);
            d2 = pps->bc.length;
            emit(pps, op_pop, acc.type == at_identifier ? 1 : 3);
            emit(pps, op_pop, 1); /* loop scope */
            d3 = pps->bc.length;
            patch(pps, d0, op_push_loop_scope, d7, d3); /* 注意entry应该设置在d7而不是d1，因为continue会清除掉loop_scope栈以上的所有内容，所以被循环数必须重新入栈。TODO: 然而每次都必须重新计算被操作数，不单单是效率问题，还是机制问题，如果是函数返回的，比如 for (let v of foo()) 那么意味着 foo 会调用多次，必须重新设计！ */
            patch(pps, d1, for_type == for_in ? op_for_in_next : op_for_of_next, acc.type == at_identifier ? 1 : 3, d2);
        }
    } else if (peek(pps) == tok_break) {
        advance(pps);
        expect(pps, tok_semicolon);
        if (!is_in_loop) {
            error(pps);
        }
        emit(pps, op_break);
    } else if (peek(pps) == tok_continue) {
        advance(pps);
        expect(pps, tok_semicolon);
        if (!is_in_loop) {
            error(pps);
        }
        emit(pps, op_continue);
    } else if (peek(pps) == tok_function) {
        advance(pps);
        if (peek(pps) != tok_ident) {
            error(pps);
        }
        save_ident(pps, id, idlen);

        // advance(pps);
        // parse_function(pps);
        // emit(pps, op_declare_variable, id, idlen);

        /* 2026-08-31 解决函数闭包不包含自己的问题 */
        emit(pps, op_push_null);
        emit(pps, op_declare_variable, id, idlen);
        advance(pps);
        parse_function(pps);
        emit(pps, op_put_variable, id, idlen);

    } else if (peek(pps) == tok_return) {
        advance(pps);
        if (peek(pps) == tok_semicolon) {
            advance(pps);
        } else {
            parse_expression(pps);
            expect(pps, tok_semicolon);
        }
        emit(pps, op_return);
    } else if (peek(pps) == tok_delete) {
        error(pps); /* nolonger supported */
    } else if (peek(pps) == tok_try) {
        advance(pps);
        expect(pps, tok_l_brace);
        d0 = pps->bc.length;
        emit(pps, op_push_try_scope, 0);
        while (peek(pps) != tok_r_brace) {
            parse_statement(pps, is_in_loop);
        }
        emit(pps, op_pop, 1);
        // emit(pps, op_push_null);
        d1 = pps->bc.length;
        patch(pps, d0, op_push_try_scope, d1);
        advance(pps);
        /* 'catch' now is optional */
        if (peek(pps) == tok_catch) {
            advance(pps);
            expect(pps, tok_l_paren);
            if (peek(pps) != tok_ident) {
                error(pps);
            }
            save_ident(pps, id, idlen);
            advance(pps);
            expect(pps, tok_r_paren);
            expect(pps, tok_l_brace);
            d0 = pps->bc.length;
            emit(pps, op_catch, id, idlen, 0);
            while (peek(pps) != tok_r_brace) {
                parse_statement(pps, is_in_loop);
            }
            emit(pps, op_pop, 1);
            d1 = pps->bc.length;
            patch(pps, d0, op_catch, id, idlen, d1);
            advance(pps);
        } else {
            emit(pps, op_pop_while, sf_value);
        }
    } else if (peek(pps) == tok_throw) {
        advance(pps);
        parse_expression(pps);
        emit(pps, op_throw, 0);
        expect(pps, tok_semicolon);
    } else if (peek(pps) == tok_let) {
        parse_declaration_expression(pps);
        expect(pps, tok_semicolon);
    } else if (is_prefix_operator(peek(pps))) {
        parse_prefix_expression(pps);
        expect(pps, tok_semicolon);
        emit(pps, op_pop, 1); /* no assignment, just clear stack */
    } else {
        parse_assignment_expression(pps);
        expect(pps, tok_semicolon);
    }
}

bool parse(struct parser *pps) {
    if (setjmp(pps->jb) == 0) {
        advance(pps);
        if (peek(pps) == tok_eof) {
            return true;
        }
        for (;;) {
            // printf("parse\n");
            parse_statement(pps, false);
            if (peek(pps) == tok_eof) {
                break;
            }
        }
        return true;
    } else {
        errno = ENOEXEC;
        return false;
    }
}

// char *fread_src(FILE *fp, uint32_t *plen) {
//     struct {
//         char *base;
//         uint32_t length;
//         uint32_t capacity;
//     } src = {};
//     int ch = fgetc(fp);
//     if (ch == EOF) { /* zero byte file */
//         goto empty;
//     }
//     if (ch == '#') { /* shebang */
//         if (fgetc(fp) != '!') {
//             goto error;
//         }
//         for (;;) {
//             ch = fgetc(fp);
//             if (ch == EOF) {
//                 goto error;
//             }
//             if (ch == '\n') {
//                 break;
//             }
//         }
//     } else {
//         push_values_to_list(&src, ((char[]){(char)ch}));
//     }
//     char buf[1024];
//     size_t bytes_read;
//     while ((bytes_read = fread(buf, sizeof(char), countof(buf), fp))) {
//         push_n_values_to_list(&src, buf, bytes_read);
//     }
//     /* make sure '\0' in the end, for strtod */
// empty:
//     push_values_to_list(&src, ((char[]){'\0'}));
//     *plen = src.length;
//     return src.base;
// error:
//     errno = EINVAL;
//     *plen = 0;
//     return NULL;
// }

// int default_parse(struct parser *pps, int argc, char *argv[]) {
//     if (argc < 2) {
// #ifdef _WIN32
//         const char pathsep = '\\';
// #else
//         const char pathsep = '/';
// #endif
//         char *p = strrchr(argv[0], pathsep);
//         trace("Usage: %s <src> [src] [src] ... Load one or more source files sequentially. If an argument starting with '-' is encountered, it and all remaining arguments will be ignored.",
//             p ? p + 1 : argv[0]);
//         exit(EXIT_FAILURE);
//     }
//     int i;
//     for (i = 1; i < argc; i++) {
//         if (argv[i][0] == '-') break;
//         pps->lx = read_source_file(argv[i]);
//         add_dbg_file_name(&(pps->dbg), argv[i]);
//         if (!parse(pps)) {
//             trace("Syntax error at file \"%s\" line %u: %.*s",
//                 argv[i], pps->cur.line + 1, (int)pps->cur.len, pps->cur.start);
//             exit(EXIT_FAILURE);
//         }
//         free(pps->lx.src);
//     }
//     return i;
// }
