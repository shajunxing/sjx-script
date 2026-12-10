/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "re.h"

static void start_capture(char *txt, struct regex_capture **ppcap) {
#define last_sub() ((*ppcap)->subs.base + (*ppcap)->subs.length - 1)
    // printf("start_capture\n");
    if (ppcap && *ppcap) {
        /* unsuccessful ended captures can be reused */
        if (!(*ppcap)->subs.base || ((*ppcap)->subs.base && last_sub()->head && last_sub()->tail)) {
            push_to_list(&((*ppcap)->subs), &((struct regex_capture) {.super = (*ppcap)}));
        }
        (*ppcap) = last_sub();
        (*ppcap)->head = txt;
    }
#undef last_sub
}

static void end_capture(char *txt, struct regex_capture **ppcap) {
    // printf("end_capture\n");
    if (ppcap && *ppcap) {
        (*ppcap)->tail = txt;
        (*ppcap) = (*ppcap)->super;
    }
}

void free_regex_capture(struct regex_capture *pcap) {
    for_each_list_element(&(pcap->subs), i, c, free_regex_capture(c));
    free_list(&(pcap->subs));
}

/* match single character, including escape pattern and class pattern */
static bool match_char(char c, char *ph, char *pt) {
    // trace("match_char('%c\', '%.*s')", c, (int)(pt - ph), ph);
    bool inv = false;
#define check_return(arg_expr) \
    do { \
        /* Cautions: must cast to bool or will cause error, for example: 1 ^ 8 = 9 */ \
        if (inv ^ (bool)(arg_expr)) { \
            /* trace("inv=%d, expr=%d, return true", inv, (arg_expr)); */ \
            return true; \
        } \
    } while (0)
    while (ph < pt) {
        // trace("while ('%c' < '%c')", *ph, *pt);
        if (*ph == '^') {
            // trace("if (*ph == '^')");
            inv = true;
            ph++;
        } else if (*ph == '\\') {
            // trace("else if (*ph == '\\')");
            ph++;
            if (*ph == 'd') {
                check_return(isdigit(c));
            } else if (*ph == 's') {
                check_return(isspace(c));
            } else if (*ph == 'w') {
                check_return(isalnum(c) || c == '_');
            } else {
                // trace("check_return(c == *ph)");
                check_return(c == *ph);
            }
            ph++;
        } else if (*ph == '.') {
            /* including '\r' '\n' */
            check_return(true);
            ph++;
            /* 在[]外面的-可能会导致错误，比如 "basic-hello"::match("basic-hello") 结果正确是 ["basic-hello"]，但 "tiny-core"::match("tiny-core") 结果错误为 null */
            // } else if (*(ph + 1) == '-') {
        } else if ((ph + 2) < pt && *(ph + 1) == '-') {
            check_return(c >= *ph && c <= *(ph + 2));
            ph += 3;
        } else {
            check_return(c == *ph);
            ph++;
        }
    }
    return false;
#undef check_return
}

static bool match_here(char *txt, char *pat, struct regex_capture *pcap) {
    // trace("match_here(\"%s\", \"%s\")", txt, pat);
#define set_cap_head() (pcap ? (pcap->head = txt) : (void)0)
#define set_cap_tail() (pcap ? (pcap->tail = txt) : (void)0)
#define start_cap() (pcap ? start_capture(txt, &pcap) : (void)0)
#define end_cap() (pcap ? end_capture(txt, &pcap) : (void)0)
    set_cap_head();
    for (;;) {
        /* DON'T use "if (*pat == '(' && pcap)", *pat must always be consumed */
        if (*pat == '(') {
            start_cap();
            pat++;
        } else if (*pat == ')') {
            end_cap();
            pat++;
        } else if (*pat == '\0') {
            set_cap_tail();
            return true;
        } else if (*pat == '$') {
            bool ret = *txt == '\0';
            ret ? set_cap_tail() : (void)0;
            return ret;
            // } else if (*txt == '\0') { /* 比如 match("", ".*.*") */
            // trace("Nothing to compare");
            // return false;
        } else {
            char *ph, *pt;
            if (*pat == '\\') {
                ph = pat;
                pat++;
                pt = pat + 1;
            } else if (*pat == '[') {
                ph = pat + 1;
                do {
                    pat++;
                    if (*pat == '\0') {
                        return false;
                    }
                } while (*pat != ']');
                pt = pat;
            } else {
                ph = pat;
                pt = pat + 1;
            }
            pat++;
            /* quantifiers */
            if (*pat == '?') {
                // zero or one
                if (match_char(*txt, ph, pt)) {
                    txt++;
                }
                pat++;
            } else {
                /* '+' is combination of 'one' and 'zero or more' */
                if (*pat != '*') {
                    /* 'one': '+' and others */
                    char c = *txt;
                    txt++;
                    if (!match_char(c, ph, pt)) {
                        return false;
                    }
                }
                if (*pat == '*' || *pat == '+') {
                    /* 'zero or more': '*' and '+' */
                    while (*txt != '\0' && match_char(*txt, ph, pt)) {
                        // trace("'zero or more': '*' and '+'");
                        txt++;
                    }
                    pat++;
                }
            }
        }
    }
#undef end_cap
#undef start_cap
#undef set_cap_tail
#undef set_cap_head
}

/* text and pattern's current position cannot be put into context, because they will be re-entered in many functions */
/* capture can be NULL, if only wan't to know true or false */
bool match_regex(char *txt, char *pat, struct regex_capture *pcap) {
    // trace("re_match(\"%s\", \"%s\")", txt, pat);
    bool matched = false;
    if (*pat == '^') {
        matched = match_here(txt, pat + 1, pcap);
    } else {
        for (;; txt++) {
            if (match_here(txt, pat, pcap)) { matched = true; break; }
            if (*txt == '\0') { matched = false; break; }
        }
    }
    if (!matched && pcap) free_regex_capture(pcap);
    return matched;
}
