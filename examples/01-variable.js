#!/usr/bin/env js

/*
test op_declare_variable
*/

// let a, aa = true;
// let aaa = false, b = 31.41592654e-1, c = "hello\'\"\?\\\a\b\f\n\r\t\v\0world", d = "";
// let e = [], f = {};
// let f = "Variable already exists";
// let verylooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooolongname = "?";
// for (let verylooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooolongname = 0; verylooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooolongname < 10; verylooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooolongname++) {
// }
// for (let verylooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooolongname in []){}
// for (let verylooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooolongname of []){}
// function verylooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooolongname() {}
// function foo(verylooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooolongname){}
// try{}catch(verylooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooolongname){}

/*
test op_put_variable
*/

// let a = 1;
// a = 2;
// a = 3;

/*
test op_get_variable
*/

// let a = 1;
// a = a;

/*
test op_push_xx_scope/op_pop
*/

// while (true) {
//     let a = 1; // test memory leak
//     let aa = 2;
//     let aaa = 3;
//     a = 4;
//     aa = 5;
//     aaa = 6;
// }

/*
test 'let' must be in block scope, in contrary to 'var' as function scope (old javascript syntax)
*/

// if (true)
//     let a = 1;

// if (true) {
// } else
//     let a = 1;

// while (true)
//     let a = 1;

// do
//     let a = 1;
// while (true);

// for (let i = 0; i < 2; i++)
//     let a = 1;

// for (let i in [0, 1, 2])
//     let a = 1;

// [];
// {}; // will be treated as call stack, not empty object, because call stack parsing first
// let h = [ a, b, c, d, e, {"array" : f, "object" : g, "another array" : [ 2, 3, 3 ]} ];
// delete a;
// delete b;

// test unexisted identifier
// leti;

// test variable scope
// {
//     if (true)
//         let i = 10;
//     print(i);
// }

// test string escape
// print("\'\"\?\\\a\b\f\n\r\t\v\u1234");
// let o = {"\'\"\?\\\a\b\f\n\r\t\v\u1234": "Hi"};
// for (let k in o) {
//     print(k, o[k]);
// }

/* test strtod numeric literals */
// print(0xff);

// print("c:\windows", "c:\\windows");

{
    let a = 999;
    let b = a;
}