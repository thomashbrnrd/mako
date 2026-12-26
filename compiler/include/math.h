#pragma once
double fma(double, double, double); float fmaf(float, float, float);
double sqrt(double); float sqrtf(float); double fabs(double); float fabsf(float);
double floor(double); double ceil(double); double trunc(double); double nearbyint(double); double rint(double); double round(double);
double copysign(double, double); double ldexp(double, int); double frexp(double, int*);
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf(x)
#define signbit(x) __builtin_signbit(x)
#define NAN __builtin_nanf("")
#define INFINITY __builtin_inff()
#define HUGE_VAL __builtin_inf()
