import("stdio", "stdlib");

// while (true) {
//     try {
//         fprintf(stdout(), "%6s%10s\n", "ID", "Name");
//         fprintf(stdout(), "----------------\n");
//         fprintf(stdout(), "%6g%10s\n", 1, "Tom");
//         fprintf(stdout(), "%6g%10s\n", 2, "Mary");
//         fprintf(stdout(), "%d\n", 100); // Unsupported specifier
//     }
// }

// {
//     let fp = fopen("NUL", "wb");
//     fclose(fp);
// }

// for (;;) {
    let fp = fopen("smake.conf", "r");
    ftell(fp):: print();
/*
文件以\n结尾split会多一空白字符串
**几种语言的行为**
| 语言 / 函数                  | 结果                 | 保留末尾空字段？ |
| ------------------------ | ------------------ | -------- |
| Python `split("\n")`     | `["foo","bar",""]` | 是        |
| Python `splitlines()`    | `["foo","bar"]`    | 否        |
| JavaScript `split("\n")` | `["foo","bar",""]` | 是        |
| PHP `explode("\n", ...)` | `["foo","bar",""]` | 是        |
| Perl `split(/\n/, ...)`  | `("foo","bar")`    | 默认否      |
| Ruby `split("\n")`       | `["foo","bar"]`    | 默认否      |
*/
    fread(fp):: split("\n"):: map(function (line) { print("->", line); });
    ftell(fp):: print();
    fseek(fp, 0, SEEK_SET);
    ftell(fp):: print();
    for (; ;) {
        let line = freadline(fp);
        if (line == null) break;
        print("->", line);
    }
    ftell(fp):: print();
// }

// {
//     for (let fname of ["examples/unipath/zß水🍌.txt", "makefile", "asd", ""]) {
//         try {
//             fname::print();
//             let fp = fopen(fname, "r");
//             fp::fread()::print();
//         } catch (e) {
//             e::print();
//         }
//     }
//     fcloseall()::print("files closed.");
// }

// {
//     let tmp = "tmp.txt";
//     fopen(tmp, "w")::fwrite("Grrrrrrrr;;;")::print();
//     fcloseall();
//     fopen(tmp, "r")::fread()::print();
//     fcloseall();
//     rm(tmp);
// }

// for (;;) {
//     for (let cmd of ["ver", "uname -a"]) {
//         print(cmd);
//         let fp = popen(cmd, "r");
//         print(fp);
//         fread(fp)::print();
//         pclose(fp);
//     }
// }

// {
//     let fp = fopen("makefile", "r");
//     for (let i = 0;; i++) {
//         let line = freadline(fp);
//         if (line == null) break;
//         print(i, line);
//     }
//     fclose(fp);
// }

// for (;;) {
//     let fp = fopen("makefile", "r");
//     freadlines(fp, print);
//     fclose(fp);
// }

// for (;;) {
//     let fp = fopen("examples/00-dummy.js", "r");
//     freadlines(fp, print);
//     fclose(fp);
// }

// for (;;) {
//     try {
//         let fp = fopen("makefile", "r");
//         freadlines(fp, function() { throw "boom!"; });
//         fclose(fp);
//     } catch (e) {
//         e::print();
//         fcloseall();
//     }
// }

// for (;;) {
//     print("Enter something, 'q' to exit loop: ");
//     let line = input();
//     if (line == "q") break;
//     else if (line != "") print(line);
// }

// for (;;) {
//     print("Enter something, 'q' to exit loop: ");
//     let line = freadline(stdin);
//     if (line == "q") break;
//     else if (line != "") print(line);
// }

// try {
//     print(input("a", "b", "c", "d"));
// } catch (e) {
//     print(e);
// }
// try {
//     print(input(123));
// } catch (e) {
//     print(e);
// }
// try {
//     print(input("prompt: "));
// } catch (e) {
//     print(e);
// }

