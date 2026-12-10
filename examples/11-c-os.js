{
    import("stdio", "os", os);

    // {
    //     print(F_OK, R_OK, W_OK);
    //     for (let dir of ["abcdefg1234567", "~!@#$%^&*()", "z:\\asdasd", "你好世界"]) {
    //         print(dir);
    //         let wd = getcwd();
    //         try {
    //             mkdir(dir);
    //         } catch (e) {
    //             print(e);
    //         }
    //         try {
    //             chdir(dir);
    //         } catch (e) {
    //             print(e);
    //         }
    //         try {
    //             chdir(wd);
    //         } catch (e) {
    //             print(e);
    //         }
    //         print(access(dir, F_OK) ? "exists" : "not exists");
    //         try {
    //             rmdir(dir);
    //         } catch (e) {
    //             print(e);
    //         }
    //         print(access(dir, F_OK) ? "exists" : "not exists");
    //         print();
    //     }
    // }

    // {
    //     let wd = getcwd();
    //     print(wd);
    //     for (let dir of ["d:\\", "~!@#$%^&*()", "z:\\"]) {
    //         try {
    //             chdir(dir);
    //             print(getcwd());
    //         } catch (e) {
    //             print(e);
    //         }
    //     }
    //     chdir(wd);
    //     print(getcwd());
    //     print(clock());
    // }

    // print(time());
    // print(ctime(0));
    // print(ctime(time()));

    /*
    https://www.man7.org/linux/man-pages/man3/dirname.3p.html
    https://www.man7.org/linux/man-pages/man3/basename.3p.html
    */
    // {
    //     print(os, pathsep);
    //     for (let path of (os == "posix" ? [ "usr", "usr/", "", "/", "//", "///", "/usr/", "/usr/lib", "//usr//lib//", "/home//dwc//test" ] : [ "usr", "usr\\", "", "\\", "\\\\", "\\\\\\", "\\usr\\", "\\usr\\lib", "\\\\usr\\\\lib\\\\", "c:\\home\\\\dwc\\\\test" ])) {
    //         print(basename(path), dirname(path));
    //     }
    // }

    /*
    to show exit code, in posix: "echo $?"
    and in windows: test-vm.bat examples\11-std-os.js || echo %errorlevel%
    */
    // try {
    //     exit("foo");
    // } catch (e) {
    //     print(e);
    // }
    // exit(12.3);

    // for (;;) {
        // PlaySound("C:\\Windows\\Media\\Alarm01.wav")::print();
    // }

    // {
    //     let begin = time();
    //     sleep(1.5);
    //     let end = time();
    //     print(end - begin);
    // }

    // {
    //     for (let fname of ["zß水🍌.txt"]) {
    //         touch(fname);
    //         system("dir /b " + fname)::print();
    //         remove(fname);
    //     }
    // }

    /*
    一个奇怪的现象：这个错误的命令行：
    system("c:/windows/system32/cmd.exe", "-c exit 123")::print();
    居然创建了 ".exe -c exit 123" 目录
    在命令提示符下面直接执行 "c:/windows/system32/cmd.exe" -c exit 123 也是同样现象
    根据chatgpt分析，应该是cmd.exe错误地扫描参数，结果得到错误的逻辑：/c mkdir .exe" -c exit 123
    */

    // if (os == "nt") system("cmd.exe", "/c exit 123"):: print();
    // else system("sh", "-c \"exit 123\""):: print();
    // try {system();} catch(e) {e::print();}
    // try {system(123);} catch(e) {e::print();}

    // let pid = os == "nt" ? spawn("cmd.exe", "/c exit 123") : spawn("sh", "-c \"exit 123\"");
    // print(pid);
    // pid::GetProcessId()::print();
    // sleep(1);
    // waitpid(pid)::print();
    // if (os == "nt") waitpid(spawn("ping.exe", "-n 4 127.0.0.1"))::print();
    // else waitpid(spawn("ping", "-c 4 127.0.0.1"))::print();

    for(;;) { /* 测试 endpoint HANDLE 是否泄露 */
        let out = endpoint(ET_FILE, "NUL", "w");
        print("out:", typeof out, out);
        let h = spawn("cmd.exe", "/c dir", null, out, out);
        print("h:", typeof h, h);
        waitpid(h);
        /* 测试safe_free_c_data多次关闭HANDLE会不会出错 */
        let h2 = h;
        CloseHandle(h);
        CloseHandle(h);
        CloseHandle(h2);
        CloseHandle(h2);
    }
    // print("Out of }");

    // {
    //     let eout = endpoint(ET_PIPE);
    //     let h = spawn("../c-tests/bin/stdout-err.exe", null, null, eout, eout);
    //     let fp = getfp(eout);
    //     for (;;) {
    //         let line = fp::freadline();
    //         if (line == null) break;
    //         print("->", line);
    //     }
    //     waitpid(h)::print();
    // }

    // let ein = endpoint(ET_PIPE), eout = endpoint(ET_PIPE);
    // let h = spawn("cmd.exe", null, ein, eout, eout);
    // let fin = getfp(ein);
    // fwrite(fin, "dir c:\n");
    // fwrite(fin, "dir z:\n");
    // fwrite(fin, "ver\n");
    // fwrite(fin, "exit 666\n");
    // fclose(fin);
    // let fout = getfp(eout);
    // freadlines(fout, function (line) { print("->", line); });
    // fclose(fout);
    // h:: waitpid():: print();

    // print(argc, argv);
    // if (argc > 2) {
    //     exit(-1); // prevent infinite loop
    // }
    // if (os == "windows") {
    //     spawn("cmd", "/c", "start", "cmd", "/k", "bin\\test-vm", argv[1], "foo bar", "baz qux")::print();
    //     spawn("notepad", "README.mkdir")::print();
    // } else {
    //     spawn("xterm", "-hold", "-e", "bin/test-vm", argv[1], "foo bar", "baz qux")::print();
    //     spawn("xmessage", "-font", "variable", "-title", "Greetings", "Hello, World!")::print();
    //     spawn("xclock", "-update", "1")::print();
    // }

    // if (os == "windows") {
    //     for (;;) {
    //         spawn("cmd", "/c", "type", "examples\\当我们将文明之梦、科技之梦、生态之梦赠予青年，便是赋予他们力量与使命，激励他们在时代的浪潮中奋勇前行\\わたしの趣味はたくさんあります。でも、一番好きな事は写真をとることです。15歳のときに始めてから、もう二年になります\\마음이괴로울때가있다.그럴때면나는다른누군가에게의지하기보다혼자극복하려고노력하는편이었다.연인이나친구혹은술에의지하지않고오로지나스스로굳게서려고애");
    //         sleep(0.1);
    //         gc();
    //     }
    // }

    // {
    //     SetConsoleTitle("zß水🍌");
    //     sleep(1);
    // }

    // {
    // listdir("c:", print);
    // listdir("c:\\", print);
    // listdir("c:/", print);
    // listdir("c:\\windows", function(...args) {
    //     print(...args);
    //     throw "Boom!";
    // });
    // }

    // for (;;) {
    //     function recur_dir(dir) {
    //         listdir(dir, function(dir, base, ext) {
    //             if (base == null) {
    //                 recur_dir(dir);
    //             } else {
    //                 print(dir, base, ext);
    //             }
    //         });
    //     }
    //     recur_dir(getcwd() + pathsep + "examples");
    // }

    // for (;;) listdir("examples/emptypath", print);

    // for (;;) {
    // try {
    //     listdir("examples/unipath", function() { throw "boom!"; });
    // } catch (e) { e::print(); }
    // }

    // for (;;)
    //     try {
    //         listdir(getcwd(), function(filename, isdir) {
    //             if (isdir) {
    //                 return;
    //             }
    //             print(filename);
    //             let st = stat(filename);
    //             print("   ", "size:", st.size);
    //             print("   ", "atime:", ctime(st.atime));
    //             print("   ", "ctime:", ctime(st.ctime));
    //             print("   ", "mtime:", ctime(st.mtime));
    //             print("   ", "uid:", st.uid);
    //             print("   ", "gid:", st.gid);
    //         });
    //         print(stat("lkasdjhasdkjh"));
    //     }

    // let name = "foo";
    // print(getenv(name));
    // for (let value of ["bar", "你好", ""]) {
    //     setenv(name, value);
    //     print(getenv(name));
    // }
    // setenv(name);
    // print(getenv(name));

    // realpath("\\windows")::print();
    // realpath("/windows")::print();
    // realpath(argv[0])::print();
    // normpath("foo/../bar")::print();
    // splitpath("c:\\")::print();
    // splitpath("c:\\windows")::print();
    // splitpath("c:\\windows\\")::print();
    // joinpath("c:/", "foo", "..", "bar", "qux")::normpath()::print();
    // pathfind("cmd.exe", getenv("PATH"))::print();
    // pathfind("explorer.exe", getenv("PATH"))::print();
    // print(os, exepath);

    // errno(11)::print();
}