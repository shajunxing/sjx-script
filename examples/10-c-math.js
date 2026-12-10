load("math");
print("ceil:", ceil(+2.4), ceil(-2.4), ceil(-0.0)); // 3 -2 0
print("floor:", floor(+2.7), floor(-2.7), floor(-0.0)); // 2 -3 0
print("round:", round(+2.3), round(+2.5), round(+2.7), round(-2.3), round(-2.5), round(-2.7), round(-0.0)); // 2 3 3 -2 -3 -3 0
print("trunc:", trunc(+2.7), trunc(-2.7), trunc(-0.0)); // 2 2 0
print("modf:", modf(123.45));
