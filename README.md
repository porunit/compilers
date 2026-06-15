```
cmake -S . -B build && cmake --build build
```

## 1. Лексер

```
var x = 10;
```

```
$ ./build/mylang --tokens prog.lang
prog.lang:1.1-3: var
prog.lang:1.5: identifier 'x'
prog.lang:1.7: =
prog.lang:1.9-10: number '10'
prog.lang:1.11: ;
prog.lang:2.1: end of file
```

## 2. Парсер

```
print 2 + 3 * 4;
```

```
$ ./build/mylang --ast prog.lang
Print
  Binary +
    Literal 2
    Binary *
      Literal 3
      Literal 4
```

## 3. Семантика

```
var x = 5;
print 1;
```

```
$ ./build/mylang --check prog.lang
prog.lang:1.1: warning: unused variable 'x'
```

```
$ echo 'print y;' | ./build/mylang --check -
-:1.7: error: undeclared variable 'y'
```

## 4. Интерпретатор

```
var s = 0;
var i = 1;
while (i <= 5) { s = s + i; i = i + 1; }
print s;
```

```
$ ./build/mylang prog.lang
15
```

## 5. Функции

```
fun fib(n) {
  if (n < 2) return n;
  return fib(n - 1) + fib(n - 2);
}
print fib(10);
```

```
$ ./build/mylang prog.lang
55
```

## 6. Оптимизатор

```
print 2 + 3 * 4;
```

```
$ ./build/mylang --emit-opt prog.lang
Print
  Literal 14
```

## 7. Массивы

```
var a = [3, 1, 2];
a[0] = 9;
print a;
print len(a);
```

```
$ ./build/mylang prog.lang
[9, 1, 2]
3
```
