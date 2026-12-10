// print_vm();
// print(gc());

// call(33);

for (let i = 0; i < argc; i++) {
    print(i, argv[i]);
}

// let obj = {"foo": true, "bar": false};
// print(length(obj));
// obj.qux = 1;
// print(length(obj));
// obj.foo = null;
// print(length(obj));
// obj.bar = null;
// print(length(obj));
// obj.qux = null;
// print(length(obj));




// for (;;) {
//     print(exists("examples/当我们将文明之梦、科技之梦、生态之梦赠予青年，便是赋予他们力量与使命，激励他们在时代的浪潮中奋勇前行/わたしの趣味はたくさんあります。でも、一番好きな事は写真をとることです。15歳のときに始めてから、もう二年になります/마음이괴로울때가있다.그럴때면나는다른누군가에게의지하기보다혼자극복하려고노력하는편이었다.연인이나친구혹은술에의지하지않고오로지나스스로굳게서려고애"));
//     print(exists("examples/当我们将文明之梦、科技之梦、生态之梦赠予青年，便是赋予他们力量与使命，激励他们在时代的浪潮中奋勇前行/わたしの趣味はたくさんあります。でも、一番好きな事は写真をとることです。15歳のときに始めてから、もう二年になります/마음이괴로울때가있다.그럴때면나는다른누군가에게의지하기보다혼자극복하려고노력하는편이었다.연인이나친구혹은술에의지하지않고오로지나스스로굳게서려고애/"));
//     gc();
// }

// print(pathsep);
// print(dirname("foo"));
// print(dirname(""));
// print(dirname(argv[0]));


// test SetConsoleCP SetConsoleOutputCP utf-8 works good
// for (;;) {
//     ls("C:\\Users\\shajunxing\\Documents", print);
//     gc();
// }

// for (;;) {
//     try {
//         let hello = "Hello";
//         let world = "World";
//         let formatted = format("-${hello}-${world}-");
//         print(formatted);
//     } catch (error) {
//         print(error);
//     }
//     gc();
// }

// for(;;) {
//     print(format("-${1}-${0}-${2}-${3}-${4}-${5}-${6}-", "world", "hello", true, 3.14, {}, []));
//     gc();
// }

// let fname = "foo.txt";
// write(fname, "Foo\n");
// write(fname, true, "Bar\n");
// print(read(fname));
// try {
//     let fp = open(fname);
//     print(read(fp));
//     close(fp);
// } catch (e) {
//     print(e);
// }
// try {
//     open(fname, "a", function(fp) {
//         write(fp, "Baz\n");
//         write(fp, "Qux\n");
//         throw "Boom!";
//     });
// } catch (e) {
//     print(e);
// }
// open(fname, function(fp) { read(fp, print); });
// rm(fname);
// write(stdout, "Hello\n");

// print(read("make.bat"));
// let line_no = 0;
// read("make.sh", function(line) {
//     print(line_no, ":", line);
//     line_no++;
// });
// try {
//     read("make.c", function() {
//         throw "Boom!";
//     });
// } catch (e) {
//     print(e);
// }
// let cmd = os == "windows" ? "dir /b" : "ls -l";
// print(read(cmd, true));
// line_no = 0;
// read(cmd, true, function(line) {
//     print(line_no, ":", line);
//     line_no++;
// });
// print(stdin, stdout, stderr);
// print("print(read(stdin)), ctrl-z (windows) or ctrl-d (posix) to end, you must press at line beginning:");
// print(read(stdin));
// print("read(stdin, print), ctrl-z (windows) or ctrl-d (posix) to end, you must press at line beginning:");
// read(stdin, print);


// print(join(split("--hello--world--", "-"), "-"));

// let arr = [ 5, 3, 9, 2, 3, 8, 2, 5, 9, 7 ];
// sort(arr, function(lhs, rhs) { return lhs - rhs; });
// arr::print();
// arr = [ 3, null, 5, "foo", 1, true, false, 2, null, "bar" ];
// sort(arr, function(lhs, rhs) { return lhs - rhs; });
// arr::print();

// let list = [
//     "1000X Radonius Maximus",
//     "10X Radonius",
//     "200X Radonius",
//     "20X Radonius",
//     "20X Radonius Prime",
//     "30X Radonius",
//     "40X Radonius",
//     "Allegia 50 Clasteron",
//     "Allegia 500 Clasteron",
//     "Allegia 50B Clasteron",
//     "Allegia 51 Clasteron",
//     "Allegia 6R Clasteron",
//     "Alpha 100",
//     "Alpha 2",
//     "Alpha 200",
//     "Alpha 2A",
//     "Alpha 2A-8000",
//     "Alpha 2A-900",
//     "Callisto Morphamax",
//     "Callisto Morphamax 500",
//     "Callisto Morphamax 5000",
//     "Callisto Morphamax 600",
//     "Callisto Morphamax 6000 SE",
//     "Callisto Morphamax 6000 SE2",
//     "Callisto Morphamax 700",
//     "Callisto Morphamax 7000",
//     "Xiph Xlater 10000",
//     "Xiph Xlater 2000",
//     "Xiph Xlater 300",
//     "Xiph Xlater 40",
//     "Xiph Xlater 5",
//     "Xiph Xlater 50",
//     "Xiph Xlater 500",
//     "Xiph Xlater 5000",
//     "Xiph Xlater 58"
// ];
// sort(list, natural_compare);
// for (let elem of list) {
//     print(elem);
// }
// print();
// sort(list, function(lhs, rhs) {
//     return natural_compare(rhs, lhs);
// });
// for (let elem of list) {
//     print(elem);
// }
// print();

// let list = [
//     "a",
//     "A",
//     "E",
//     "e"
// ];
// sort(list, natural_compare);
// for (let elem of list) {
//     print(elem);
// }

// print(null, true, false, 3.14, "hello", os, [], {}, function() {}, print);
// print(todump(null), todump(true), todump(false), todump(3.14), todump("hello"), todump(os), todump([]), todump({}), todump(function() {}), todump(print));
// print(tojson({"list" : [ null, true, false, 3.14, "hello", os, [], {}, function() {}, print ], "map" : {"a" : function() {}, "b" : print}}));
// print("hello\n\tworld", [ "hello\n\tworld", [ "hello\n\tworld" ] ], {"foo" : "hello\n\tworld", "bar" : {"qux" : "hello\n\tworld"}});
// (function(a, b) {
//     let c = 3;
//     dump_vm();
// })(1, 2);
// gc();
// dump_vm();



// regular expression

// let pairs = [
//     [ "aaabbbccc", "a*" ],
//     [ "aaabbbccc", "b*" ]
// ];
// for (let pair of pairs) {
//     print(match(pair[0], pair[1]));
// }


// (whoami() == "root" || exec("su", "-c", argv::join(" ")));

// for (;;) {
//     whoami()::print();
//     gc();
// }





// let period = 10;
// let interval = 0.2;
// let period_str = period::trunc()::tostring();
// sleep(period, function(remained){
//     let msg = format("${0} / ${1}", remained::trunc()::tostring(), period_str);
//     title(msg);
// }, interval);
// print();


// let s = "`abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ`1234567890-=~!@#$%^&*()_+[]\\{}|;':\",./<>?你好，世界。";
// let sl = tolower(s);
// let su = toupper(s);
// print(s);
// print(sl);
// print(su);

// function replace(str, pat, rep) {
//     let m = str::match(pat);
//     print(m);
//     return format(rep, ...m);
// }
// print(replace("Hello World", "([^\\s]+)\\s([^\\s]+)", "~~${1}~~${2}~~"));


// let pid = fork();
// print(pid);
// if (pid == 0) {
//     exec("xclock");
// } else {
//     print("parent process exit");
// }


// try {
//     arr::reduce(function(elem) { throw "Boom!"; });
// } catch (e) {
//     e::print();
// }
// [] ::filter(function(elem) { return elem != null; })::print();
// [] ::map(tostring)::print();
// arr::filter(function(elem) { return elem != null; })::map(tostring)::reduce(add)::print();

