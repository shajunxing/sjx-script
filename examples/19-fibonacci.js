function createFib() {
    return function(n, g) {
        if (n <= 2)
            return 1;
        return g(n - 1, g) + g(n - 2, g);
    };
}
let fib = createFib();
print(fib(26, fib));
gc();
