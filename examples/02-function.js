#!/usr/bin/env js

// function foo() {
// }
// foo();

/*
test parser for too much args (>255)
num of arguments can only be 0-255
*/
// function foo(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16,
//     _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31, _32,
//     _33, _34, _35, _36, _37, _38, _39, _40, _41, _42, _43, _44, _45, _46, _47, _48,
//     _49, _50, _51, _52, _53, _54, _55, _56, _57, _58, _59, _60, _61, _62, _63, _64,
//     _65, _66, _67, _68, _69, _70, _71, _72, _73, _74, _75, _76, _77, _78, _79, _80,
//     _81, _82, _83, _84, _85, _86, _87, _88, _89, _90, _91, _92, _93, _94, _95, _96,
//     _97, _98, _99, _100, _101, _102, _103, _104, _105, _106, _107, _108, _109, _110, _111, _112,
//     _113, _114, _115, _116, _117, _118, _119, _120, _121, _122, _123, _124, _125, _126, _127, _128,
//     _129, _130, _131, _132, _133, _134, _135, _136, _137, _138, _139, _140, _141, _142, _143, _144,
//     _145, _146, _147, _148, _149, _150, _151, _152, _153, _154, _155, _156, _157, _158, _159, _160,
//     _161, _162, _163, _164, _165, _166, _167, _168, _169, _170, _171, _172, _173, _174, _175, _176,
//     _177, _178, _179, _180, _181, _182, _183, _184, _185, _186, _187, _188, _189, _190, _191, _192,
//     _193, _194, _195, _196, _197, _198, _199, _200, _201, _202, _203, _204, _205, _206, _207, _208,
//     _209, _210, _211, _212, _213, _214, _215, _216, _217, _218, _219, _220, _221, _222, _223, _224,
//     _225, _226, _227, _228, _229, _230, _231, _232, _233, _234, _235, _236, _237, _238, _239, _240,
//     _241, _242, _243, _244, _245, _246, _247, _248, _249, _250, _251, _252, _253, _254, _255, _256) {}
// function foo(){}
// foo(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
//     17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
//     33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
//     49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64,
//     65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80,
//     81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96,
//     97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112,
//     113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128,
//     129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144,
//     145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 160,
//     161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175, 176,
//     177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192,
//     193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207, 208,
//     209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224,
//     225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239, 240,
//     241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255, 256);

/*
test argument get/put
*/

// function func() {
//     return;
// }
// let ret = func(3);

// function func(arg) {
//     return arg;
// }
// let ret = func(3);

// function func(arg) {
//     return arg;
// }
// let a = 3;
// let ret = func(a);

// function func(arg = 4) {
//     return arg;
// }
// let ret = func();

// function func(arg = 4) {
//     return arg;
// }
// let ret = func(3);

// function func(arg = null) {
//     return arg;
// }
// let ret = func(null);

/*
test not function value
*/
// {
//     let a = true;
// a();
//     call(a);
// }

/*
test c function
*/
// while (true) {
//     let a;
//     try {
//         function qux(arg) {
//             // print_vm_state();
//             return arg;
//             // throw arg;
//         }
//         function bar(arg) {
//             return call(call, qux, arg);
//         }
//         function foo(arg) {
//             return bar(arg);
//         }
//         a = foo(3);
//     }
// }

// {
//     call(function(...args) {
//         call(function(...args) {
//             call(function(...args) {
//                 print(...args);
//             }, ...args);
//         }, ...args);
//     }, null, true, 3.14, "hello");
// }

// let arr = [1,2,3];
// let ret = call(function(a){return a;}, arr);

/*
test spread argument
*/
// while (true) {
//     {
//         let params;
//         function foo(a, b = 2, c, ...d) {
//             params = {"a" : a, "b" : b, "c" : c, "d" : d};
//             return "Nice to meet you.";
//         }
//         let arr = [ 3, 4 ];
//         let bar = foo(1, null, ...arr);
//         let param_d = params.d;
//     }
// }

/*
test NULL hole
*/
// while (true) {
//     {
// let out_a;
// let out_b;
// function foo(a, ...b) {
//     out_a = a;
//     out_b = b;
// }
// let arr = [];
// arr[2] = 1;
// foo(...arr);
//     }
// }

/*
test too much args
*/
// function foo() {}
// let arr = [];
// arr[256] = 1;
// foo(...arr);

// function foo() {
//     let bar = function(a) {
//         let a = 1; // variable already exists
//     };
//     return bar;
// }
// foo()(2);

/*
test closure
*/

// function foo() {
//     let val;
//     function bar(v) {
//         val = v;
//     }
//     function qux() {
//         return val;
//     }
//     return {bar : bar, qux : qux};
// }
// let f = foo();
// f.bar(3);
// print(f.qux());

// while (true) { // test memory leak
//     let a;
//     function b(c) {
//         let a;
//         let d;
//         function e(f) {
//             let g;
//         }
//         let h;
//         return e;
//     }
//     let i = b("hello");
//     let j = i("world");
// }

// let a;
// function b() {
//     a = 10;
// }
// function c() {
//     return a;
// }
// b();
// let d = c();

/*
test closure circular reference
*/

// while (true) {
//     {
//         let a;
//         a = function() {};
//     }
//     gc();
// }

// while (true) {
//     {
//         let a;
//         let b = function() {};
//         a = function() {};
//     }
//     gc();
// }

// function foo(a) {
//     let d = "foo1";
//     {
//         let d = "foo2";
//         return function (b) {
//             let d = "bar1";
//             {
//                 let d = "bar2";
//                 return function (c) {
//                     // print(a, b, c, d);
//                     dump_vm();
//                 };
//             }
//         };
//     }
// }
// foo(1)(2)(3);

// test outside function returns inside another function
// let d = 4;
// function bar(c) {
//     print(a, b, c, d); // 'a' not found
// }
// function foo(a) {
//     let b = 2;
//     return bar;
// }
// foo(1)(3);

/*
test special cases
node.js, quickjs will treat both a and b as reference
node.js:
    [ 1, [ 1 ] ]
    [ 2, [ 2 ] ]
quickjs:
    1,1
    2,2
in banana script, for better performence, only strings, arrays, objects, functions are passed by reference, so a is seperated, if you want to be connected, use array or object. But after all, it is not a good practise, better not using OO style.
*/
// function foo() {
//     let a;
//     let b = [];
//     function bar(i, j) {
//         a = i;
//         b[0] = j;
//     }
//     function qux() {
//         return [a, b];
//     }
//     return [bar, qux];
// }
// let barqux = foo();
// barqux[0](1, 1);
// print(barqux[1]());
// barqux[0](2, 2);
// print(barqux[1]());

// check closure is correct
// let a = 1;
// function foo() {}
// let bar = (function(a = 1) {let b = 2; return function(){}; })();
// let baz = (function(a = 1) {let b = 2; let anony = function(){}; return anony; })();
// let qux = (function(a = 1) {let b = 2; return foo; })();
// let quxx = (function(a = 1) {let b = 2; return bar; })();

// print(function(a){return a;}(10));

// let b = function(a){return a;};
// print(b(10));

// https://zhuanlan.zhihu.com/p/1920601495604278753
// function createFib() {
//     return function(n, g) {
//         if (n <= 2)
//             return 1;
//         return g(n - 1, g) + g(n - 2, g);
//     };
// }
// let fib = createFib();
// print(fib(10, fib));

// Variable "fibB" not found
// function createFib() {
//     function fibA(n) {
//         if (n <= 2)
//             return 1;
//         return fibB(n - 1) + fibB(n - 2);
//     }
//     function fibB(n) {
//         if (n <= 2)
//             return 1;
//         return fibA(n - 1) + fibA(n - 2);
//     }
//     return fibA;
// }
// let fib = createFib();
// print(fib(36));

// function createFib() {
//     let fibs = [];
//     fibs[0] = function(n) {
//         if (n <= 2)
//             return 1;
//         return fibs[1](n - 1) + fibs[1](n - 2);
//     };
//     fibs[1] = function(n) {
//         if (n <= 2)
//             return 1;
//         return fibs[0](n - 1) + fibs[0](n - 2);
//     };
//     return fibs[0];
// }
// let fib = createFib();
// print(fib(36));

// test whether anonymous function will be gced while in use
// function foo(f) {
//     f();
// }
// foo(function(){
//     dump_vm();
//     gc();
//     dump_vm();
// });
// gc();
// dump_vm();

/*
test closure scope
*/
// function invoke(func) {
//     func();
// }
// let a = 1;
// invoke(function() {
//     let b = 2;
//     invoke(function() {
//         let c = 3;
//         invoke(function() {
//             print(a, b, c);
//         });
//     });
// });
// function outer() {
//     print(a, b, c);
// }
// invoke(function() {
//     let b = 2;
//     invoke(function() {
//         let c = 3;
//         invoke(outer); // a is reachable from outer(), but b c are not
//     });
// });
// invoke(function() {
//     let b = 2;
//     invoke(function() {
//         let c = 3;
//         let inner = outer;
//         invoke(inner); // also a is reachable, but b c are not
//     });
// });

// let factorial;
// factorial = function(n) {
//     if (n > 1) return n * factorial(n - 1);
//     else return 1;
// };
// factorial(4)::print();

// let obj = {
//     "val" : [ null, false, true, "Hello", [], {} ],
//     "funcs" : [ tostring, print ]
// };
// obj.val::obj.funcs[0]()::obj.funcs[1]();

{
    let a = 10;
    function foo() {
        import("math");
    }
    foo();
}