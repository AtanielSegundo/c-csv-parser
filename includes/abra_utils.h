/*

AUTHORS      : Ataniel Segundo, Omar Khayyam Ravenhurst
Last Updated : 02/12/2026
Version      : 2.0.0

CHANGELOG:
    * 1.0.1
        - POSIX NEEDED DECLARATIONS ADDED (_FILE_OFFSET_BITS, _POSIX_C_SOURCE)
    * 1.1.0
        - RUNTIME_ASSERT AND UNREACHABLE ADDED
    * 1.2.0
        - VEC HANDLING FUNCTIONS ADDED (vec_type, vec_new, vec_get, vec_reserve, vec_append_n)
    * 1.2.1
        - Minor Integer Typing Corrections
        - get_file_size now returns i64 (64-bit safe on Windows)
        - dbg_cstr_impl escapes control characters and handles NULL
    * 1.2.2
        - File and Line added to Debug functions (_DBG_LOC)
    * 1.3.0
        - vec_get now evaluates the index once (_abra_check_idx) and is an lvalue
        - vec_append now goes through vec_reserve
    * 2.0.0  (BREAKING CHANGES)
        - Functional vec helpers ADDED, following the traditional FP convention
          (fn receives the element BY VALUE):
            vec_map, vec_map_ptr, vec_map_with       ([A] -> [B])
            vec_automap, vec_automap_ptr, vec_automap_with  ([A] -> [A], in place;
                                                             shortcuts for vec_map with dst == src)
            vec_filter (predicate by value; compacts in place when dst == src)
            vec_reduce
        - vec_map* detect dst == src and run in place instead of appending
        - BREAKING: vec_map(dst, src, T_in, it, expr) is now vec_map_with(...)
          vec_map(dst, src, fn) now takes a function that receives the VALUE
        - BREAKING: vec_automap(vec, T, it, expr) is now vec_automap_with(...)
        - BREAKING: vec_filter(dst, src, T, it, cond) now takes a predicate
          function (pred(value)); there is no _with variant yet
*/

#ifndef ABRA_UTILS_H
#define ABRA_UTILS_H

// POSIX NEEDED DECLARATIONS
#ifndef _FILE_OFFSET_BITS
    #define _FILE_OFFSET_BITS 64
#endif

#ifndef _POSIX_C_SOURCE
    #define _POSIX_C_SOURCE 200112L
#endif

#include <stdarg.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

#define _TODO_TEMP_BUF_SIZE 512
#define VEC_INIT_CAP 256

typedef   int8_t   i8;
typedef  int16_t  i16;
typedef  int32_t  i32;
typedef  int64_t  i64;

typedef   uint8_t   u8;
typedef  uint16_t  u16;
typedef  uint32_t  u32;
typedef  uint64_t  u64;

typedef   float  f32;
typedef  double  f64;

typedef  size_t   usize;
typedef  intptr_t isize;

typedef  char*    cstr;

typedef char path_t[256];

// SYSTEM REGISTER SIZE DEFINITION FOR CROSS ARCH CODE
#if defined(__SIZEOF_POINTER__)   && __SIZEOF_POINTER__ == 8 
    #define _ABRA_UTILS_SYSTEM_TYPE_ 64
#elif defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ == 4 
    #define _ABRA_UTILS_SYSTEM_TYPE_ 32
#elif defined(__arm__)
    #define _ABRA_UTILS_SYSTEM_TYPE_ 32
#elif defined(__aarch64__)
    #define _ABRA_UTILS_SYSTEM_TYPE_ 64
#elif defined(__i386__)
    #define _ABRA_UTILS_SYSTEM_TYPE_ 32
#elif defined(__x86_64__)
    #define _ABRA_UTILS_SYSTEM_TYPE_ 64
#elif defined(_WIN64)
    #define _ABRA_UTILS_SYSTEM_TYPE_ 64
#elif defined(_WIN32)
    #define _ABRA_UTILS_SYSTEM_TYPE_ 32
#endif

static inline int get_system_word_bit_size(void){
    return _ABRA_UTILS_SYSTEM_TYPE_;
}

static char _TODO_TEMP_BUF[_TODO_TEMP_BUF_SIZE];

static inline u64 abra_mag_to_bytes(u64 fac,u64 val){return (fac*val);}
#define kb_to_bytes(v) abra_mag_to_bytes(1024ULL,v) 
#define mb_to_bytes(v) abra_mag_to_bytes(1024ULL*1024ULL,v) 
#define gb_to_bytes(v) abra_mag_to_bytes(1024ULL*1024ULL*1024ULL,v) 

#define TODO(fmt,...) _TODO(__FILE__, __LINE__, _snprintf_buf(fmt, ##__VA_ARGS__))
static inline void _TODO(const char* file, int line, const char* msg){
    printf("TODO[%s:%d]: %s\n", file, line, msg);
    abort();
}
static inline const char* _snprintf_buf(const char* fmt, ...){
    va_list ap; 
    va_start(ap, fmt);
        vsnprintf(_TODO_TEMP_BUF, _TODO_TEMP_BUF_SIZE, fmt, ap);
    va_end(ap);
    return _TODO_TEMP_BUF;
}

static inline void _abra_assert_fail(const char *file, int line, const char *cond){
    fprintf(stderr, "ASSERT[%s:%d]: %s\n", file, line, cond);
    abort();
}
#define RUNTIME_ASSERT_EXPR(cond) \
    ((cond) ? (void)0 : _abra_assert_fail(__FILE__, __LINE__, #cond))

#define RUNTIME_ASSERT(c, ...) RUNTIME_ASSERT_EXPR(c)

#define UNREACHABLE() do { \
    fprintf(stderr, "UNREACHABLE[%s:%d]\n", __FILE__, __LINE__); abort(); } while (0)

#define println(fmt,...) printf(fmt"\n",##__VA_ARGS__)
#define fprintln(stream,fmt,...) fprintf(stream,fmt"\n",##__VA_ARGS__) 
#define panic(fmt,...) do {fprintln(stderr,fmt,##__VA_ARGS__); exit(EXIT_FAILURE);} while(0)

static inline i64 long_files_safe_ftell(FILE* fp){
    #if defined(_WIN32)
        return (i64)_ftelli64(fp);
    #else
        return (i64)ftello(fp);
    #endif
}
static inline i64 long_files_safe_fseek(FILE *_Stream, i64 _Offset, int _Origin){
    #if defined(_WIN32)
        return (i64)_fseeki64(_Stream,_Offset,_Origin);
    #else
        return (i64)fseeko(_Stream,(off_t)_Offset,_Origin);
    #endif
}

// returns -1 if file cant be opened
static inline i64 get_file_size(const char *file_path){
    i64 bytes = -1;
    FILE *fp = fopen(file_path, "rb");
    if (fp != NULL){
        if (long_files_safe_fseek(fp, 0, SEEK_END) == 0){
            bytes = long_files_safe_ftell(fp);
        }
        fclose(fp);
    }
    return bytes;
}

//! VEC UTILS

// Snippet Adapted from:
// https://github.com/tsoding/ded/blob/ea30e9d6/src/common.h#L45-L54
// Credits: Tsoding 
#define vec_reserve(vec, needed)                                                       \
    do {                                                                               \
        usize _need = (usize)(needed);                                                 \
        if (_need > (vec)->capacity) {                                                 \
            usize _cap = (vec)->capacity == 0 ? VEC_INIT_CAP : (vec)->capacity;        \
            while (_cap < _need) _cap *= 2;                                            \
            (vec)->items = realloc((vec)->items, _cap * sizeof(*(vec)->items));        \
            if ((vec)->items == NULL) panic("[CRITICAL] No More Memory");              \
            (vec)->capacity = _cap;                                                    \
        }                                                                              \
    } while (0)

#define vec_append(vec, item)                          \
    do {                                               \
        vec_reserve((vec), (vec)->count + 1);          \
        (vec)->items[(vec)->count++] = (item);         \
    } while (0)

#define vec_append_n(vec, src, n)                                                      \
    do {                                                                               \
        usize _n = (usize)(n);                                                         \
        if (_n > 0) {                                                                  \
            vec_reserve((vec), (vec)->count + _n);                                     \
            memcpy((vec)->items + (vec)->count, (src), _n * sizeof(*(vec)->items));    \
            (vec)->count += _n;                                                        \
        }                                                                              \
    } while (0)

#define vec_free(v) do { free((v)->items); (v)->items = NULL; \
                         (v)->count = (v)->capacity = 0; } while (0)

#define vec_type(T, Name) \
    typedef struct { usize count; usize capacity; T *items; } Name

#define vec_new(T, var) \
    struct vec_##var { usize count; usize capacity; T *items; }; \
    struct vec_##var var = {0}

#define vec_foreach(T, it, vec) for (T* it = (vec)->items; it < (vec)->items + (vec)->count; it++)

#define vec_last(vec)      ((vec)->items[(vec)->count - 1])

// Can be used as an lvalue; e.g : vec_get(&vec,i) = elem;
static inline usize _abra_check_idx(usize i, usize count, const char *file, int line){
    if (i >= count){
        fprintf(stderr, "INDEX OUT OF BOUNDS[%s:%d]: %zu >= %zu\n", file, line, i, count);
        abort();
    }
    return i;
}
#define vec_get(vec, i) \
    ((vec)->items[ _abra_check_idx((usize)(i), (vec)->count, __FILE__, __LINE__) ])

// If dst == src the map is done in place; otherwise results are
// APPENDED to dst (set dst.count = 0 first to replace its contents).
// vec_map      : fn receives the element BY VALUE   (B fn(A x))
// vec_map_ptr  : fn receives a POINTER to element   (B fn(const A *x))
// vec_map_with : inline expression, `it` is a pointer to the element
#define vec_map(dst, src, fn)                                              \
    do {                                                                   \
        usize _mn   = (src)->count;                                        \
        bool  _same = (const void *)(dst) == (const void *)(src);          \
        if (!_same) vec_reserve((dst), (dst)->count + _mn);                \
        for (usize _mi = 0; _mi < _mn; _mi++) {                            \
            if (_same) (dst)->items[_mi] = fn((src)->items[_mi]);          \
            else       (dst)->items[(dst)->count++] = fn((src)->items[_mi]); \
        }                                                                  \
    } while (0)

#define vec_map_ptr(dst, src, fn)                                          \
    do {                                                                   \
        usize _mn   = (src)->count;                                        \
        bool  _same = (const void *)(dst) == (const void *)(src);          \
        if (!_same) vec_reserve((dst), (dst)->count + _mn);                \
        for (usize _mi = 0; _mi < _mn; _mi++) {                            \
            if (_same) (dst)->items[_mi] = fn(&(src)->items[_mi]);         \
            else       (dst)->items[(dst)->count++] = fn(&(src)->items[_mi]); \
        }                                                                  \
    } while (0)

#define vec_map_with(dst, src, T_in, it, expr)                             \
    do {                                                                   \
        usize _mn   = (src)->count;                                        \
        bool  _same = (const void *)(dst) == (const void *)(src);          \
        if (!_same) vec_reserve((dst), (dst)->count + _mn);                \
        for (usize _mi = 0; _mi < _mn; _mi++) {                            \
            T_in *it = &(src)->items[_mi];                                 \
            if (_same) (dst)->items[_mi] = (expr);                         \
            else       (dst)->items[(dst)->count++] = (expr);              \
        }                                                                  \
    } while (0)

// TODO: Only Define This if Compiler Supports __typeof__ 
// #define vec_map_t(dst, src, it, expr)                                  \
//     do {                                                               \
//         vec_reserve((dst), (dst)->count + (src)->count);               \
//         for (usize _mi = 0; _mi < (src)->count; _mi++) {               \
//             __typeof__((src)->items[0]) *it = &(src)->items[_mi];      \
//             (dst)->items[(dst)->count++] = (expr);                     \
//         }                                                              \
//     } while (0)

#define vec_automap(vec, fn)                 vec_map((vec), (vec), fn)
#define vec_automap_ptr(vec, fn)             vec_map_ptr((vec), (vec), fn)
#define vec_automap_with(vec, T, it, expr)   vec_map_with((vec), (vec), T, it, expr)

#define vec_filter(dst, src, pred)                                         \
    do {                                                                   \
        usize _fn   = (src)->count;                                        \
        bool  _same = (const void *)(dst) == (const void *)(src);          \
        if (!_same) vec_reserve((dst), (dst)->count + _fn);                \
        usize _fj = _same ? 0 : (dst)->count;                              \
        for (usize _fi = 0; _fi < _fn; _fi++)                              \
            if (pred((src)->items[_fi])) (dst)->items[_fj++] = (src)->items[_fi]; \
        (dst)->count = _fj;                                                \
    } while (0)

#define vec_reduce(acc, src, T, it, expr)                              \
    do {                                                               \
        for (usize _ri = 0; _ri < (src)->count; _ri++) {               \
            T *it = &(src)->items[_ri];                                \
            (acc) = (expr);                                            \
        }                                                              \
    } while (0)

//! DBG UTILS

#define _DBG_STR2(x) #x
#define _DBG_STR(x)  _DBG_STR2(x)
#define _DBG_LOC(x)  __FILE__ ":" _DBG_STR(__LINE__) " " #x

// X(tag, type, format, cast)
#define _DBG_TYPES(X) \
    X(schar,   signed char,        "%d",   int)                \
    X(uchar,   unsigned char,      "%u",   unsigned)           \
    X(short,   short,              "%d",   int)                \
    X(ushort,  unsigned short,     "%u",   unsigned)           \
    X(int,     int,                "%d",   int)                \
    X(uint,    unsigned int,       "%u",   unsigned)           \
    X(long,    long,               "%ld",  long)               \
    X(ulong,   unsigned long,      "%lu",  unsigned long)      \
    X(llong,   long long,          "%lld", long long)          \
    X(ullong,  unsigned long long, "%llu", unsigned long long) \
    X(f32,     float,              "%f",   double)             \
    X(f64,     double,             "%f",   double)             \
    X(ldouble, long double,        "%Lf",  long double)

// scalars
#define _DBG_SCALAR(tag, T, fmt, CAST) \
    static inline void dbg_##tag##_impl(const char *name, T v) { \
        printf("%s = " fmt "\n", name, (CAST)v); }
_DBG_TYPES(_DBG_SCALAR)

// arrays
#define _DBG_ARRAY(tag, T, fmt, CAST) \
    static inline void dbg_arr_##tag##_impl(const char *name, const T *p, usize n) { \
        printf("%s = [", name); \
        for (usize i = 0; i < n; i++) { \
            if (i) printf(", "); \
            printf(fmt, (CAST)p[i]); \
        } \
        printf("] (len=%zu)\n", n); }
_DBG_TYPES(_DBG_ARRAY)

static inline void dbg_print_escaped(const char *s){
    for (; *s; s++){
        switch (*s){
            case '\n': printf("\\n");  break;
            case '\r': printf("\\r");  break;
            case '\t': printf("\\t");  break;
            case '\\': printf("\\\\");  break;
            case '"':  printf("\\\"");  break;
            default:   printf("%c",*s);
        }
    }
}

// special cases
static inline void dbg_bool_impl(const char *name, bool v) {
    printf("%s = %s\n", name, v ? "true" : "false");
}
static inline void dbg_char_impl(const char *name, char v) {
    printf("%s = '%c' (%d)\n", name, v, (int)v);
}
static inline void dbg_cstr_impl(const char *name, const char *v) {
    printf("%s = \"", name);
    if (v == NULL){
        printf("(null)");
    } else {
        dbg_print_escaped(v);
    }
    printf("\"\n");
}

static inline void dbg_ptr_impl(const char *name, const void *v) {
    printf("%s = %p\n", name, v);
}
static inline void dbg_arr_bool_impl(const char *name, const bool *p, usize n) {
    printf("%s = [", name);
    for (usize i = 0; i < n; i++) printf(i ? ", %s" : "%s", p[i] ? "true" : "false");
    printf("] (len=%zu)\n", n);
}

static inline void dbg_arr_cstr_impl(const char *name, const void *p, usize n) {
    const char *const *a = (const char *const *)p;
    printf("%s = [\n", name);
    for (usize i = 0; i < n; i++){
        printf("  [%zu] \"",i);
        if (a[i] == NULL){
            printf("(null)");
        } else {
            dbg_print_escaped(a[i]);
        }
        printf("\"\n");
        // printf("  [%zu] \"%s\"\n", i, a[i] ? a[i] : "(null)");
    }
    printf("] (len=%zu)\n", n);
}

#define dbg(x) _Generic((x), \
    bool:               dbg_bool_impl,    \
    char:               dbg_char_impl,    \
    unsigned char:      dbg_uchar_impl,   \
    short:              dbg_short_impl,   \
    unsigned short:     dbg_ushort_impl,  \
    int:                dbg_int_impl,     \
    unsigned int:       dbg_uint_impl,    \
    long:               dbg_long_impl,    \
    unsigned long:      dbg_ulong_impl,   \
    long long:          dbg_llong_impl,   \
    unsigned long long: dbg_ullong_impl,  \
    float:              dbg_f32_impl,     \
    double:             dbg_f64_impl,     \
    long double:        dbg_ldouble_impl, \
    char *:             dbg_cstr_impl,    \
    const char *:       dbg_cstr_impl,    \
    default:            dbg_ptr_impl)(_DBG_LOC(x), (x))

#define dbg_arr_named(label, p, n) _Generic((p)[0], \
    bool:               dbg_arr_bool_impl,    \
    char:               dbg_arr_schar_impl,   \
    unsigned char:      dbg_arr_uchar_impl,   \
    short:              dbg_arr_short_impl,   \
    unsigned short:     dbg_arr_ushort_impl,  \
    int:                dbg_arr_int_impl,     \
    unsigned int:       dbg_arr_uint_impl,    \
    long:               dbg_arr_long_impl,    \
    unsigned long:      dbg_arr_ulong_impl,   \
    long long:          dbg_arr_llong_impl,   \
    unsigned long long: dbg_arr_ullong_impl,  \
    float:              dbg_arr_f32_impl,     \
    double:             dbg_arr_f64_impl,     \
    char *:             dbg_arr_cstr_impl,    \
    const char *:       dbg_arr_cstr_impl,    \
    long double:        dbg_arr_ldouble_impl) ((label), (p), (n))

#define dbg_arr_n(p, n)  dbg_arr_named(_DBG_LOC(p), (p), (n))
#define dbg_arr(a)       dbg_arr_named(_DBG_LOC(a), (a), sizeof(a)/sizeof((a)[0]))
#define dbg_vec(v)       dbg_arr_named(_DBG_LOC(v), (v).items, (v).count)

#endif // ABRA_UTILS_H