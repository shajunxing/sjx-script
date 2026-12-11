import("stdlib");

// print("123456"::endswith("123456789")); // false
// print("123456"::endswith("123456789", "123")); // false
// print("123456"::endswith("123456789", "123", "456")); // true

// while (true) {
//     {
//         let arr = [ null, "Hello" ];
//         arr[3] = {"Name" : "John"};
//         print(arr);
//         try {
//             arr::filter(function(elem) { return true; })::print();
//         } catch (e) {
//             e::print();
//         }
//         print(arr);
//         try {
//             arr::filter(function(elem) { return false; })::print();
//         } catch (e) {
//             e::print();
//         }
//         try {
//             arr::filter(function(elem) { return elem != null; })::print();
//         } catch (e) {
//             e::print();
//         }
//         try {
//             arr::filter(function(elem) { return null; })::print();
//         } catch (e) {
//             e::print();
//         }
//         try {
//             arr::filter(function(elem) { throw "Boom!"; })::print();
//         } catch (e) {
//             e::print();
//         }
//     }
// }

// try {
//     let arr = [];
//     print(join(arr, ""));
//     print(join(arr, "--"));
//     arr = [ "hello" ];
//     print(join(arr, ""));
//     print(join(arr, "--"));
//     arr = [ "hello", "world" ];
//     print(join(arr, ""));
//     print(join(arr, "--"));
//     arr[1000] = "folks";
//     print(join(arr, ""));
//     print(join(arr, "--"));
// }

// {
//     print(length("foo"));
//     print(length([ 1, 2, 3 ]));
//     print(length({}, true, false));
//     try {
//         print(length());
//     }
//     try {
//         print(length(1.2));
//     }
// }

// {
//     let arr = [ 3.14, 2.718 ];
//     arr[3] = 0.618;
//     try {
//         arr::map(function(a) { return a * 2; })::print();
//     }
//     arr[2] = 0.57721;
//     arr::map(function(a) { return a * 2; })::print();
//     try {
//         arr::map(function(a) { throw "Boom!"; });
//     } catch (e) {
//         e::print();
//     }
// }

// {
//     print(match("Unknown-14886@noemail.invalid", "^([\\w\\.-]+)\\@([\\w-]+)\\.([a-zA-Z\\w]+)$"));
//     "filename.ext" ::match("[^\\.]+$")::print();
//     "filename.ext" ::match("[^\.]+$")::print();
//     "filename.ext" ::match("[^.]+$")::print();
//     "lK98hBgmK*tNNkYt5E3fv" ::match("[0-9a-zA-Z]+")::print();
//     "lK98hBgmK*tNNkYt5E3fv" ::match("^[0-9a-zA-Z]+")::print();
//     "lK98hBgmK*tNNkYt5E3fv" ::match("[0-9a-zA-Z]+$")::print();
// }

// "basic-hello"::match("basic-hello")::print();
// "tiny-core"::match("tiny-core")::print();

// for (;;) {
//     try {
//         let arr = [];
//         push(arr, "hello");
//         push(arr, "world");
//         print(arr);
//         print(pop(arr));
//         print(pop(arr));
//         print(pop(arr));
//         print(pop(arr));
//         print(arr);
//     } catch (e) {
//         print(e);
//     }
// }

// while (true) {
//     function add(a, b) {
//         return a + b;
//     }
//     try {
//         [] ::reduce(add)::print();
//     } catch (e) {
//         e::print();
//     }
//     [] ::reduce(add, -1)::print();
//     [1] ::reduce(add)::print();
//     [1, 2] ::reduce(add)::print();
//     [1, 2, 3] ::reduce(add)::print();
//     ["foo", "bar", "qux"] ::reduce(add)::print();
//     try {
//         [1, 2, 3] ::reduce(function() { throw "Boom!"; })::print();
//     } catch (e) {
//         e::print();
//     }
//     try {
//         [1, "foo", 3] ::reduce(add)::print();
//     } catch (e) {
//         e::print();
//     }
//     try {
//         [1, 2, 3] ::reduce(add, "foo")::print();
//     } catch (e) {
//         e::print();
//     }
// }

// while (true) {
//     let str = "--hello--world--";
//     split(str)::print();
//     split(str, "")::print();
//     split(str, "-")::print();
//     split(str, "--")::print();
//     split(str, "---")::print();
//     str = "hello--world";
//     split(str)::print();
//     split(str, "")::print();
//     split(str, "-")::print();
//     split(str, "--")::print();
//     split(str, "---")::print();
// }

// {
//     print("123456" ::startswith("123456789"));
//     print("123456" ::startswith("123456789", "456"));
//     print("123456" ::startswith("123456789", "456", "123"));
// }

// for (;;) {
//     try {
//         tonumber("3.14")::print();
//     }
//     try {
//         tonumber("foo")::print();
//     }
//     try {
//         tonumber("3.14foo")::print();
//     }
//     try {
//         print(tonumber(""));
//     }
// }

// for (;;)
// try {
//     print(tostring(null), tostring(true), tostring(false), tostring(3.14), tostring("hello"), tostring([]), tostring({}), tostring(function() {}), tostring(print));
//     tostring(os)::print();
// }

// {
//     let s = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ`1234567890-=~!@#$%^&*()_+[]\\{}|;':\",./<>?你好，世界。";
//     s::print();
//     tolower(s)::print();
//     toupper(s)::print();
// }

// {
//     function foo() {}
//     function bar() {}
//     let arr = [ true, false, "Aaa", "bBb", "Bbb", "aaAa", 1, 10, 2, 20, [], {a : 1}, [ 1, 2 ], {b : 1, c : 2}, print, bar, foo ];
//     arr[20] = 3.14;
//     arr::sort();
//     for (let i = 0; i < arr::length(); i++) print(i, arr[i]);
// }

// {
//     "asd:/?#[]@!$&'()*+,;=阿斯顿"::urlescape()::print();
// }

// tojson(function(){})::print(); /* nothing */
// let json_strings = [
//     "null",
//     "true",
//     "false",
//     "-3.14e-100",
//     "\"Hello\"",
//     "[]",
//     "[\"Hello\"]",
//     "[null, [true, false, [-3.14e-100], \"Hello\"]]",
//     "{}",
//     "{\"foo\": [\"bar\"]}"
// ];
// for (let s of json_strings) {
//     s::fromjson()::tojson()::print();
// }
// let obj = {"tree": "foo"};
// print(obj.tree);

// replace("hello world, hello C", "hello", "hi")::print();
// replace("aabbcc", "bb", "")::print();
// replace("aaaa", "aa", "b")::print();
// replace("123456", "78", "9")::print();

// (99999999999999)::tostring()::print();

/* 测试 json 字符串含 byte 0 的情况 */

// {
//     try {
//         let s = "Hello\0World";
//         s::length()::print();
//         s::tojson()::print();
//     } catch (e) {
//         e::print();
//     }
// }

for (;;) {
    let s = "{\"Hello\\u0000World\":\"Hello\\u0000World\"}";
    try {
        s::fromjson()::print();
    } catch (e) {
        e::print();
    }
}