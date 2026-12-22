/* Mini-libc: string, stdlib, math (x87), time. */
#include "efi_platform.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <ctype.h>

/* ---------------- string ---------------- */
void *memcpy(void *d, const void *s, size_t n) { void *r = d; __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory"); return r; }
void *memset(void *d, int c, size_t n) { void *r = d; __asm__ volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(c) : "memory"); return r; }
void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *a = d; const unsigned char *b = s;
    if (a == b || n == 0) return d;
    if (a < b || a >= b + n) return memcpy(d, s, n);
    a += n; b += n;
    while (n--) *--a = *--b;
    return d;
}
int memcmp(const void *a, const void *b, size_t n) { const unsigned char *x = a, *y = b; for (; n; n--, x++, y++) if (*x != *y) return *x - *y; return 0; }
void *memchr(const void *s, int c, size_t n) { const unsigned char *p = s; for (; n; n--, p++) if (*p == (unsigned char)c) return (void *)p; return NULL; }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (unsigned char)*a - (unsigned char)*b; }
int strncmp(const char *a, const char *b, size_t n) { for (; n; n--, a++, b++) { if (*a != *b) return (unsigned char)*a - (unsigned char)*b; if (!*a) return 0; } return 0; }
int strcasecmp(const char *a, const char *b) { while (*a && tolower(*a) == tolower(*b)) { a++; b++; } return tolower((unsigned char)*a) - tolower((unsigned char)*b); }
int strncasecmp(const char *a, const char *b, size_t n) { for (; n; n--, a++, b++) { int d = tolower((unsigned char)*a) - tolower((unsigned char)*b); if (d) return d; if (!*a) return 0; } return 0; }
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++)) { } return r; }
char *strncpy(char *d, const char *s, size_t n) { size_t i = 0; for (; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; return d; }
char *strcat(char *d, const char *s) { strcpy(d + strlen(d), s); return d; }
char *strncat(char *d, const char *s, size_t n) { char *e = d + strlen(d); size_t i = 0; for (; i < n && s[i]; i++) e[i] = s[i]; e[i] = 0; return d; }
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return NULL; } }
char *strrchr(const char *s, int c) { const char *r = NULL; for (;; s++) { if (*s == (char)c) r = s; if (!*s) return (char *)r; } }
char *strstr(const char *h, const char *n) { size_t l = strlen(n); if (!l) return (char *)h; for (; *h; h++) if (!strncmp(h, n, l)) return (char *)h; return NULL; }
char *strdup(const char *s) { size_t n = strlen(s) + 1; char *p = malloc(n); if (p) memcpy(p, s, n); return p; }
char *strtok(char *s, const char *d)
{
    static char *save; if (s) save = s; if (!save) return NULL;
    while (*save && strchr(d, *save)) save++;
    if (!*save) { save = NULL; return NULL; }
    char *t = save; while (*save && !strchr(d, *save)) save++;
    if (*save) *save++ = 0; else save = NULL;
    return t;
}

/* ---------------- stdlib ---------------- */
static unsigned long long rngState = 88172645463325252ull;
void srand(unsigned s) { rngState = 0x9E3779B97F4A7C15ull ^ ((unsigned long long)s * 0xBF58476D1CE4E5B9ull); if (!rngState) rngState = 1; }
int rand(void) { rngState ^= rngState << 13; rngState ^= rngState >> 7; rngState ^= rngState << 17; return (int)((rngState >> 33) & 0x7fffffff); }
int abs(int x) { return x < 0 ? -x : x; }
long labs(long x) { return x < 0 ? -x : x; }
long long llabs(long long x) { return x < 0 ? -x : x; }
char *getenv(const char *n)
{
#ifdef EFI_DEBUG
    if (!strcmp(n, "SUPERPANOPTYCUS_FPS")) return "1";     /* fps-Ausgabe des Spiels auf stderr -> COM1 */
#endif
    (void)n; return NULL;
}
int system(const char *c) { (void)c; return -1; }

unsigned long long strtoull(const char *s, char **end, int base)
{
    while (isspace((unsigned char)*s)) s++;
    int neg = 0; if (*s == '-') { neg = 1; s++; } else if (*s == '+') s++;
    if ((base == 0 || base == 16) && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { s += 2; base = 16; }
    else if (base == 0) base = s[0] == '0' ? 8 : 10;
    unsigned long long v = 0; const char *st = s;
    for (;; s++) {
        int d = isdigit((unsigned char)*s) ? *s - '0' : isalpha((unsigned char)*s) ? tolower((unsigned char)*s) - 'a' + 10 : 99;
        if (d >= base) break; v = v * base + d;
    }
    if (end) *end = (char *)(s == st ? (st) : s);
    return neg ? (unsigned long long)(-(long long)v) : v;
}
unsigned long strtoul(const char *s, char **e, int b) { return (unsigned long)strtoull(s, e, b); }
long long strtoll(const char *s, char **e, int b) { return (long long)strtoull(s, e, b); }
long strtol(const char *s, char **e, int b) { return (long)strtoull(s, e, b); }
int atoi(const char *s) { return (int)strtol(s, NULL, 10); }
long atol(const char *s) { return strtol(s, NULL, 10); }
long long atoll(const char *s) { return strtoll(s, NULL, 10); }

static long double p10l(int e)
{
    long double r = 1.0L, b = 10.0L; int n = e < 0 ? -e : e;
    while (n) { if (n & 1) r *= b; b *= b; n >>= 1; }
    return e < 0 ? 1.0L / r : r;
}
double strtod(const char *s, char **end)
{
    const char *p = s; while (isspace((unsigned char)*p)) p++;
    int neg = 0; if (*p == '-') { neg = 1; p++; } else if (*p == '+') p++;
    long double v = 0; int any = 0, dec = 0, ex = 0;
    while (isdigit((unsigned char)*p)) { v = v * 10 + (*p - '0'); p++; any = 1; }
    if (*p == '.') { p++; while (isdigit((unsigned char)*p)) { v = v * 10 + (*p - '0'); dec++; p++; any = 1; } }
    if (!any) { if (end) *end = (char *)s; return 0; }
    if (*p == 'e' || *p == 'E') {
        const char *q = p + 1; int en = 0, ok = 0; if (*q == '-') { en = 1; q++; } else if (*q == '+') q++;
        int e = 0; while (isdigit((unsigned char)*q)) { e = e * 10 + (*q - '0'); if (e > 6000) e = 6000; q++; ok = 1; }
        if (ok) { ex = en ? -e : e; p = q; }
    }
    ex -= dec;
    if (ex) v = ex < 0 ? v / p10l(-ex) : v * p10l(ex);
    if (end) *end = (char *)p;
    return neg ? -(double)v : (double)v;
}
double atof(const char *s) { return strtod(s, NULL); }

static void swapb(char *a, char *b, size_t n) { while (n--) { char t = *a; *a++ = *b; *b++ = t; } }
void qsort(void *base, size_t n, size_t sz, int (*cmp)(const void *, const void *))
{
    char *a = base;
    if (n < 2) return;
    /* Heapsort: ohne Rekursion, O(n log n) */
    for (size_t i = n / 2; i-- > 0;) { size_t r = i; for (;;) { size_t c = 2 * r + 1; if (c >= n) break; if (c + 1 < n && cmp(a + c * sz, a + (c + 1) * sz) < 0) c++; if (cmp(a + r * sz, a + c * sz) >= 0) break; swapb(a + r * sz, a + c * sz, sz); r = c; } }
    for (size_t e = n - 1; e > 0; e--) { swapb(a, a + e * sz, sz); size_t r = 0; for (;;) { size_t c = 2 * r + 1; if (c >= e) break; if (c + 1 < e && cmp(a + c * sz, a + (c + 1) * sz) < 0) c++; if (cmp(a + r * sz, a + c * sz) >= 0) break; swapb(a + r * sz, a + c * sz, sz); r = c; } }
}
void *bsearch(const void *k, const void *base, size_t n, size_t sz, int (*cmp)(const void *, const void *))
{
    size_t lo = 0, hi = n;
    while (lo < hi) { size_t m = (lo + hi) / 2; int c = cmp(k, (const char *)base + m * sz); if (!c) return (void *)((const char *)base + m * sz); if (c < 0) hi = m; else lo = m + 1; }
    return NULL;
}

/* ---------------- math (x87) ---------------- */
double fabs(double x) { return __builtin_fabs(x); }
double sqrt(double x) { return __builtin_sqrt(x); }
double floor(double x) { if (!(fabs(x) < 4503599627370496.0)) return x; double t = (double)(long long)x; return t > x ? t - 1.0 : t; }
double ceil(double x) { if (!(fabs(x) < 4503599627370496.0)) return x; double t = (double)(long long)x; return t < x ? t + 1.0 : t; }
double trunc(double x) { if (!(fabs(x) < 4503599627370496.0)) return x; return (double)(long long)x; }
double round(double x) { return x < 0 ? -floor(-x + 0.5) : floor(x + 0.5); }
long lround(double x) { return (long)round(x); }
long long llround(double x) { return (long long)round(x); }
long lrint(double x) { return (long)round(x); }
double fmin(double a, double b) { return a < b ? a : b; }
double fmax(double a, double b) { return a > b ? a : b; }
double hypot(double x, double y) { return sqrt(x * x + y * y); }

double fmod(double x, double y)
{
    if (y == 0 || isinf(x) || isnan(x) || isnan(y)) return NAN;
    double r;
    __asm__ volatile("fldl %2\n\tfldl %1\n1:\tfprem\n\tfnstsw %%ax\n\ttestb $4, %%ah\n\tjnz 1b\n\tfstpl %0\n\tfstp %%st(0)" : "=m"(r) : "m"(x), "m"(y) : "ax", "cc", "st", "st(1)");
    return r;
}
static double reduce(double x) { return fabs(x) > 1.0e5 ? fmod(x, 6.283185307179586476925) : x; }
double sin(double x) { double r; x = reduce(x); __asm__ volatile("fldl %1\n\tfsin\n\tfstpl %0" : "=m"(r) : "m"(x) : "st"); return r; }
double cos(double x) { double r; x = reduce(x); __asm__ volatile("fldl %1\n\tfcos\n\tfstpl %0" : "=m"(r) : "m"(x) : "st"); return r; }
double tan(double x) { return sin(x) / cos(x); }
double atan2(double y, double x) { double r; __asm__ volatile("fldl %1\n\tfldl %2\n\tfpatan\n\tfstpl %0" : "=m"(r) : "m"(y), "m"(x) : "st", "st(1)"); return r; }
double atan(double x) { return atan2(x, 1.0); }
double asin(double x) { if (x >= 1) return M_PI_2; if (x <= -1) return -M_PI_2; return atan2(x, sqrt(1 - x * x)); }
double acos(double x) { if (x >= 1) return 0; if (x <= -1) return M_PI; return atan2(sqrt(1 - x * x), x); }
double log(double x) { double r; if (x < 0) return NAN; if (x == 0) return -HUGE_VAL; __asm__ volatile("fldln2\n\tfldl %1\n\tfyl2x\n\tfstpl %0" : "=m"(r) : "m"(x) : "st", "st(1)"); return r; }
double log2(double x) { double r; if (x < 0) return NAN; if (x == 0) return -HUGE_VAL; __asm__ volatile("fld1\n\tfldl %1\n\tfyl2x\n\tfstpl %0" : "=m"(r) : "m"(x) : "st", "st(1)"); return r; }
double log10(double x) { double r; if (x < 0) return NAN; if (x == 0) return -HUGE_VAL; __asm__ volatile("fldlg2\n\tfldl %1\n\tfyl2x\n\tfstpl %0" : "=m"(r) : "m"(x) : "st", "st(1)"); return r; }
static double exp2_t(double t)   /* 2^t aus dem Stack-Wert; t bereits begrenzt */
{
    double r;
    __asm__ volatile("fldl %1\n\tfld %%st(0)\n\tfrndint\n\tfxch\n\tfsub %%st(1), %%st\n\tf2xm1\n\tfld1\n\tfaddp\n\tfscale\n\tfstp %%st(1)\n\tfstpl %0" : "=m"(r) : "m"(t) : "st", "st(1)");
    return r;
}
double exp(double x)
{
    if (isnan(x)) return x; if (x > 709.78) return HUGE_VAL; if (x < -745.2) return 0;
    long double t = (long double)x * 1.4426950408889634073599246810019L;
    double r;
    __asm__ volatile("fldt %1\n\tfld %%st(0)\n\tfrndint\n\tfxch\n\tfsub %%st(1), %%st\n\tf2xm1\n\tfld1\n\tfaddp\n\tfscale\n\tfstp %%st(1)\n\tfstpl %0" : "=m"(r) : "m"(t) : "st", "st(1)");
    return r;
}
double pow(double x, double y)
{
    if (y == 0 || x == 1) return 1;
    if (isnan(x) || isnan(y)) return NAN;
    int yint = (fabs(y) < 9.0e15) && (y == (double)(long long)y);
    int odd = yint && (((long long)y) & 1);
    if (x == 0) return y > 0 ? (odd ? x : 0.0) : (odd ? 1.0 / x : HUGE_VAL);
    if (isinf(y)) { double a = fabs(x); if (a == 1) return 1; return (y > 0) == (a > 1) ? HUGE_VAL : 0.0; }
    double sign = 1;
    if (x < 0) { if (!yint) return NAN; x = -x; if (odd) sign = -1; }
    if (isinf(x)) return y > 0 ? sign * HUGE_VAL : 0.0 * sign;
    long double t;
    __asm__ volatile("fldl %2\n\tfldl %1\n\tfyl2x\n\tfstpt %0" : "=m"(t) : "m"(x), "m"(y) : "st", "st(1)");
    if (t > 1024) return sign * HUGE_VAL; if (t < -1080) return 0;
    double r;
    __asm__ volatile("fldt %1\n\tfld %%st(0)\n\tfrndint\n\tfxch\n\tfsub %%st(1), %%st\n\tf2xm1\n\tfld1\n\tfaddp\n\tfscale\n\tfstp %%st(1)\n\tfstpl %0" : "=m"(r) : "m"(t) : "st", "st(1)");
    return sign * r;
}
double cbrt(double x) { return x < 0 ? -pow(-x, 1.0 / 3.0) : pow(x, 1.0 / 3.0); }
float sinf(float x) { return (float)sin(x); } float cosf(float x) { return (float)cos(x); }
float sqrtf(float x) { return __builtin_sqrtf(x); } float fabsf(float x) { return __builtin_fabsf(x); }
float floorf(float x) { return (float)floor(x); } float ceilf(float x) { return (float)ceil(x); }
float powf(float a, float b) { return (float)pow(a, b); } float atan2f(float a, float b) { return (float)atan2(a, b); }
float fminf(float a, float b) { return a < b ? a : b; } float fmaxf(float a, float b) { return a > b ? a : b; }
float roundf(float x) { return (float)round(x); } float expf(float x) { return (float)exp(x); }
float logf(float x) { return (float)log(x); } float fmodf(float a, float b) { return (float)fmod(a, b); }

/* ---------------- time ---------------- */
time_t time(time_t *t) { time_t v = efi_unix_time(); if (t) *t = v; return v; }
double difftime(time_t a, time_t b) { return (double)(a - b); }
clock_t clock(void) { return (clock_t)(efi_now() * 1000000.0); }
struct tm *gmtime(const time_t *tp)
{
    static struct tm tm;
    long long t = *tp, days = t / 86400, rem = t % 86400;
    if (rem < 0) { rem += 86400; days--; }
    tm.tm_hour = (int)(rem / 3600); tm.tm_min = (int)(rem % 3600 / 60); tm.tm_sec = (int)(rem % 60);
    tm.tm_wday = (int)((days + 4) % 7); if (tm.tm_wday < 0) tm.tm_wday += 7;
    long long z = days + 719468, era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = (long long)yoe + era * 400; unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    unsigned d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9; if (m <= 2) y++;
    tm.tm_year = (int)(y - 1900); tm.tm_mon = (int)m - 1; tm.tm_mday = (int)d; tm.tm_isdst = 0;
    static const int cum[] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    int leap = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
    tm.tm_yday = cum[m - 1] + (int)d - 1 + (leap && m > 2);
    return &tm;
}
struct tm *localtime(const time_t *t) { return gmtime(t); }
time_t mktime(struct tm *tm)
{
    long long y = tm->tm_year + 1900LL, m = tm->tm_mon;
    y += m / 12; m %= 12; if (m < 0) { m += 12; y--; }
    long long yy = y - (m < 2), era = (yy >= 0 ? yy : yy - 399) / 400;
    long long yoe = yy - era * 400, mp = (m + 9) % 12;
    long long doy = (153 * mp + 2) / 5;                               /* Tag 1 des Monats */
    long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    long long days = era * 146097 + doe - 719468 + (tm->tm_mday - 1);
    time_t t = days * 86400LL + tm->tm_hour * 3600LL + tm->tm_min * 60LL + tm->tm_sec;
    struct tm *n = gmtime(&t); if (n) *tm = *n;
    return t;
}
unsigned long long strftime(char *s, unsigned long long max, const char *f, const struct tm *tm)
{
    unsigned long long n = 0;
#define PUT(c) do { if (n + 1 >= max) { if (max) s[n] = 0; return 0; } s[n++] = (char)(c); } while (0)
#define PUT2(v) do { PUT('0' + ((v) / 10) % 10); PUT('0' + (v) % 10); } while (0)
    for (; *f; f++) {
        if (*f != '%') { PUT(*f); continue; }
        f++;
        switch (*f) {
            case 'd': PUT2(tm->tm_mday); break; case 'm': PUT2(tm->tm_mon + 1); break;
            case 'H': PUT2(tm->tm_hour); break; case 'M': PUT2(tm->tm_min); break; case 'S': PUT2(tm->tm_sec); break;
            case 'Y': { int y = tm->tm_year + 1900; PUT('0' + y / 1000 % 10); PUT('0' + y / 100 % 10); PUT('0' + y / 10 % 10); PUT('0' + y % 10); break; }
            case 'y': PUT2((tm->tm_year + 1900) % 100); break;
            case '%': PUT('%'); break;
            default: PUT('%'); PUT(*f); break;
        }
    }
    if (max) s[n] = 0;
    return n;
}
