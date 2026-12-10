import("stdlib");
// return;
// return 1;

// let a;
// if (1 > 2)
//     a = 1;

// let b;
// if (1 > 2)
//     b = 1;
// else
//     b = 2;

// let i = 4, j;
// if (i == 1) {
//     j = 1;
// } else if (i == 2) {
//     j = 2;
// } else if (i == 3) {
//     j = 3;
// } else {
//     j = 4;
// }

// let c = 0;
// while (true) {
//     {
//         if (c >= 10) {
//             {
//                 break;
//             }
//         } else {
//             c++;
//             {
//                 continue;
//             }
//         }
//     }
// }

// while (true) {
//     let c = 0;
//     try {
//         {
//             do {
//                 {
//                     if (c >= 10) {
//                         {
//                             throw "Boom!";
//                         }
//                     } else {
//                         c++;
//                         {
//                             continue;
//                         }
//                     }
//                 }
//             } while (true);
//         }
//     } catch (ex) {
//         {
//             print(c, ex);
//         }
//     }
// }

// let c = 0;
// for (let i = 0; i < 20; i++) {
//     c += i;
//     print(i, c);
//     if (i >= 10) {
//         break;
//     }
//     i++;
//     continue;
// }
// print(c);

// let arr = [];
// let never_reached;
// for (let i = 0; i < 10; i++) {
//     if (i % 2 == 0)
//         continue;
//     if (i > 7) {
//         break;
//         never_reached = 111;
//     }
//     arr[i] = [];
//     for (let j = 0; j < 10; j++) {
//         if (j % 2 == 0) {
//             {
//                 continue;
//                 never_reached = 222;
//             }
//         }
//         if (j > 5) {
//             {
//                 {
//                     break;
//                     never_reached = 333;
//                 }
//             }
//         }
//         arr[i][j] = i * j;
//     }
// }

/* examine bytecode of "for in/of" */
// for (let idx in arr);
// for (a[1] in b[2]);

// {
//     let arr = [ "a", "b", null, "c" ];
//     for (let i in arr) {
//         print(i);
//     }
//     for (let v of arr) {
//         print(v);
//     }
// }

// while (true) {
//     let arr = [ [ "a", "b", null, "c" ] ];
//     let iter = [];
//     for (iter[0] in arr[0]) {
//         print(iter[0]);
//     }
//     for (iter[0] of arr[0]) {
//         print(iter[0]);
//     }
// }

// while (true) {
//     let arr = [ {"1" : "a", "2" : "b", "3" : null, "4" : "c"} ];
//     let iter = [];
//     for (iter[0] in arr[0]) {
//         print(iter[0]);
//     }
//     for (iter[0] of arr[0]) {
//         print(iter[0]);
//     }
// }

/* test garbage collector */
// for (;;) {
//     for (let i = 0; i < 100; i++) {
//         function foo(a = [ 1, 2, 3 ], b = {"k" : "v"}) {
//             for (let j = 0; j < 20; j++) {
//                 if (j > 10) {
//                     break;
//                 }
//                 if (j % 2 == 0) {
//                     continue;
//                 }
//                 {
//                     let c = [ 4, 5, 6 ];
//                     let d = {"k" : "v"};
//                     let f = function(e = [ 7, 8, 9 ], f = {"k" : "v"}) {
//                         {
//                             return {"foo" : [ null, true, false, {hello : [ {"foo" : true && false, bar : 3 * 3}, -2, "hel" +
//                                                                                                                           "lo",
//                                                  2 * 1.1 * 3, -4.4, 5e2, -6e-2, 7.7e3, -8.8e-4, !false ]} ]};
//                         }
//                     };
//                     {
//                         if (i % 3 == 0) {
//                             {
//                                 throw "Boom!";
//                             }
//                         }
//                     }
//                     return f;
//                 }
//             }
//         }
//         try {
//             print(foo()());
//         } catch (ex) {
//             print(i, ex);
//         }
//         gc();
//     }
// }

// for (let a = 0; a < 10; a++) {
//     let b = 3;
//     print(a, b);
// }

/** 检测for in/of 循环里的 continue 是否正常 */
let get_count = 0;
function get_array() {
    get_count++;
    return [2,3,4,5,6];
}
for (let val of get_array()) {
    if (val == 3) continue;
    if (val == 5) break;
    print(val);
}
print("get_count", get_count);