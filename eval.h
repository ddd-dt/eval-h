#ifndef EVAL_H
#define EVAL_H

// evaluation error codes
#define EvOK 0           // no error
#define EvDivZero 1      // division by zero
#define EvUnknownChar 2  // unsupported character
#define EvMoreLP 3       // unclosed left parenthesis
#define EvMoreRP 4       // extra right parenthesis
#define EvIllegalUnary 5 // invalid unary operator position
#define EvImplicitMul 6  // implicit multiplication not supported
#define EvMultiDot 7     // multiple decimal dots in one number
#define EvStackFull 8    // internal stack capacity exhausted
#define EvTrailingOp 9   // expression ends with operator

// global evaluation error status(NOT thread-safe)
inline int errorcode;

/**
 * scale fractional digit: compute c * base^(-ndig)
 * @tparam N Numeric type
 * @param c digit value
 * @param base numeral base
 * @param ndig fractional digit index
 * @return scaled fractional value
 * global evaluation error status(NOT thread-safe)
 * fraction scale, return c*base^(-ndig)
 */
template <typename N>
inline N fscale(N c, N base, unsigned ndig) {
    N scale = N(1);
    N invbase = scale / N(base);
    for(unsigned i = 0; i < ndig; ++i) {scale = scale * invbase;}
    return c * scale;
}

/**
 * check whether character is valid digit under specified base
 */
inline bool isnum(char c, int base) {
    if(c >= '0' && c <= '9') return (c - '0') < base;
    if(base == 16) return ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'));
    return false;
}

/**
 * convert digit char to integer value(supports 0-9, a-f, A-F)
 */
inline int ctoi(char c) {
    if(c >= '0' && c <= '9') return c - '0';
    if(c >= 'A' && c <= 'F') return c - 'A' + 10;
    return c - 'a' + 10;
}

/**
 * get operator precedence
 * '(' = lowest, +- = 1, * / = 2
 */
inline int get_prio(char op) {
    switch(op) {
        case '(': return 0;
        case '+': case '-': return 1;
        case '*': case '/': return 2;
        // unreachable: only called with op from op_stk (valid op / '(')
        default: return -1;
    }
}

/**
 * evaluate binary arithmetic operation A op B
 */
template <typename N>
inline N bineval(N A, char op, N B) {
    switch(op) {
        case '+': return A + B;
        case '-': return A - B;
        case '*': return A * B;
        case '/':
            if(B == N(0)) {errorcode = EvDivZero; return N(0);}
            return A / B;
        // unreachable, parse only pushes valid operators onto op_stk
        default: return N(0);
    }
}


/**
 * evaluate arithmetic expression string
 * supports: +-* /, parentheses, 0b/0o/0x prefixes, decimal point
 * fixed internal stack size = 256
 * @tparam N numeric type for calculation
 * @param fmt input expression string
 * @return evaluation result, type N
 * note: check global errorcode after call for error status
 */
template <typename N>
N eval(const char* fmt) {
    errorcode = EvOK;
    N num_stk[256];
    char op_stk[256];

    unsigned num_top = 0;
    unsigned op_top = 0;

    const char* p = fmt;
    int base = 10;
    bool allow_unary = true;
    bool dot_flag = false;
    unsigned ndig = 1;
    int paren_cnt = 0;
    N res(0);

    while(*p) {
        char c = *p++;

        // skip whitespace
        if(c == ' ' || c == '\t' || c == '\n') continue;

        // detect numeric base prefix: 0b 0o 0x
        if(c == '0' && allow_unary) {
            if(*p == 'b' || *p == 'B') {base = 2; ++p; continue;}
            if(*p == 'o' || *p == 'O') {base = 8; ++p; continue;}
            if(*p == 'x' || *p == 'X') {base = 16; ++p; continue;}
        }
        // parse digit
        if(isnum(c, base)) {
            N v = N(ctoi(c));
            if(dot_flag) {
                N frac = fscale(v, N(base), ndig);
                res = res + frac;
                ++ndig;
            } else res = res*base + v;
            allow_unary = false;
            continue;
        }
        // decimal dot
        if(c == '.') {
            if(dot_flag) {errorcode = EvMultiDot; goto cleanup;}
            dot_flag = true;
            ndig = 1;
            continue;
        }
        // left parenthesis
        if(c == '(') {
            if(!allow_unary) {errorcode = EvImplicitMul; goto cleanup;}
            if(op_top >= 256) {errorcode = EvStackFull; goto cleanup;}
            op_stk[op_top++] = '(';
            ++paren_cnt;
            continue;
        }
        // right parenthesis
        if(c == ')') {
            if(allow_unary) {errorcode = EvIllegalUnary; goto cleanup;}
            --paren_cnt;
            if(paren_cnt < 0) {errorcode = EvMoreRP; goto cleanup;}

            if(num_top >= 256) {errorcode = EvStackFull; goto cleanup;}
            num_stk[num_top++] = res;

            // evaluate until matching '('
            while(op_top > 0 && op_stk[op_top - 1] != '(') {
                char op = op_stk[--op_top];
                N b = num_stk[--num_top];
                N a = num_stk[--num_top];
                num_stk[num_top++] = bineval(a, op, b);
                if(errorcode) goto cleanup;
            } --op_top;

            res = num_stk[--num_top];
            base = 10;
            dot_flag = false;
            ndig = 1;
            allow_unary = false;
            continue;
        }

        // binary / unary operator: + - * /
        if(c == '+' || c == '-' || c == '*' || c == '/') {
            if((c == '+' || c == '-') && allow_unary) {
                if(c == '-') {
                    if(num_top >= 256 || op_top >= 256) {
                        errorcode = EvStackFull;
                        goto cleanup;
                    }
                    num_stk[num_top++] = N(0);
                    op_stk[op_top++] = '-';
                }
                allow_unary = true;
                continue;
            }
            if(allow_unary) {errorcode = EvIllegalUnary; goto cleanup;}

            // push completed number to stack
            if(num_top >= 256) {errorcode = EvStackFull; goto cleanup;}
            num_stk[num_top++] = res;
            res = N(0);
            base = 10;
            dot_flag = false;
            ndig = 1;

            // handle Pop higher precedence operators first
            if(op_top > 0 && get_prio(op_stk[op_top - 1]) >= get_prio(c)) {
                char op = op_stk[--op_top];
                N b = num_stk[--num_top];
                N a = num_stk[--num_top];
                num_stk[num_top++] = bineval(a, op, b);
                if(errorcode) goto cleanup;
            }

            if(op_top >= 256) {errorcode = EvStackFull; goto cleanup;}
            op_stk[op_top++] = c;
            allow_unary = true;
            continue;
        }

        // invalid charactor found
        errorcode = EvUnknownChar;
        goto cleanup;
    }

    // Expression cannot terminate with operator
    if(allow_unary) {errorcode = EvTrailingOp; goto cleanup;}
    // Push last parsed number
    if(!allow_unary) {
        if(num_top >= 256) {errorcode = EvStackFull;goto cleanup;}
        num_stk[num_top++] = res;
    }

    // Evaluate remaining operators
    while(op_top > 0) {
        char op = op_stk[--op_top];
        if(op == '(') {errorcode = EvMoreLP; goto cleanup;}
        N b = num_stk[--num_top];
        N a = num_stk[--num_top];
        num_stk[num_top++] = bineval(a, op, b);
        if(errorcode) goto cleanup;
    }

    if(paren_cnt > 0) errorcode = EvMoreLP;
cleanup:
    return (num_top > 0) ? num_stk[0] : N(0);
}
#endif