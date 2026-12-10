/*
 * Copyright 2024-2026 ShaJunXing <shajunxing@hotmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */


#include "path.h"

int main() {
    char *dirs[] = {".", "C:/Users/shajunxing/Documents/Erotic/Comic/nhentai.net/Shinsei Lolishota 新生ロリショタ", "C:/Users/shajunxing/Documents/Erotic/Comic/夫妻成长日记", "C:/Users/shajunxing/Documents/Erotic/Comic/夫妻成长日记/03"};
    for (int i = 0; i < countof(dirs); i++) {
        char *dir = dirs[i];
        trace("%s", dir);
        DIR *dr = opendir(dir);
        if (!dr) {trace("%s", posix_error_string(errno)); continue;}
        for (;;) {
            errno = 0;
            struct dirent *de = readdir(dr);
            if (!de) {
                if (errno) trace("%s", posix_error_string(errno));
                break;
            }
            trace("    %2u %s", de->d_type, de->d_name);
        }
        if (closedir(dr) < 0) trace("%s", posix_error_string(errno));
    }
}