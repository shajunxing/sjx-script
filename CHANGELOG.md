# 2026-12-04

`#include "xxx.js"` 预处理指令。

二进制库分为三类：内置默认加载的、内置手动加载的、外置（.dll/.so）。内置库大部分都调整为手动加载。二进制库加载函数load()，可加载内置和外置库

统一exe程序，统一传参规则：`解释器 [解释器参数] [脚本[脚本参数]]`，只有脚本参数传递给脚本

增加 c_data 值类型，以应对必须通过脚本间接传递，但无需在脚本里解读的、复杂结构的、需要生命周期管理的 c 程序内部数据。注意手动释放c_data后务必把data设置为 NULL，防止dtor调用失败。保险起见，编写dtor的时候也应该判断NULL（虽然free_value里面已经判断，但最好保险起见，因为无法预料谁会自己调用dtor，虽然不应该被手动调用。（其实也没什么用，因为dtor无法把void *参数置空，除非传入的是void **，但这样有太复杂，还是规定不允许手工调用dtor吧））

增删改（标准化）了里面的大量函数

现在 spawn 已经重新设计，功能非常强大，包括输入输出重定向和管道功能。system popen 函数因为有外部 shell 依赖以及与 spawn 功能重复，删除。

增加 tojson fromjson 函数

删除 variadic function/macro 等不安全代码（连我自己都记不清、编译器也无法报错）

TODO: 从根本上解决问题：“如果模块被卸载，那么析构函数依赖于该模块的c变量，清理的时候将会导致程序崩溃”

dror never error

# 2026-11-02

现在readline()在ctrl-c后会设置errno为EINTR并返回NULL

# 2026-10-28

musl 没有 fcloseall() ，删掉

# 2026-10-26

memuesc()原先比如"c:\windows"会被解析为c:\windows而不是遵循c/js习惯的c:windows，现已修复

# 2026-08-31

解决函数闭包不包含自己的问题

# 2026-06-08

新增几个命令

Bug修复

# 2026-06-06

完善文档和库

# 2026-06-04

Version 2.0

# 2025-12-19

Improved `sleep` function, now will invoke callback at beginning and at end.

Simplified standalone executables construction process.

Improved `natural_compare` function, now english letters case-insensive.

# 2025-11-25

New std function `title` `play`

Add ansi escape `\e`

Now scripts can be "compiled" to standalone executables

All windows ansi version apis changed to unicode version, to avoid several windows ansi api bugs

# 2025-10-02

New std function `map` `reduce` `filter`

New std functions `tolower` `toupper` `ceil` `floor` `trunc` `round` `modf`

Fixed logical xor error in regular expression `_match_char()`

`exec` only in posix, and added `fork` in posix

# 2025-09-11

New std function `spawn`

Bugfix: prefix expression cannot be at beginning of statement, for example: typeof(true)::print();

Adjust c function definition

New std function `stat`

Fixed `return;` not working bug

Standalized `tostring` `tojson` `todump` style, `print` `format` default is `tostring`

Added `split` with no seperator and "" seperator situation

Now `catch` is optional

More loose array index rules, now all out of bounds indexes (including negative and non-integer) will return null

Improved README for std functions

# 2025-08-08

Optimized js executable's parameter parsing

Optimized several std functions

# 2025-07-30

More std functions, see example/7-std.js for usage

Optimized `&&` `||` operator: if lhs of `&&` is false, rhs will not be executed, and if lhs of `||` is true, rhs will also not be executed 

# 2025-07-28

Reconstructed dump/tostring/tojson functions. Added more std functions.

Standalized some beginner's functions: asked chatgpt, took most popular names as possible `input`, `print`, `read`, `write`

Standalized function naming rules.

Now support posix shebang

Added regular expression pattern matching

Simplified bind operator

# 2025-07-16

Reconstructed `make.c`, now support static build, and you can combine `debug` `release` with `static` `shared` as you wish. Added a new value type `vt_c_data`, which is managed, and can be notified on garbage collection, in your C code you can handle your custom data with it, see <https://github.com/shajunxing/banana-ui> for example.

More std functions.

Many bug fixes, such as js_call() a managed function with closure; throw in js_call() won't cleanup stack; in gc, c function's arguments should also be marked; op_ternary wrongly run both sides of ':', for example, 'a == null ? "Hello" : "Hello, " + a' will failed if a is null, now op_ternary is removed and replaced with op_jump family

remove 'inscription' string type, which is harmful, useless complexity, and i wan't strings always null terminated, or so many stdlib functions require null terminated string as argument will need to extra duplication and free operations, too complicated.

Finished string escape, except '\u', i think it is too complicated and useless, i keep it origin.

Finished detailed error source line number by cross reference

Linux build with readline library

# 2025-06-23

Huge reconstruction, including bytecode, project structure, `try` `catch`, enhanced C interaction ...

# 2025-02-10

After heavy code refactoring, from introducing token cache to using `value` instead of `value *` to reduce lots of memory allocation operation (structure assignment is about 10 times faster than memory allocation), to introducing bytecodes, performance vs Python reduced from dozen to about 5, now performance problems are mainly in hashmap operations such as `js_get_variable`. Maybe in the future variable access can be optimized to array operation.

# 2025-01-27

First release.