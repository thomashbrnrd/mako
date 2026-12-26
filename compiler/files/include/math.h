#pragma once
#ifdef __cplusplus
extern "C" {
#endif
double fma(double, double, double);
double sqrt(double);
double fabs(double);
double floor(double);
double ceil(double);
double trunc(double);
double nearbyint(double);
#ifdef __cplusplus
}
#endif
#define isnan(x) __builtin_isnan(x)
