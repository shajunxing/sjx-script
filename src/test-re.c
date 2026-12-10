/*
Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "re.h"

static void print_capture_recur(struct regex_capture *pcap, int depth) {
    if (!pcap) {
        printf("%*snull\n", depth * 4, "");
        return;
    }
    if (pcap->head && pcap->tail) {
        printf("%*s(%zu) \"%.*s\"\n", depth * 4, "", pcap->subs.length,
            (int)(pcap->tail - pcap->head), pcap->head);
    } else {
        printf("%*s(%zu)\n", depth * 4, "", pcap->subs.length);
    }
    for_each_list_element(&(pcap->subs), i, c, print_capture_recur(c, depth + 1));
}

static void print_capture(struct regex_capture *pcap) {
    print_capture_recur(pcap, 1);
}

int main() {
    char *pat_shebang = "^\\s*#![^\\s]+.*$";
    char *pat_include = "^\\s*#include\\s+\"([^\"]+)\"\\s*$";
    char *samples[][2] = {
        {"", ""},
        {"abcdefghijklmnopqrstuvwxyz", ""},
        {"", "abcdefghijklmnopqrstuvwxyz"},
        {"abc", "abcdefghijklmnopqrstuvwxyz"},
        {"opq", "abcdefghijklmnopqrstuvwxyz"},
        {"xyz", "abcdefghijklmnopqrstuvwxyz"},
        {"abcdefghijklmnopqrstuvwxyz", "^abc"},
        {"abcdefghijklmnopqrstuvwxyz", "abc"},
        {"abcdefghijklmnopqrstuvwxyz", "abc$"},
        {"abcdefghijklmnopqrstuvwxyz", "^opq"},
        {"abcdefghijklmnopqrstuvwxyz", "opq"},
        {"abcdefghijklmnopqrstuvwxyz", "opq$"},
        {"abcdefghijklmnopqrstuvwxyz", "^xyz"},
        {"abcdefghijklmnopqrstuvwxyz", "xyz"},
        {"abcdefghijklmnopqrstuvwxyz", "xyz$"},
        {"abcdefghijklmnopqrstuvwxyz", "(d(e(fg)h)i(jk)l)mn(opq)"},
        {"abcdefghijklmnopqrstuvwxyz", "mn(\\o\\p\\q)rst"},
        {"abc123def456ghi789", "[^\\d\\o\\p\\q"},
        {"abc123def456ghi789", "[3-5]"},
        {"aaabbbccc", "b"},
        {"aaabbbccc", "a*"}, // matched at beginning following greeding rule, result is "aaa"
        {"aaabbbccc", "b*"}, // also matched at beginning, because "*" means zero or more, so result is ""
        {"aaabbbccc", "a+"},
        {"aaabbbccc", "b+"},
        {"bbbccc", "a?b"},
        {"abbbccc", "a?b"},
        {"aabbbccc", "a?b"},
        {"Unknown-14886@noemail.invalid", "^([\\w\\.-]+)\\@([\\w-]+)\\.([a-zA-Z\\w]+)$"},
        {"asdf", "a(sd)z"},
        {"filename.ext", "[^\\.]+$"},
        {"filename.ext", "[^.]+$"},
        {"lK98hBgmK*tNNkYt5E3fv", "[0-9a-zA-Z]+"},
        {"lK98hBgmK*tNNkYt5E3fv", "^[0-9a-zA-Z]+"},
        {"lK98hBgmK*tNNkYt5E3fv", "[0-9a-zA-Z]+$"},
        {"", pat_shebang},
        {"  #!      ", pat_shebang},
        {"       # !foo  ", pat_shebang},
        {"       #!foo  ", pat_shebang},
        {"#!foo", pat_shebang},
        {"", "^(.*)$"},
        {"", "^(.*)(.*)$"},
        {"", pat_include},
        {"#", pat_include},
        {"#include", pat_include},
        {"#include\"\"", pat_include},
        {"#include \"\"", pat_include},
        {"#include \"asd\"", pat_include},
        {"#include \" a s d \"", pat_include},
        {"  #include     \" a s d \"   ", pat_include},
    };
    // for (;;) { // test memory leak
    for (size_t i = 0; i < countof(samples); i++) {
        struct regex_capture capture = {};
        // printf("\"%s\", \"%s\": %s\n", samples[i][0], samples[i][1],
        //     match_regex(samples[i][0], samples[i][1], NULL) ? "true" : "false");
        printf("\"%s\", \"%s\": %s\n", samples[i][0], samples[i][1],
            match_regex(samples[i][0], samples[i][1], &capture) ? "true" : "false");
        print_capture(&capture);
        free_regex_capture(&capture);
    }
    // }
    return EXIT_SUCCESS;
}
