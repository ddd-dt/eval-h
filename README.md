# eval‑h
Single‑header lightweight C++ arithmetic expression evaluator.
No external dependencies. Just include `eval.h` into your project.

## What does template do?
This library uses C++ template.
**You pick the numeric type for storage and return value.**

- `eval<double>(expr)` → store numbers as `double`, return `double` (recommended for decimal points)
- `eval<float>(expr)` → store numbers as `float`, return `float`
- `eval<int>(expr)` → store numbers as `int`, return `int`

> Warning: When using integer types, decimal fractions are silently truncated, no error will be raised.

## Features
- Operators: `+ - * /`
- parentheses `()`
- unary minus
- Numeral prefix: `0b` binary, `0o` octal, `0x` hexadecimal
- Decimal point support
- Fixed‑size internal evaluation stack, capacity = 256
- Error status reported via global variable `errorcode`

## Critical Constraints & Caveats (MUST READ)
1. **NOT thread‑safe**
   Global `inline int errorcode`. It will be overwritten on every `eval()` call.
   Read `errorcode` **immediately** after calling `eval()`.
   C++17 or newer compiler is recommended for correct linkage of inline global variable.

2. Numeral prefix limitation
   `0b / 0o / 0x` only works for numbers at top‑level scope.
   Prefix inside parentheses like `(0b100)` will not be recognized and triggers unknown‑character error.

3. Division‑by‑zero check uses exact equality `B == N(0)`
   Floating‑point near‑zero tiny values do **not** trigger `EvErrDivZero`, may produce `inf` / `nan`.
   Integer division behaves correctly.

4. Very long decimal digit sequences will cause heavy CPU loop inside `fscale`.
   This library targets normal calculator‑style input, not huge digit streams.

5. Unsupported syntax
   - Implicit multiplication: `2(3+4)` → error
   - Scientific notation such as `1e6` → unknown character error

## Error codes reference
| Macro             | Value | Description |
|-------------------|-------|-------------|
| EvOK              | 0     | Evaluation completed successfully |
| EvErrDivZero      | 1     | Division by zero |
| EvErrUnknownChar  | 2     | Invalid / unsupported character found |
| EvErrMoreLP       | 3     | Unclosed left parenthesis |
| EvErrMoreRP       | 4     | Extra redundant right parenthesis |
| EvErrIllegalUnary | 5     | Unary `+/-` placed at illegal position |
| EvErrImplicitMul  | 6     | Implicit multiplication detected |
| EvErrMultiDot     | 7     | Multiple decimal dots for single number |
| EvErrStackFull    | 8     | Internal stack limit(256) reached |
| EvErrTrailingOp   | 9     | Expression ends with operator symbol |

## Quick Example
```cpp
#include "eval.h"
#include <stdio.h>

int main() {
    // Use double for expressions with decimal points
    double result = eval<double>("0x10 + 3.14 * (5 - 2)");

    if (errorcode != EvOK) {
        fprintf(stderr, "Eval failed, error code: %d\n", errorcode)
    } else {
        printf("Result = %f\n", result);
    }

    // Integer‑only evaluation, decimals get truncated
    int intVal = eval<int>("100 / 3");
    printf("Int result = %d\n", intVal);
    return 0;
}
```

## Input Usage Hint
> Do NOT use `scanf("%s", buf)` to read expression string.
> `scanf` stops reading at whitespace character, which truncates your input like `"1 - 2"` to `"1"`.

> Use `fgets()` to read full line including spaces:
```cpp
char buf[256];
fgets(buf, sizeof(buf), stdin);
double res = eval<double>(buf);
```

## License
MIT License

## Author
Your‑Name‑Here

## Notes
- Core logic inside `eval.h`, do not modify unless you know exactly what you are doing.
- Fixed stack size 256, deep nested expressions will return `EvErrStackFull` instead of crash.
