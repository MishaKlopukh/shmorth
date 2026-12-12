#define SECTION shm_float
#include "shmorth.h"
#include <math.h>

PRIM("F+", p_fadd, "( a b -- a+b ) Float add", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    FPUSH(a + b);
}
PRIM("F-", p_fsub, "( a b -- a-b ) Float subtract", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    FPUSH(a - b);
}
PRIM("F*", p_fmul, "( a b -- a*b ) Float multiply", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    FPUSH(a * b);
}
PRIM("F/", p_fdiv, "( a b -- a/b ) Float divide", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    FPUSH(a / b);
}
PRIM("FNEGATE", p_fneg, "( a -- -a ) Float negate", 0) {
    NEED(1);
    FPUSH(-FPOP());
}
PRIM("FABS", p_fabs, "( a -- |a| ) Float abs", 0) {
    NEED(1);
    FPUSH(fabs(FPOP()));
}

PRIM("F.", p_fdot, "( a -- ) Print float", 0) {
    NEED(1);
    fprintf(c->out, "%g ", FPOP());
}
PRIM("F=", p_feq, "( a b -- flag ) Float equal", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    PUSH(a == b ? -1 : 0);
}
PRIM("F<", p_flt, "( a b -- flag ) Float less than", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    PUSH(a < b ? -1 : 0);
}
PRIM("F>", p_fgt, "( a b -- flag ) Float greater", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    PUSH(a > b ? -1 : 0);
}

PRIM("S>F", p_stof, "( n -- r ) Int to float", 0) {
    NEED(1);
    FPUSH((real)POP());
}
PRIM("F>S", p_ftos, "( r -- n ) Float to int", 0) {
    NEED(1);
    PUSH((cell)FPOP());
}

PRIM("FSQRT", p_fsqrt, "( a -- sqrt(a) ) Square root", 0) {
    NEED(1);
    FPUSH(sqrt(FPOP()));
}
PRIM("FSIN", p_fsin, "( a -- sin(a) ) Sine", 0) {
    NEED(1);
    FPUSH(sin(FPOP()));
}
PRIM("FCOS", p_fcos, "( a -- cos(a) ) Cosine", 0) {
    NEED(1);
    FPUSH(cos(FPOP()));
}
PRIM("FPOW", p_fpow, "( a b -- a^b ) Power", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    FPUSH(pow(a, b));
}

PRIM("FTAN", p_ftan, "( a -- tan(a) ) Tangent", 0) {
    NEED(1);
    FPUSH(tan(FPOP()));
}
PRIM("FASIN", p_fasin, "( a -- asin(a) ) Arcsine", 0) {
    NEED(1);
    FPUSH(asin(FPOP()));
}
PRIM("FACOS", p_facos, "( a -- acos(a) ) Arccosine", 0) {
    NEED(1);
    FPUSH(acos(FPOP()));
}
PRIM("FATAN", p_fatan, "( a -- atan(a) ) Arctangent", 0) {
    NEED(1);
    FPUSH(atan(FPOP()));
}
PRIM("FATAN2", p_fatan2, "( y x -- atan2(y,x) ) 2-arg arctangent", 0) {
    NEED(2);
    real x = FPOP();
    real y = FPOP();
    FPUSH(atan2(y, x));
}
PRIM("FEXP", p_fexp, "( a -- e^a ) Exponential", 0) {
    NEED(1);
    FPUSH(exp(FPOP()));
}
PRIM("FLOG", p_flog, "( a -- ln(a) ) Natural logarithm", 0) {
    NEED(1);
    FPUSH(log(FPOP()));
}

PRIM("F<=", p_fle, "( a b -- flag ) Float less or equal", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    PUSH(a <= b ? -1 : 0);
}
PRIM("F>=", p_fge, "( a b -- flag ) Float greater or equal", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    PUSH(a >= b ? -1 : 0);
}
PRIM("F<>", p_fneq, "( a b -- flag ) Float not equal", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    PUSH(a != b ? -1 : 0);
}
PRIM("FMIN", p_fmin, "( a b -- min ) Float minimum", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    FPUSH(a < b ? a : b);
}
PRIM("FMAX", p_fmax, "( a b -- max ) Float maximum", 0) {
    NEED(2);
    real b = FPOP();
    real a = FPOP();
    FPUSH(a > b ? a : b);
}
PRIM("FDUP", p_fdup, "( r -- r r ) Duplicate float", 0) {
    NEED(1);
    PUSH(TOP());
}
PRIM("FSWAP", p_fswap, "( r1 r2 -- r2 r1 ) Swap floats", 0) {
    NEED(2);
    cell a = TOP();
    TOP()  = NOS();
    NOS()  = a;
}
PRIM("F@", p_ffetch, "( addr -- r ) Fetch float", 0) {
    NEED(1);
    TOP() = *(cell *)TOP();
}
PRIM("F!", p_fstore, "( r addr -- ) Store float", 0) {
    NEED(2);
    cell *p = (cell *)POP();
    *p      = POP();
}

WORD("SIN", p_fsin, "( a -- sin(a) ) Alias for FSIN", 0);
WORD("COS", p_fcos, "( a -- cos(a) ) Alias for FCOS", 0);
WORD("TAN", p_ftan, "( a -- tan(a) ) Alias for FTAN", 0);
WORD("SQRT", p_fsqrt, "( a -- sqrt(a) ) Alias for FSQRT", 0);
WORD("POW", p_fpow, "( a b -- a^b ) Alias for FPOW", 0);
WORD("EXP", p_fexp, "( a -- e^a ) Alias for FEXP", 0);
WORD("LOG", p_flog, "( a -- ln(a) ) Alias for FLOG", 0);
