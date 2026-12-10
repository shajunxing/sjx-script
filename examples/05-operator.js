
// return 1 + 2 - 3 * 4 / 5 ** 6 % 7; // 2.99923

/* test assignment expression without assignment */
// while (true) {
//     let id = 33;
//     id;
//     66;
//     ["a", null, ...["b", null, "c"], null, "d"];
//     ({"foo" : {bar : {baz : [ "a", "b" ]}}})["foo"].bar?.baz[1]; /* object { may conflict with block statement, must surround with parentheses */
//     gc();
// }

/* test operators */

/*
test whether folowing situations are wrongly parsed:
    +2      prefix expr or number?
    -2      prefix expr or number?
    1+2     1, +2
    1-2     1, -2
*/

// print(+2);
// print(-2);
// print(1 + 2);
// print(1 - 2);

// while (true) {
//     {
//         let a = 10, b = 10, c = 10, d = 10, e = 10, f = 10, g = 10;
//         a += 3;
//         b -= 3;
//         c *= 3;
//         d /= 3;
//         e %= 3;
//         f **= 3;
//         g++;
//         g--;
//         print(a, b, c, d, e, f, g);
//         let h = !(f == g);
//         let i = f != g;
//         let j = "hello";
//         let k = "world";
//         j += k;
//         print(h, i, j, k);
//         let l = j == "helloworld";
//         let m = !(j != "helloworld");
//         let n = j < k;
//         let o = null == null;
//         let p = true == true;
//         let q = 0 == -0;
//         let r = 1 < 2;
//         let s = "aaa" < "bbb";
//         print(l, m, n, o, p, q, r, s);
//         let t = false && false || true && true;
//         let u = !(false && (false || true) && true);
//         let v = !(!true);
//         print(t, u, v);
//         let w = typeof null;
//         let x = typeof w;
//         let y = typeof x;
//         let z = typeof j;
//         print(w, x, y, z);
//         let complex_expr1 = 1 + 2 * 3 < -(-((1 + 2) * 3)) && (!false); // true
//         let complex_expr2 = 1 + 2 * 3 ** 2 ** 2; // 163
//         let ternary_result = true ? "hello" : "world";
//         print(complex_expr1, complex_expr2, ternary_result);
//     }
//     gc();
// }

// {
//     let a = false;
//     a &&= true;
//     print(a);
//     a ||= true;
//     print(a);
// }

// test array and object
// let k1 = "hel", k2 = "lo", k3 = 2;
// let obj = {"foo" : true && false, bar : 3 * 3};
// let arr = [ "a", null, ...["b", null, "c"], null, "d" ];
// let complex_obj = {"foo" : [ null, true, false, {hello : [ obj, -2, k1 + k2, k3 * 1.1 * 3, -4.4, 5e2, -6e-2, 7.7e3, -8.8e-4, !false ]} ]};

// test accessor
// while (true) {
//     let acc_1 = [ {foo : {"bar" : "hello"}} ];
//     let acc_2 = [ {foo : {}}, 3 ];
//     acc_2[0]["foo"].bar = acc_1[0]["foo"]?.bar;
//     acc_2[1] **= 3;
//     print(acc_2[0]["foo"].bar, acc_2[1]);
// }

// a[0]++;

// test op_ternary wrongly run both sides of ':'
// let a = null;
// print(a == null ? "Hello" : "Hello, " + a);

/* bind operator */
// "Hello"::print();
// let obj = {
//     "val" : [ null, false, true, "Hello", [], {} ],
//     "funcs" : [ tojson, print ]
// };
// obj.val::obj.funcs[0]()::obj.funcs[1]();

// try {
//     for (let fname of ["make.bat", "foo.txt"]) {
//         print(tojson(split(read(fname), "\n")));
//     }
// } catch (err) {
//     print(err);
// }
// try {
//     for (let fname of ["make.bat", "foo.txt"]) {
//         read(fname)::split("\n")::tojson()::print();
//     }
// } catch (err) {
//     err::print();
// }

// test optimized && ||
// (true && true && true && true);
// function f1() {
//     print("f1");
//     return true;
// }
// function f2() {
//     print("f2");
//     return false;
// }
// function f3() {
//     print("f3");
//     return true;
// }
// print(f1() && f2() && f3());
// print(f1() || f2() || f3());
// print(f1() && f2() || f3());
// print(f1() || f2() && f3());
// gc();
// dump_vm();

// test prefix expression at statement beginning
// typeof(true)::print();
// +1;
// !false::print();
// 3;
// dump_vm();

/**测试自然排序 */
print("2" < "100");
print("tree" == "tree");
print("File" != "file");
print("01" != "001");
