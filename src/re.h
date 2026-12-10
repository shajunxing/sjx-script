/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

/*
Less than 200 lines of C code implements regular expression matching with capture, escape, character class, and quantifier functions

I like short, lean, clear and easy-to-read code, and I learned from classic example <https://www.cs.princeton.edu/courses/archive/spr09/cos333/beautiful.html> of master Rob Pike. Master's code looks elegant, but it has a huge problem: recursive layers are too deep, and risk of stack burst is high. And my implementation idea is:

1. First of all, pay tribute to master's code, construct a basic `match` and `match_here` two-layer structure, which can correctly parse `^` `$`;
2. Then use tree structure to achieve arbitrary depth nested `()`;
3. Then implement pattern matching of a single character, abstract `match_char` function, in which `\d` `\s` `\w` `[]`;
4. Finally, add quantifier `*` `+` `?`.

Of course, traditional regular libraries are generally precompiled to AST because they support many functions, such as need for backscanning, etc., and my simple recursive descending code framework here can be regarded as implementing most common functions, which can be expanded with more escapes, character classes, and quantifiers.
*/

#ifndef SJX_RE_H
#define SJX_RE_H

#include "algo.h"

struct regex_capture {
    char *head;
    char *tail;
    struct regex_capture *super;
    struct {
        struct regex_capture *base;
        size_t length;
        size_t capacity;
    } subs;
};

shared void free_regex_capture(struct regex_capture *pcap);
shared bool match_regex(char *txt, char *pat, struct regex_capture *pcap);

#endif