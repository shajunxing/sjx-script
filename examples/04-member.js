// print([ 0, 1, 2, 3 ][2]);

/*
test put/get member
*/

// let a = [];
// print(a[999]);

// while (true) {
//     {
//         let a = [];
//         a[3] = "\0\e";
//         a[1] = "Hello World";
//         a[1] = "Foo";
//         let b = a[10000];
//         let c = a[2];
//         let d = a[1];
//     }
// }

/*
test array hole
*/
// while (true) {
//     let a = [];
//     a[1] = null;
//     a = [...a, ...a ];
//     let b = [...a, ...a ];
// }

// let a = {"foo": 1};
// print(a);
// print(a.foo);
// print({"foo": 1});
// print(({"foo": 1}).foo);
// let a = ({"foo":1})?.foo;
// let b = [1,2][0];

/*
test if furtunately index/key is also value
*/
// while (true) {
//     {
//         let a = 3;
//         let b = [];
//         b[a] = a;
//         let c = b[a];
//         let d = "foo";
//         let e = {};
//         e[d] = d;
//         let f = e[d];
//     }
// }

// while (true) {
//     {
//         let a = {};
//         let b = null;
//         let c = a?.foo;
//         let d = b?.foo;
//         let e = null?.foo;
//         // let f = null?.1; // syntax error
//         // let g = 3?.1; // syntax error
//     }
// }

// while (true) {
//     {
//         let a = {"foo" : 1, "bar" : 2};
//         a.foo = 4;
//         a.bar = null;
//         a.baz = 3;
//         a.qux = null;
//         let b = a.foo;
//         let c = a.bar;
//     }
// }

/*
test circular reference
*/

// while (true) {
// {
//     let a = [], b = [];
//     a[0] = b;
//     b[0] = a;
//     // a[0] = null; // break it
// }
// gc();
// }

// let mbr1 = a[3];
// let mbr2 = a[-1];
// let mbr3 = a["foo"];
// let obj1 = {"name" : "tom", "age" : 31};
// let mbr4 = obj1.name;
// let mbr5 = obj1["age"];
// let mbr6 = obj1.foo;
// let mbr7 = obj1[1234];
// let mbr8 = obj1?.foo?.bar;
// a[100] = "bingo";
// let obj2 = {"arr2" : [ obj1, [...a ] ]};
// print(a); // test if node.js skip null

// test array index
// let a = [1, 2, 3];
// print(a[-1], a[-2.3], a[1], a[2.3], a[100], a[100.1]);

/* js -d 观察测试 put_to_object_value() 函数是否工作正常 */
let obj = { "foo": 666 };
print(obj);
obj.bar = 777;
print(obj);
obj.foo = 888;
print(obj);
obj.foo = null;
print(obj);