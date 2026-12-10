/* 2026-08-31 解决函数闭包不包含自己的问题 */
let a = 10;
print(a);
let b;
print(b);
for (let c = 0; c < 10; c++) print(c);
function factorial(n) {
    if (n > 1) return n * factorial(n - 1);
    else return 1;
}
factorial(4)::print();
let fibonacci = function(n) {
    if (n > 0) return n + fibonacci(n - 1);
    else return 0;
};
fibonacci(4)::print();