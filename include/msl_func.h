#ifndef MSL_FUNC_H
#define MSL_FUNC_H

#include "types.h"
#include "va_args.h"

struct SHI_CAMERA;

struct SHI_CAMERA *D_put_cam2d_get(long i);
long Mc_unmount(long chan);
int __abs(int);
void __assert(const char *file, u32 line, const char *expr);
double atan(double x);
int atoi(const char *str);
void *memcpy(void *d, const void *s, ulong n);
void *memset(void *d, int c, unsigned int n);
double pow(double x, double y);
double sin(double x);
int sprintf(char *s, const char *fmt, ...);
void srand(unsigned int seed);
char *strcat(char *dst, const char *src);
char *strchr(const char *s, int c);
int strcmp(const char *a, const char *b);
char *strcpy(char *d, const char *s);
unsigned int strlen(const char *s);
int strncmp(const char *s1, const char *s2, unsigned int n);
char *strrchr(char *str, int chr);
char *strstr(const char *s, const char *t);
int vsprintf(char *s, const char *format, va_list arg);

#endif
