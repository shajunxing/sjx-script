#!/usr/bin/env js

/*
uncaught error
*/

// let a = 1;
// let a = 2;

// try {
//     let a = 1;
//     let a = 2;
// }

throw("Boom!");

// try {
//     throw 3.14;
// } catch (err) {
//     let e = err;
//     print_vm();
// }

// let h = 1;
// try {
//     let i = 1;throw "something wrong";let j = 2;
// } catch (exception) {
//     let ex = exception;
//     throw ex; // test 'throw' outside 'try' block
// }
// let greetings = "hello"; // test egress of 'catch'
// throw greetings;

// test js_string_f garbage collection
// for (;;) {
//     try {
//         print(foo);
//     } catch (ex) {
//         // print(tojson(ex));
//     }
//     // dump_vm();
//     gc();
// }

// try {
//     throw("foo");
// }
// gc();
// dump_vm();

// function foo() {
//     throw "error here";
// }

// function bar() {
//     foo();
// }

// try {
//     bar();
// } catch(e) {
//     print(e);
// }

// {
//     function foo() {
//         throw "Boom!";
//     }
//     function bar() {
//         try {
//             foo();
//         } catch (e) {
//             throw e;
//         }
//     }
//     function qux() {
//         bar();
//     }
//     qux();
// }

// for (let a = 0; a < 10; a++) {
//     let b = "hi ";
//     try {
//         let c = "folks!";
//         throw b + c;
//     } catch (e) {
//         e::print();
//         break;
//     }
// }

