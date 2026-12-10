/*

AUTHORS      : Ataniel Segundo, Omar Khayyam Ravenhurst
Last Updated : 02/12/2026
Version      : 2.1.0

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
    * 2.1.0
        - OPTION SYSTEM ADDED:
            Option(T) typedef auto-generated for every _DEFAULT_SUPPORTED_TYPES tag
            Some_Type(T, v) builds an occupied option; Some(v) is a generic
              constructor that dispatches via _Generic to the correct Some_##T
            None(T) builds an empty option (value zero-initialized via (T){0})
            option_is_some / option_is_none predicates
            option_unwrap_or(opt, default)   -> value or fallback expression
            option_unwrap_or_else(opt, fn)   -> value or computed fallback (Rust's unwrap_or_else shape)
            option_expect(opt, msg, ...)     -> unwraps or panics with a formatted message
            option_unwrap(opt)               -> shorthand for expect; panics on None,
              reporting the stringified source name of the expression
            option_map(opt, fn, U)           -> Option(T) -> Option(U), applying fn only
              to Some values and passing None through unchanged
        - VA_NARGS(...) variadic argument counter ADDED (0-62 args, GNU
          ##__VA_ARGS__ comma-swallowing + descending-sequence technique);
          intended as the foundation for TUPLE support in a future release
        - _DBG_LOC now stringifies the debugged expression itself
          (label shows both file:line and the source text of x)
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

#define _DEFAULT_SUPPORTED_TYPES(X) \
    X(i8)                \
    X(i16)               \
    X(i32)               \
    X(i64)               \
    X(u8)                \
    X(u16)               \
    X(u32)               \
    X(u64)               \
    X(f32)               \
    X(f64)               \
    X(usize)             \
    X(isize)             \
    X(cstr)              \
    X(path_t)            \
             

//! MACRO SPECIFIC UTILITY FUNCTIONS

#define _ABRA_CAT_2(a, b) a##b
#define _ABRA_CAT(a, b) _ABRA_CAT_2(a, b)


// ORIGINAL SOURCE: https://roy.ratcliffe.me/2026/05/09/variadic-argument-counting-in-c/
#define VA_NARGS(...) _VA_NARGS(_0, ##__VA_ARGS__, _VA_RSEQ63())
#define _VA_NARGS(...) _VA_ARG64(__VA_ARGS__)
#define _VA_ARG64(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, \
                  _15, _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26,  \
                  _27, _28, _29, _30, _31, _32, _33, _34, _35, _36, _37, _38,  \
                  _39, _40, _41, _42, _43, _44, _45, _46, _47, _48, _49, _50,  \
                  _51, _52, _53, _54, _55, _56, _57, _58, _59, _60, _61, _62,  \
                  _63, _64, ...)                                             _64
                  
#define _VA_RSEQ63()                                                           \
  62, 61, 60, 59, 58, 57, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46, 45, 44,  \
      43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 29, 28, 27, 26,  \
      25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, \
      6, 5, 4, 3, 2, 1, 0

#define _ABRA_REQUIRE_LVALUE(x) ((void)sizeof(&(x)))

//? MACRO SPECIFIC UTILITY FUNCTIONS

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
#define panic(fmt,...) _abra_panic_impl(__FILE__, __LINE__, fmt, ##__VA_ARGS__)

// do {fprintln(stderr,fmt,##__VA_ARGS__); exit(EXIT_FAILURE);} while(0)

static inline _abra_panic_impl(const char *file, int line, const char *msg, ...){
    va_list ap;
    va_start(ap, msg);
        vsnprintf(_TODO_TEMP_BUF, _TODO_TEMP_BUF_SIZE, msg, ap);
        fprintf(stderr, "PANIC[%s:%d]: %s\n", file, line, _TODO_TEMP_BUF);
    va_end(ap);
    abort();
    return NULL;
}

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

#define vec_last(vec)      ((vec)->items[(vec)->count - 1])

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

// Intervalo [start, end) com passo. Aceita passo negativo.
// start, end e step são reavaliados a cada iteração: passe constantes
// ou variáveis simples, nunca chamadas de função.
#define vec_append_range_with_step(vec, start, end, step)                    \
    do {                                                                     \
        RUNTIME_ASSERT_EXPR((step) != 0);                                    \
        for (i64 _ri = 0;                                                    \
             ((step) > 0) ? ((start) + (step) * _ri < (end))                 \
                          : ((start) + (step) * _ri > (end));                \
             _ri++)                                                          \
            vec_append((vec), (start) + (step) * _ri);                       \
    } while (0)

// Passo padrão = 1
#define vec_append_range(vec, start, end)                                    \
    vec_append_range_with_step((vec), (start), (end), 1)

// Passo padrão = 1
#define vec_append_range_inclusive(vec, start, end)                          \
    vec_append_range_with_step((vec), (start), (end) + 1, 1)

#define vec_free(v) do { free((v)->items); (v)->items = NULL; \
                         (v)->count = (v)->capacity = 0; } while (0)

#define Vec_Type(T) \
    typedef struct { usize count; usize capacity; T *items; } Vec_##T

#define Vec(T) _ABRA_CAT(Vec_, T)

#define vec_new(var,T) \
    struct vec_##var { usize count; usize capacity; T *items; }; \
    struct vec_##var var = {0}

#define vec_foreach(T, it, vec) for (T* it = (vec)->items; it < (vec)->items + (vec)->count; it++)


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

// A Bunch Of Useful Vector Types

#define Vec_Type_For_Defaults(tag) Vec_Type(tag);

_DEFAULT_SUPPORTED_TYPES(Vec_Type_For_Defaults);

//? VEC UTILS


//! OPTION Utils

#define Option(T) _ABRA_CAT(Option_, T)

#define Option_Type(T) typedef struct { bool has_value; T value; } _ABRA_CAT(Option_, T); static inline Option(T) _ABRA_CAT(Some_, T)(T v){ return Some_Type(T, v); }

#define Some_Type(T, v) ((Option(T)){ .has_value = true, .value = (v) })

_DEFAULT_SUPPORTED_TYPES(Option_Type)

typedef struct { bool has_value; i32 value; } Option__Bool;
static inline Option(bool) Some_bool(bool v){ return (Option(bool)){ .has_value = true, .value = v }; }

typedef struct { bool has_value; char value; } Option_char;
static inline Option(char) Some_char(char v){ return (Option(char)){ .has_value = true, .value = v }; }

typedef void* _genneric_aliasable_val_type;
typedef struct { bool has_value; void* value; } Option__genneric_aliasable_val_type;

#define Some(v) _Generic((v),\
    bool:               Some_bool,\
    char:               Some_char,\
    short:              Some_i16,\
    unsigned short:     Some_u16,\
    int:                Some_i32,\
    unsigned int:       Some_u32,\
    long:               Some_i32,\
    unsigned long:      Some_u32,\
    long long:          Some_i64,\
    unsigned long long: Some_u64,\
    float:              Some_f32,\
    double:             Some_f64,\
    char *:             Some_cstr,\
    const char *:       Some_cstr)(v)

#define None(T) ((Option(T)){ .has_value = false, .value = (T){0} })

#define option_is_none(opt) ((opt).has_value == false)
#define option_is_some(opt) ((opt).has_value == true)

// Like Rust it Panics if the Option is None
#define option_unwrap_or(opt, default_val) \
    (_ABRA_REQUIRE_LVALUE(opt), (opt).has_value ? (opt).value : (default_val))

#define option_unwrap_or_else(opt, fn_call) \
    option_unwrap_or((opt), (fn_call))

#define option_expect(opt,msg,...) \
    option_unwrap_or((opt),(panic(msg,##__VA_ARGS__), opt.value))

#define option_unwrap(opt) \
    option_expect(opt, "[PANIC] %s:%s:%d: option_unwrap(%s) is None", __FILE__, __func__, __LINE__, #opt)    

// map transforms Option(T) to Option(U) applying fn: T -> U
#define option_map(opt, fn, U) \
    ((opt).has_value ? Some(fn((opt).value)) : None(U))

//! DBG UTILS

#define _DBG_STR2(x) #x
#define _DBG_STR(x)  _DBG_STR2(x)
#define _DBG_LOC(x)  __FILE__ ":" _DBG_STR(__LINE__) " " _DBG_STR(x)

// X(tag, type, format, cast)
#define _DBG_TYPES(X) \
    X(short,   short,              "%d",   int)                \
    X(schar, signed char,   "%d", int) \
    X(uchar, unsigned char, "%u", unsigned) \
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

static inline void dbg_arr_char_impl(const char *name, const char *p, usize n) {
    printf("%s = [", name); 
        for (usize i = 0; i < n; i++) { 
            if (i) printf(", "); 
            printf("%c (%d)", p[i], (int)p[i]); 
        } 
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
    }
    printf("] (len=%zu)\n", n);
}

#define DBG_GENERIC_VEC_REGISTER(T) Vec(T): dbg_vec_##T##_impl,

#define dbg(x) _Generic((x), \
    bool              : dbg_bool_impl,    \
    signed char       : dbg_schar_impl,         \
    unsigned char     : dbg_uchar_impl,         \
    short             : dbg_short_impl,   \
    unsigned short    : dbg_ushort_impl,  \
    int               : dbg_int_impl,     \
    unsigned int      : dbg_uint_impl,    \
    long              : dbg_long_impl,    \
    unsigned long     : dbg_ulong_impl,   \
    long long         : dbg_llong_impl,   \
    unsigned long long: dbg_ullong_impl,  \
    float             : dbg_f32_impl,     \
    double            : dbg_f64_impl,     \
    long double       : dbg_ldouble_impl, \
    char *            : dbg_cstr_impl,    \
    const char *      : dbg_cstr_impl,    \
    _DEFAULT_SUPPORTED_TYPES(DBG_GENERIC_VEC_REGISTER) \
    default           : dbg_ptr_impl)(_DBG_LOC(x), (x))

#define dbg_arr_named(label, p, n) _Generic((p)[0], \
    bool:               dbg_arr_bool_impl,    \
    i8:                 dbg_arr_schar_impl,     \
    unsigned char:      dbg_arr_uchar_impl,        \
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

//Special Vector Debugging Macros for convenience

#define DBG_VEC_T_IMPL(T) \
    static inline void dbg_vec_##T##_impl(const char *name, const Vec(T) v) { \
        dbg_arr_named(name, v.items, v.count); \
    }

_DEFAULT_SUPPORTED_TYPES(DBG_VEC_T_IMPL)

//? DBG UTILS


#endif // ABRA_UTILS_H