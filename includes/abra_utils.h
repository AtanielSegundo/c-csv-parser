/*
AUTHORS      : Ataniel Segundo, Omar Khayyam Ravenhurst
Last Updated : 11/12/2026
Version      : 2.3.1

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
    * 2.2.0
        - TUPLE SYSTEM ADDED
    * 2.3.0
        - ENUMERATE / ZIP / UNZIP ADDED:
            vec_enumerate(dst, src, T)          -> produces Enumerator(T)  (Vec of (index, value))
            vec_zip(dst, a, b, A, B)            -> produces Zip(A, B)       (Vec of pairs)
             
            vec_enumerate_with / vec_zip_with   (expression-style variants)
        - Convenience type aliases:
            Enumerator(T)  ≡  Vec(Tuple(usize, T))
            Zip(T, U)      ≡  Vec(Tuple(T, U))
        - Pre-registered Tuple(usize, T) + Vec(Tuple(usize, T)) for every
          type in _DEFAULT_SUPPORTED_TYPES (so Enumerator works out of the box)
    * 2.3.1
        - New For Each Blocks Added:
            zip_foreach(T, U, ptr_to_zip, a_it, b_it)         
            enumerator_foreach(T, ptr_to_enumerator, idx_it, val_it)
    * 2.4.0
        - DOCUMENTATION: added full Doxygen-style doc comments
          above every user-facing API element (types, macros, functions)
          in abra_utils.h
        - Each public macro, static inline function, and type alias
          now has @brief, @param, @return, @note, @warning as appropriate
          describing its purpose, parameters, return values, constraints
          and thread-safety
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

/**
 * @def _TODO_TEMP_BUF_SIZE
 * @brief Size (in bytes) of the shared temporary buffer used by TODO / panic formatting.
 * @note This buffer is shared globally; not thread-safe.
 */
#define _TODO_TEMP_BUF_SIZE 512
/**
 * @def VEC_INIT_CAP
 * @brief Initial capacity used by vec_reserve when a vector has no allocated storage.
 * @note Default value is 256 elements.
 */
#define VEC_INIT_CAP 256

/**
 * @typedef i8
 * @brief 8-bit signed integer.
 * @note Alias for int8_t.
 */
typedef   int8_t   i8;
/**
 * @typedef i16
 * @brief 16-bit signed integer.
 * @note Alias for int16_t.
 */
typedef  int16_t  i16;
/**
 * @typedef i32
 * @brief 32-bit signed integer.
 * @note Alias for int32_t.
 */
typedef  int32_t  i32;
/**
 * @typedef i64
 * @brief 64-bit signed integer.
 * @note Alias for int64_t.
 */
typedef  int64_t  i64;

/**
 * @typedef u8
 * @brief 8-bit unsigned integer.
 * @note Alias for uint8_t.
 */
typedef   uint8_t   u8;
/**
 * @typedef u16
 * @brief 16-bit unsigned integer.
 * @note Alias for uint16_t.
 */
typedef  uint16_t  u16;
/**
 * @typedef u32
 * @brief 32-bit unsigned integer.
 * @note Alias for uint32_t.
 */
typedef  uint32_t  u32;
/**
 * @typedef u64
 * @brief 64-bit unsigned integer.
 * @note Alias for uint64_t.
 */
typedef  uint64_t  u64;

/**
 * @typedef f32
 * @brief 32-bit IEEE-754 single-precision floating point.
 * @note Alias for float.
 */
typedef   float  f32;
/**
 * @typedef f64
 * @brief 64-bit IEEE-754 double-precision floating point.
 * @note Alias for double.
 */
typedef  double  f64;

/**
 * @typedef usize
 * @brief Unsigned byte size / index type.
 * @note Alias for size_t.
 */
typedef  size_t   usize;
/**
 * @typedef isize
 * @brief Signed pointer-sized integer.
 * @note Alias for intptr_t.
 */
typedef  intptr_t isize;

/**
 * @typedef cstr
 * @brief Null-terminated C string.
 * @note Alias for char*.
 */
typedef  char*    cstr;

/**
 * @typedef path_t
 * @brief Fixed-size file path buffer.
 * @note 256 characters.
 */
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

/**
 * @def _ABRA_CAT_2
 * @brief Concatenates two tokens a and b into a single token ab.
 * @param a First token.
 * @param b Second token.
 * @return The concatenated token ab.
 */
#define _ABRA_CAT_2(a, b) a##b
/**
 * @def _ABRA_CAT
 * @brief Concatenates two tokens (expands macro arguments first).
 * @param a First token.
 * @param b Second token.
 * @return The concatenated token ab with arguments expanded.
 */
#define _ABRA_CAT(a, b) _ABRA_CAT_2(a, b)

/**
 * @def _ABRA_EXPAND
 * @brief Fully expands a macro argument (forces one level of macro expansion).
 * @param expr Expression to expand.
 * @return The fully expanded expression.
 */
#define _ABRA_EXPAND(expr) expr


// ORIGINAL SOURCE: https://roy.ratcliffe.me/2026/05/09/variadic-argument-counting-in-c/
/**
 * @def VA_NARGS
 * @brief Counts the number of variadic arguments passed (supports 0-62 args).
 * @param ... Variadic arguments to count.
 * @return Number of arguments as an integer constant (0-62).
 * @note Uses GNU ##__VA_ARGS__ comma-swallowing + descending-sequence technique.
 * @warning Maximum 62 arguments supported.
 */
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

/**
 * @def _ABRA_REQUIRE_LVALUE
 * @brief Requires x to be an lvalue (used to enforce assignability).
 * @param x Expression to check.
 * @note Triggers compile error if x is not an lvalue.
 */
#define _ABRA_REQUIRE_LVALUE(x) ((void)sizeof(&(x)))

//? MACRO SPECIFIC UTILITY FUNCTIONS

static inline int get_system_word_bit_size(void){
    return _ABRA_UTILS_SYSTEM_TYPE_;
}

static char _TODO_TEMP_BUF[_TODO_TEMP_BUF_SIZE];

/**
 * @typedef u64
 * @brief 64-bit unsigned integer.
 * @note Alias for uint64_t.
 */
static inline u64 abra_mag_to_bytes(u64 fac,u64 val){return (fac*val);}
/**
 * @def kb_to_bytes
 * @brief Converts v kilobytes to bytes.
 * @param v Value in kilobytes.
 * @return v * 1024 as u64.
 */
#define kb_to_bytes(v) abra_mag_to_bytes(1024ULL,v) 
/**
 * @def mb_to_bytes
 * @brief Converts v megabytes to bytes.
 * @param v Value in megabytes.
 * @return v * 1024 * 1024 as u64.
 */
#define mb_to_bytes(v) abra_mag_to_bytes(1024ULL*1024ULL,v) 
/**
 * @def gb_to_bytes
 * @brief Converts v gigabytes to bytes.
 * @param v Value in gigabytes.
 * @return v * 1024 * 1024 * 1024 as u64.
 */
#define gb_to_bytes(v) abra_mag_to_bytes(1024ULL*1024ULL*1024ULL,v) 

/**
 * @def TODO
 * @brief Prints a TODO message with file:line and aborts the program.
 * @param fmt Format string.
 * @param ... Additional format arguments.
 * @note Calls abort() after printing; does not return.
 * @warning Uses a global temporary buffer; not thread-safe.
 */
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
/**
 * @def RUNTIME_ASSERT_EXPR
 * @brief Asserts cond at runtime; on failure prints file:line and the condition, then aborts.
 * @param cond Condition to check (must be an expression).
 * @note Does not return on failure (calls abort()).
 * @warning Condition is stringified for error message.
 */
#define RUNTIME_ASSERT_EXPR(cond) \
    ((cond) ? (void)0 : _abra_assert_fail(__FILE__, __LINE__, #cond))

/**
 * @def RUNTIME_ASSERT
 * @brief Asserts condition at runtime (variadic form; extra trailing args are ignored).
 * @param c Condition to check.
 * @param ... Ignored additional arguments.
 * @note Same behavior as RUNTIME_ASSERT_EXPR.
 */
#define RUNTIME_ASSERT(c, ...) RUNTIME_ASSERT_EXPR(c)

/**
 * @def UNREACHABLE
 * @brief Marks unreachable code: prints file:line and aborts.
 * @note Does not return (calls abort()).
 * @warning Use only for code paths that should never be reached.
 */
#define UNREACHABLE() do { \
    fprintf(stderr, "UNREACHABLE[%s:%d]\n", __FILE__, __LINE__); abort(); } while (0)

/**
 * @def println
 * @brief Prints a formatted line followed by a newline to stdout.
 * @param fmt Format string.
 * @param ... Additional format arguments.
 * @return Number of characters printed, or negative on error.
 */
#define println(fmt,...) printf(fmt"\n",##__VA_ARGS__)
/**
 * @def fprintln
 * @brief Prints a formatted line followed by a newline to the given stream.
 * @param stream Output stream (e.g., stderr, stdout, or file pointer).
 * @param fmt Format string.
 * @param ... Additional format arguments.
 * @return Number of characters printed, or negative on error.
 */
#define fprintln(stream,fmt,...) fprintf(stream,fmt"\n",##__VA_ARGS__) 
/**
 * @def panic
 * @brief Prints a formatted panic message with file:line to stderr and aborts.
 * @param fmt Format string.
 * @param ... Additional format arguments.
 * @note Does not return (calls abort()).
 * @warning Uses a global temporary buffer; not thread-safe.
 */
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

/**
 * @typedef i64
 * @brief 64-bit signed integer.
 * @note Alias for int64_t.
 */
static inline i64 long_files_safe_ftell(FILE* fp){
    #if defined(_WIN32)
        return (i64)_ftelli64(fp);
    #else
        return (i64)ftello(fp);
    #endif
}
/**
 * @typedef i64
 * @brief 64-bit signed integer.
 * @note Alias for int64_t.
 */
static inline i64 long_files_safe_fseek(FILE *_Stream, i64 _Offset, int _Origin){
    #if defined(_WIN32)
        return (i64)_fseeki64(_Stream,_Offset,_Origin);
    #else
        return (i64)fseeko(_Stream,(off_t)_Offset,_Origin);
    #endif
}

// returns -1 if file cant be opened
/**
 * @typedef i64
 * @brief 64-bit signed integer.
 * @note Alias for int64_t.
 */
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
/**
 * @def vec_reserve
 * @brief Reserves storage for at least `needed` elements, growing the vector geometrically.
 * @param vec Pointer to the vector struct (must have count, capacity, items fields).
 * @param needed Minimum number of elements to reserve space for.
 * @note Growth strategy: doubles capacity until >= needed; starts at VEC_INIT_CAP (256).
 * @warning Aborts with panic if realloc fails.
 * @warning Not thread-safe.
 */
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

/**
 * @def vec_last
 * @brief Evaluates to the last element of the vector.
 * @param vec Pointer to the vector struct.
 * @return Reference to the last element (lvalue).
 * @warning Undefined behavior if count == 0.
 */
#define vec_last(vec)      ((vec)->items[(vec)->count - 1])

/**
 * @def vec_append
 * @brief Appends a single item to the vector, reserving storage if necessary.
 * @param vec Pointer to the vector struct.
 * @param item Item to append (by value).
 * @note Calls vec_reserve internally; grows geometrically.
 * @warning Not thread-safe.
 */
#define vec_append(vec, item)                          \
    do {                                               \
        vec_reserve((vec), (vec)->count + 1);          \
        (vec)->items[(vec)->count++] = (item);         \
    } while (0)

/**
 * @def vec_append_n
 * @brief Appends n items from src to the vector, reserving storage if necessary.
 * @param vec Pointer to the destination vector struct.
 * @param src Pointer to the source array of items.
 * @param n Number of items to append.
 * @note Uses memcpy for bulk copy; calls vec_reserve internally.
 * @warning src must point to at least n valid elements.
 */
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
/**
 * @def vec_append_range_with_step
 * @brief Appends values start, start+step, ... while within [start, end) (supports negative step).
 * @param vec Pointer to the vector struct.
 * @param start Starting value (inclusive).
 * @param end Ending value (exclusive).
 * @param step Step increment (non-zero; can be negative).
 * @note start, end and step are re-evaluated each iteration: pass constants or simple variables, never function calls.
 * @warning step must not be zero (asserted).
 */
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
/**
 * @def vec_append_range
 * @brief Appends values start, start+1, ... , end-1 to the vector.
 * @param vec Pointer to the vector struct.
 * @param start Starting value (inclusive).
 * @param end Ending value (exclusive).
 * @note Equivalent to vec_append_range_with_step(vec, start, end, 1).
 */
#define vec_append_range(vec, start, end)                                    \
    vec_append_range_with_step((vec), (start), (end), 1)

// Passo padrão = 1
/**
 * @def vec_append_range_inclusive
 * @brief Appends values start, start+1, ... , end (inclusive) to the vector.
 * @param vec Pointer to the vector struct.
 * @param start Starting value (inclusive).
 * @param end Ending value (inclusive).
 * @note Equivalent to vec_append_range_with_step(vec, start, end + 1, 1).
 */
#define vec_append_range_inclusive(vec, start, end)                          \
    vec_append_range_with_step((vec), (start), (end) + 1, 1)

/**
 * @def vec_free
 * @brief Frees the vector's storage and resets count/capacity to zero.
 * @param v Pointer to the vector struct.
 * @note After calling, v->items is NULL, count and capacity are 0.
 * @warning Does not zero out the freed memory.
 */
#define vec_free(v) do { free((v)->items); (v)->items = NULL; \
                         (v)->count = (v)->capacity = 0; } while (0)

/**
 * @def Vec_Type
 * @brief Declares a Vec(T) struct type: _ABRA_CAT(Vec_, T) with count, capacity, items.
 * @param T Element type.
 * @note Generates a struct type named Vec_##T.
 */
#define Vec_Type(T) \
    typedef struct { usize count; usize capacity; T *items; } _ABRA_CAT(Vec_,T)

/**
 * @def Vec
 * @brief Shorthand for Vec_Type(T) generated type name: Vec(T) expands to Vec_##T.
 * @param T Element type.
 * @return The generated type name (Vec_##T).
 */
#define Vec(T) _ABRA_CAT(Vec_, T)

/**
 * @def vec_new
 * @brief Declares a struct type vec_##var and a zero-initialized instance named var of element type T.
 * @param var Variable name (used to generate unique struct type name).
 * @param T Element type.
 * @note Creates a struct type vec_##var and an instance var = {0}.
 */
#define vec_new(var,T) \
    struct vec_##var { usize count; usize capacity; T *items; }; \
    struct vec_##var var = {0}

/**
 * @def vec_foreach
 * @brief Iterates over a Vec(T): for (T* it = ...; it < ...; it++).
 * @param T Element type.
 * @param it Iterator variable name (pointer to T).
 * @param vec Vector expression.
 * @note it is a T* pointing to the current element.
 */
#define vec_foreach(T, it, vec) for (T* it = (vec)->items; it < (vec)->items + (vec)->count; it++)


// Can be used as an lvalue; e.g : vec_get(&vec,i) = elem;
/**
 * @typedef usize
 * @brief Unsigned byte size / index type.
 * @note Alias for size_t.
 */
static inline usize _abra_check_idx(usize i, usize count, const char *file, int line){
    if (i >= count){
        fprintf(stderr, "INDEX OUT OF BOUNDS[%s:%d]: %zu >= %zu\n", file, line, i, count);
        abort();
    }
    return i;
}
/**
 * @def vec_get
 * @brief Evaluates to vec->items[i], bounds-checked (aborts on out-of-bounds). Usable as an lvalue.
 * @param vec Pointer to the vector struct.
 * @param i Index (usize).
 * @return Reference to element i (lvalue).
 * @note Can be used on the left side of assignment: vec_get(vec, i) = value.
 * @warning Aborts on out-of-bounds access.
 */
#define vec_get(vec, i) \
    ((vec)->items[ _abra_check_idx((usize)(i), (vec)->count, __FILE__, __LINE__) ])

// If dst == src the map is done in place; otherwise results are
// APPENDED to dst (set dst.count = 0 first to replace its contents).
// vec_map      : fn receives the element BY VALUE   (B fn(A x))
// vec_map_ptr  : fn receives a POINTER to element   (B fn(const A *x))
// vec_map_with : inline expression, `it` is a pointer to the element
/**
 * @def vec_map
 * @brief Maps fn over src (fn receives element BY VALUE: B fn(A x)). If dst == src the map runs in place; otherwise results are appended to dst.
 * @param dst Pointer to destination vector.
 * @param src Pointer to source vector.
 * @param fn Function pointer taking element by value, returning new element type.
 * @note If dst == src, operates in-place; otherwise appends to dst (set dst.count = 0 first to replace contents).
 * @warning dst and src must be same element type.
 */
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

/**
 * @def vec_map_ptr
 * @brief Maps fn over src (fn receives a POINTER to element: B fn(const A *x)). If dst == src the map runs in place; otherwise results are appended to dst.
 * @param dst Pointer to destination vector.
 * @param src Pointer to source vector.
 * @param fn Function pointer taking const pointer to element, returning new element type.
 * @note If dst == src, operates in-place; otherwise appends to dst.
 * @warning dst and src must be same element type.
 */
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

/**
 * @def vec_map_with
 * @brief Maps an inline expression over src (it is a pointer to the element). If dst == src the map runs in place; otherwise results are appended to dst.
 * @param dst Pointer to destination vector.
 * @param src Pointer to source vector.
 * @param T_in Input element type.
 * @param it Iterator variable name (pointer to T_in).
 * @param expr Expression yielding output element (can use *it).
 * @note If dst == src, operates in-place; otherwise appends to dst.
 * @warning dst and src must be same element type.
 */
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

/**
 * @def vec_automap
 * @brief Applies fn to every element of vec in place.
 * @param vec Pointer to vector (modified in place).
 * @param fn Function pointer taking element by value, returning same type.
 * @note Equivalent to vec_map(vec, vec, fn).
 */
#define vec_automap(vec, fn)                 vec_map((vec), (vec), fn)
/**
 * @def vec_automap_ptr
 * @brief Applies fn to every element of vec in place (fn receives a pointer).
 * @param vec Pointer to vector (modified in place).
 * @param fn Function pointer taking const pointer to element, returning same type.
 * @note Equivalent to vec_map_ptr(vec, vec, fn).
 */
#define vec_automap_ptr(vec, fn)             vec_map_ptr((vec), (vec), fn)
/**
 * @def vec_automap_with
 * @brief Applies an inline expression to every element of vec in place.
 * @param vec Pointer to vector (modified in place).
 * @param T Element type.
 * @param it Iterator variable name (pointer to T).
 * @param expr Expression yielding new element value (can use *it).
 * @note Equivalent to vec_map_with(vec, vec, T, it, expr).
 */
#define vec_automap_with(vec, T, it, expr)   vec_map_with((vec), (vec), T, it, expr)

/**
 * @def vec_filter
 * @brief Copies elements of src that satisfy pred into dst (in place when dst == src).
 * @param dst Pointer to destination vector.
 * @param src Pointer to source vector.
 * @param pred Predicate function taking element by value, returning bool.
 * @note If dst == src, compacts in place; otherwise appends to dst.
 * @warning dst and src must be same element type.
 */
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

/**
 * @def vec_reduce
 * @brief Reduces src into acc: acc = expr for each element (it points to the element).
 * @param acc Accumulator variable (lvalue, modified each iteration).
 * @param src Pointer to source vector.
 * @param T Element type.
 * @param it Iterator variable name (pointer to T).
 * @param expr Expression yielding new accumulator value (can use *it).
 * @note The expression is evaluated for each element; final acc holds the reduced result.
 */
#define vec_reduce(acc, src, T, it, expr)                              \
    do {                                                               \
        for (usize _ri = 0; _ri < (src)->count; _ri++) {               \
            T *it = &(src)->items[_ri];                                \
            (acc) = (expr);                                            \
        }                                                              \
    } while (0)

// A Bunch Of Useful Vector Types

/**
 * @def Vec_Type_For_Defaults
 * @brief Registers Vec_Type(tag) for a single supported type tag.
 * @param tag Type tag from _DEFAULT_SUPPORTED_TYPES.
 * @note Used internally to generate Vec types for all default types.
 */
#define Vec_Type_For_Defaults(tag) Vec_Type(tag);

_DEFAULT_SUPPORTED_TYPES(Vec_Type_For_Defaults);

//? VEC UTILS


//! OPTION Utils

/**
 * @def Option
 * @brief Option(T) is the option type name for element type T: Option_##T.
 * @param T Element type.
 * @return The generated type name (Option_##T).
 */
#define Option(T) _ABRA_CAT(Option_, T)

/**
 * @def Option_Type
 * @brief Defines Option_Type(T) struct { has_value; value; } and Some_##T constructor.
 * @param T Element type.
 * @note Generates Option_##T struct and Some_##T constructor function.
 */
#define Option_Type(T) typedef struct { bool has_value; T value; } _ABRA_CAT(Option_, T); static inline Option(T) _ABRA_CAT(Some_, T)(T v){ return Some_Type(T, v); }

/**
 * @def Some_Type
 * @brief Builds an occupied Option(T): ((Option(T)){ .has_value = true, .value = (v) }).
 * @param T Element type.
 * @param v Value to wrap.
 * @return Option(T) with has_value = true.
 */
#define Some_Type(T, v) ((Option(T)){ .has_value = true, .value = (v) })

_DEFAULT_SUPPORTED_TYPES(Option_Type)

typedef struct { bool has_value; i32 value; } Option__Bool;
/**
 * @def Option
 * @brief Option(T) is the option type name for element type T: Option_##T.
 * @param T Element type.
 * @return The generated type name (Option_##T).
 */
static inline Option(bool) Some_bool(bool v){ return (Option(bool)){ .has_value = true, .value = v }; }

typedef struct { bool has_value; char value; } Option_char;
/**
 * @def Option
 * @brief Option(T) is the option type name for element type T: Option_##T.
 * @param T Element type.
 * @return The generated type name (Option_##T).
 */
static inline Option(char) Some_char(char v){ return (Option(char)){ .has_value = true, .value = v }; }

typedef void* _genneric_aliasable_val_type;
typedef struct { bool has_value; void* value; } Option__genneric_aliasable_val_type;

/**
 * @def Some
 * @brief Generic Some(v) constructor: dispatches via _Generic to the correct Some_##T.
 * @param v Value to wrap (type determines which Some_##T is called).
 * @return Option(T) with has_value = true.
 * @note Supported types: bool, char, short, int, long, long long, float, double, char*, const char*.
 */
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

/**
 * @def None
 * @brief Builds an empty Option(T) (value zero-initialized via (T){0}).
 * @param T Element type.
 * @return Option(T) with has_value = false.
 */
#define None(T) ((Option(T)){ .has_value = false, .value = (T){0} })

/**
 * @def option_is_none
 * @brief True if the option has no value.
 * @param opt Option expression.
 * @return true if has_value == false, false otherwise.
 */
#define option_is_none(opt) ((opt).has_value == false)
/**
 * @def option_is_some
 * @brief True if the option holds a value.
 * @param opt Option expression.
 * @return true if has_value == true, false otherwise.
 */
#define option_is_some(opt) ((opt).has_value == true)

// Like Rust it Panics if the Option is None
/**
 * @def option_unwrap_or
 * @brief Returns opt.value if Some, otherwise default_val (opt must be an lvalue).
 * @param opt Option expression (lvalue).
 * @param default_val Fallback value.
 * @return opt.value if has_value, otherwise default_val.
 * @note Requires opt to be an lvalue (enforced by _ABRA_REQUIRE_LVALUE).
 */
#define option_unwrap_or(opt, default_val) \
    (_ABRA_REQUIRE_LVALUE(opt), (opt).has_value ? (opt).value : (default_val))

/**
 * @def option_unwrap_or_else
 * @brief Returns opt.value if Some, otherwise the result of fn_call (Rust's unwrap_or_else shape).
 * @param opt Option expression.
 * @param fn_call Expression to evaluate for fallback (e.g., a function call).
 * @return opt.value if has_value, otherwise fn_call result.
 * @note fn_call is only evaluated if opt is None.
 */
#define option_unwrap_or_else(opt, fn_call) \
    option_unwrap_or((opt), (fn_call))

/**
 * @def option_expect
 * @brief Unwraps opt or panics with a formatted message (msg, ...).
 * @param opt Option expression.
 * @param msg Format string.
 * @param ... Additional format arguments.
 * @return opt.value if has_value.
 * @note Does not return on None (calls panic()).
 */
#define option_expect(opt,msg,...) \
    option_unwrap_or((opt),(panic(msg,##__VA_ARGS__), opt.value))

/**
 * @def option_unwrap
 * @brief Unwraps opt or panics, reporting the stringified name of opt and file:func:line.
 * @param opt Option expression.
 * @return opt.value if has_value.
 * @note Does not return on None (calls panic() with detailed location).
 * @warning Panic message includes __FILE__, __func__, __LINE__, and #opt.
 */
#define option_unwrap(opt) \
    option_expect(opt, "[PANIC] %s:%s:%d: option_unwrap(%s) is None", __FILE__, __func__, __LINE__, #opt)    

// map transforms Option(T) to Option(U) applying fn: T -> U
/**
 * @def option_map
 * @brief Maps opt (Option(T)) through fn: T -> U, yielding Option(U); None passes through unchanged.
 * @param opt Option expression.
 * @param fn Function taking T, returning U.
 * @param U Output element type.
 * @return Option(U) with mapped value, or None(U) if opt was None.
 */
#define option_map(opt, fn, U) \
    ((opt).has_value ? Some(fn((opt).value)) : None(U))

//! TUPLE UTILS

#define _Tuple_Salt(Tag,Salt) _ABRA_CAT(Tag,Salt)

#define _Tuple_Type_Tag_2(A,B)                              _ABRA_CAT(_ABRA_CAT(_,A)     ,_ABRA_CAT(_,B))
#define _Tuple_Type_Tag_3(A,B,C)                            _ABRA_CAT(_Tuple_Type_Tag_2(A,B)  ,_ABRA_CAT(_,C))
#define _Tuple_Type_Tag_4(A,B,C,D)                          _ABRA_CAT(_Tuple_Type_Tag_3(A,B,C),_ABRA_CAT(_,D))
#define _Tuple_Type_Tag_5(A,B,C,D,E)                        _ABRA_CAT(_Tuple_Type_Tag_4(A,B,C,D),_ABRA_CAT(_,E))
#define _Tuple_Type_Tag_6(A,B,C,D,E,F)                      _ABRA_CAT(_Tuple_Type_Tag_5(A,B,C,D,E),_ABRA_CAT(_,F))
#define _Tuple_Type_Tag_7(A,B,C,D,E,F,G)                    _ABRA_CAT(_Tuple_Type_Tag_6(A,B,C,D,E,F),_ABRA_CAT(_,G))
#define _Tuple_Type_Tag_8(A,B,C,D,E,F,G,H)                  _ABRA_CAT(_Tuple_Type_Tag_7(A,B,C,D,E,F,G),_ABRA_CAT(_,H))
#define _Tuple_Type_Tag_9(A,B,C,D,E,F,G,H,I)                _ABRA_CAT(_Tuple_Type_Tag_8(A,B,C,D,E,F,G,H),_ABRA_CAT(_,I))
#define _Tuple_Type_Tag_10(A,B,C,D,E,F,G,H,I,J)             _ABRA_CAT(_Tuple_Type_Tag_9(A,B,C,D,E,F,G,H,I),_ABRA_CAT(_,J))
#define _Tuple_Type_Tag_11(A,B,C,D,E,F,G,H,I,J,K)           _ABRA_CAT(_Tuple_Type_Tag_10(A,B,C,D,E,F,G,H,I,J),_ABRA_CAT(_,K))
#define _Tuple_Type_Tag_12(A,B,C,D,E,F,G,H,I,J,K,L)         _ABRA_CAT(_Tuple_Type_Tag_11(A,B,C,D,E,F,G,H,I,J,K),_ABRA_CAT(_,L))
#define _Tuple_Type_Tag_13(A,B,C,D,E,F,G,H,I,J,K,L,M)       _ABRA_CAT(_Tuple_Type_Tag_12(A,B,C,D,E,F,G,H,I,J,K,L),_ABRA_CAT(_,M))
#define _Tuple_Type_Tag_14(A,B,C,D,E,F,G,H,I,J,K,L,M,N)     _ABRA_CAT(_Tuple_Type_Tag_13(A,B,C,D,E,F,G,H,I,J,K,L,M),_ABRA_CAT(_,N))
#define _Tuple_Type_Tag_15(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O)   _ABRA_CAT(_Tuple_Type_Tag_14(A,B,C,D,E,F,G,H,I,J,K,L,M,N),_ABRA_CAT(_,O))
#define _Tuple_Type_Tag_16(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P) _ABRA_CAT(_Tuple_Type_Tag_15(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O),_ABRA_CAT(_,P))

#define _Tuple_2(A,B)                              _Tuple_Salt(_Tuple_Type_Tag_2(A,B),_Tuple_2)
#define _Tuple_3(A,B,C)                            _Tuple_Salt(_Tuple_Type_Tag_3(A,B,C),_Tuple_3)
#define _Tuple_4(A,B,C,D)                          _Tuple_Salt(_Tuple_Type_Tag_4(A,B,C,D),_Tuple_4)
#define _Tuple_5(A,B,C,D,E)                        _Tuple_Salt(_Tuple_Type_Tag_5(A,B,C,D,E),_Tuple_5)
#define _Tuple_6(A,B,C,D,E,F)                      _Tuple_Salt(_Tuple_Type_Tag_6(A,B,C,D,E,F),_Tuple_6)
#define _Tuple_7(A,B,C,D,E,F,G)                    _Tuple_Salt(_Tuple_Type_Tag_7(A,B,C,D,E,F,G),_Tuple_7)
#define _Tuple_8(A,B,C,D,E,F,G,H)                  _Tuple_Salt(_Tuple_Type_Tag_8(A,B,C,D,E,F,G,H),_Tuple_8)
#define _Tuple_9(A,B,C,D,E,F,G,H,I)                _Tuple_Salt(_Tuple_Type_Tag_9(A,B,C,D,E,F,G,H,I),_Tuple_9)
#define _Tuple_10(A,B,C,D,E,F,G,H,I,J)             _Tuple_Salt(_Tuple_Type_Tag_10(A,B,C,D,E,F,G,H,I,J),_Tuple_10)
#define _Tuple_11(A,B,C,D,E,F,G,H,I,J,K)           _Tuple_Salt(_Tuple_Type_Tag_11(A,B,C,D,E,F,G,H,I,J,K),_Tuple_11)
#define _Tuple_12(A,B,C,D,E,F,G,H,I,J,K,L)         _Tuple_Salt(_Tuple_Type_Tag_12(A,B,C,D,E,F,G,H,I,J,K,L),_Tuple_12)
#define _Tuple_13(A,B,C,D,E,F,G,H,I,J,K,L,M)       _Tuple_Salt(_Tuple_Type_Tag_13(A,B,C,D,E,F,G,H,I,J,K,L,M),_Tuple_13)
#define _Tuple_14(A,B,C,D,E,F,G,H,I,J,K,L,M,N)     _Tuple_Salt(_Tuple_Type_Tag_14(A,B,C,D,E,F,G,H,I,J,K,L,M,N),_Tuple_14)
#define _Tuple_15(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O)   _Tuple_Salt(_Tuple_Type_Tag_15(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O),_Tuple_15)
#define _Tuple_16(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P) _Tuple_Salt(_Tuple_Type_Tag_16(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P),_Tuple_16)

// For Convenience The Number After _Tuple_Fields_<n> is actualy 2*(n_args) passed

#define _Tuple_Fields_2(T_A,A)                                                      struct {T_A _0;} ; struct {T_A A;};
#define _Tuple_Fields_4(T_A,A,T_B,B)                                                struct {T_A _0; T_B _1;}; struct {T_A A; T_B B;};
#define _Tuple_Fields_6(T_A,A,T_B,B,T_C,C)                                          struct {T_A _0; T_B _1; T_C _2;}; struct {T_A A; T_B B; T_C C;};
#define _Tuple_Fields_8(T_A,A,T_B,B,T_C,C,T_D,D)                                    struct {T_A _0; T_B _1; T_C _2; T_D _3;}; struct {T_A A; T_B B; T_C C; T_D D;};
#define _Tuple_Fields_10(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E)                             struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E;};
#define _Tuple_Fields_12(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F)                       struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F;};
#define _Tuple_Fields_14(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F,T_G,G)                 struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5; T_G _6;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F; T_G G;};
#define _Tuple_Fields_16(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F,T_G,G,T_H,H)           struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5; T_G _6; T_H _7;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F; T_G G; T_H H;};
#define _Tuple_Fields_18(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F,T_G,G,T_H,H,T_I,I)     struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5; T_G _6; T_H _7; T_I _8;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F; T_G G; T_H H; T_I I;};
#define _Tuple_Fields_20(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F,T_G,G,T_H,H,T_I,I,T_J,J) struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5; T_G _6; T_H _7; T_I _8; T_J _9;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F; T_G G; T_H H; T_I I; T_J J;};
#define _Tuple_Fields_22(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F,T_G,G,T_H,H,T_I,I,T_J,J,T_K,K) struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5; T_G _6; T_H _7; T_I _8; T_J _9; T_K _10;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F; T_G G; T_H H; T_I I; T_J J; T_K K;};
#define _Tuple_Fields_24(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F,T_G,G,T_H,H,T_I,I,T_J,J,T_K,K,T_L,L) struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5; T_G _6; T_H _7; T_I _8; T_J _9; T_K _10; T_L _11;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F; T_G G; T_H H; T_I I; T_J J; T_K K; T_L L;};
#define _Tuple_Fields_26(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F,T_G,G,T_H,H,T_I,I,T_J,J,T_K,K,T_L,L,T_M,M) struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5; T_G _6; T_H _7; T_I _8; T_J _9; T_K _10; T_L _11; T_M _12;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F; T_G G; T_H H; T_I I; T_J J; T_K K; T_L L; T_M M;};
#define _Tuple_Fields_28(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F,T_G,G,T_H,H,T_I,I,T_J,J,T_K,K,T_L,L,T_M,M,T_N,N) struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5; T_G _6; T_H _7; T_I _8; T_J _9; T_K _10; T_L _11; T_M _12; T_N _13;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F; T_G G; T_H H; T_I I; T_J J; T_K K; T_L L; T_M M; T_N N;};
#define _Tuple_Fields_30(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F,T_G,G,T_H,H,T_I,I,T_J,J,T_K,K,T_L,L,T_M,M,T_N,N,T_O,O) struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5; T_G _6; T_H _7; T_I _8; T_J _9; T_K _10; T_L _11; T_M _12; T_N _13; T_O _14;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F; T_G G; T_H H; T_I I; T_J J; T_K K; T_L L; T_M M; T_N N; T_O O;};
#define _Tuple_Fields_32(T_A,A,T_B,B,T_C,C,T_D,D,T_E,E,T_F,F,T_G,G,T_H,H,T_I,I,T_J,J,T_K,K,T_L,L,T_M,M,T_N,N,T_O,O,T_P,P) struct {T_A _0; T_B _1; T_C _2; T_D _3; T_E _4; T_F _5; T_G _6; T_H _7; T_I _8; T_J _9; T_K _10; T_L _11; T_M _12; T_N _13; T_O _14; T_P _15;}; struct {T_A A; T_B B; T_C C; T_D D; T_E E; T_F F; T_G G; T_H H; T_I I; T_J J; T_K K; T_L L; T_M M; T_N N; T_O O; T_P P;};

#define _Tuple_Type_Taged_2(Tag,A,B)                              typedef struct _Tuple_2(A,B)                              {A _0; B _1;} Tag
#define _Tuple_Type_Taged_3(Tag,A,B,C)                            typedef struct _Tuple_3(A,B,C)                            {A _0; B _1; C _2;} Tag
#define _Tuple_Type_Taged_4(Tag,A,B,C,D)                          typedef struct _Tuple_4(A,B,C,D)                          {A _0; B _1; C _2; D _3;} Tag
#define _Tuple_Type_Taged_5(Tag,A,B,C,D,E)                        typedef struct _Tuple_5(A,B,C,D,E)                        {A _0; B _1; C _2; D _3; E _4;} Tag
#define _Tuple_Type_Taged_6(Tag,A,B,C,D,E,F)                      typedef struct _Tuple_6(A,B,C,D,E,F)                      {A _0; B _1; C _2; D _3; E _4; F _5;} Tag
#define _Tuple_Type_Taged_7(Tag,A,B,C,D,E,F,G)                    typedef struct _Tuple_7(A,B,C,D,E,F,G)                    {A _0; B _1; C _2; D _3; E _4; F _5; G _6;} Tag
#define _Tuple_Type_Taged_8(Tag,A,B,C,D,E,F,G,H)                  typedef struct _Tuple_8(A,B,C,D,E,F,G,H)                  {A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7;} Tag
#define _Tuple_Type_Taged_9(Tag,A,B,C,D,E,F,G,H,I)                typedef struct _Tuple_9(A,B,C,D,E,F,G,H,I)                {A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8;} Tag
#define _Tuple_Type_Taged_10(Tag,A,B,C,D,E,F,G,H,I,J)             typedef struct _Tuple_10(A,B,C,D,E,F,G,H,I,J)             {A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9;} Tag
#define _Tuple_Type_Taged_11(Tag,A,B,C,D,E,F,G,H,I,J,K)           typedef struct _Tuple_11(A,B,C,D,E,F,G,H,I,J,K)           {A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10;} Tag
#define _Tuple_Type_Taged_12(Tag,A,B,C,D,E,F,G,H,I,J,K,L)         typedef struct _Tuple_12(A,B,C,D,E,F,G,H,I,J,K,L)         {A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10; L _11;} Tag
#define _Tuple_Type_Taged_13(Tag,A,B,C,D,E,F,G,H,I,J,K,L,M)       typedef struct _Tuple_13(A,B,C,D,E,F,G,H,I,J,K,L,M)       {A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10; L _11; M _12;} Tag
#define _Tuple_Type_Taged_14(Tag,A,B,C,D,E,F,G,H,I,J,K,L,M,N)     typedef struct _Tuple_14(A,B,C,D,E,F,G,H,I,J,K,L,M,N)     {A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10; L _11; M _12; N _13;} Tag
#define _Tuple_Type_Taged_15(Tag,A,B,C,D,E,F,G,H,I,J,K,L,M,N,O)   typedef struct _Tuple_15(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O)   {A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10; L _11; M _12; N _13; O _14;} Tag
#define _Tuple_Type_Taged_16(Tag,A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P) typedef struct _Tuple_16(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P) {A _0; B _1; C _2; D _3; E _4; F _5; G _6; H _7; I _8; J _9; K _10; L _11; M _12; N _13; O _14; P _15;} Tag

#define _Tuple_Type_2(A,B)                              _Tuple_Type_Taged_2(_Tuple_2(A,B),A,B)
#define _Tuple_Type_3(A,B,C)                            _Tuple_Type_Taged_3(_Tuple_3(A,B,C),A,B,C)
#define _Tuple_Type_4(A,B,C,D)                          _Tuple_Type_Taged_4(_Tuple_4(A,B,C,D),A,B,C,D)
#define _Tuple_Type_5(A,B,C,D,E)                        _Tuple_Type_Taged_5(_Tuple_5(A,B,C,D,E),A,B,C,D,E)
#define _Tuple_Type_6(A,B,C,D,E,F)                      _Tuple_Type_Taged_6(_Tuple_6(A,B,C,D,E,F),A,B,C,D,E,F)
#define _Tuple_Type_7(A,B,C,D,E,F,G)                    _Tuple_Type_Taged_7(_Tuple_7(A,B,C,D,E,F,G),A,B,C,D,E,F,G)
#define _Tuple_Type_8(A,B,C,D,E,F,G,H)                  _Tuple_Type_Taged_8(_Tuple_8(A,B,C,D,E,F,G,H),A,B,C,D,E,F,G,H)
#define _Tuple_Type_9(A,B,C,D,E,F,G,H,I)                _Tuple_Type_Taged_9(_Tuple_9(A,B,C,D,E,F,G,H,I),A,B,C,D,E,F,G,H,I)
#define _Tuple_Type_10(A,B,C,D,E,F,G,H,I,J)             _Tuple_Type_Taged_10(_Tuple_10(A,B,C,D,E,F,G,H,I,J),A,B,C,D,E,F,G,H,I,J)
#define _Tuple_Type_11(A,B,C,D,E,F,G,H,I,J,K)           _Tuple_Type_Taged_11(_Tuple_11(A,B,C,D,E,F,G,H,I,J,K),A,B,C,D,E,F,G,H,I,J,K)
#define _Tuple_Type_12(A,B,C,D,E,F,G,H,I,J,K,L)         _Tuple_Type_Taged_12(_Tuple_12(A,B,C,D,E,F,G,H,I,J,K,L),A,B,C,D,E,F,G,H,I,J,K,L)
#define _Tuple_Type_13(A,B,C,D,E,F,G,H,I,J,K,L,M)       _Tuple_Type_Taged_13(_Tuple_13(A,B,C,D,E,F,G,H,I,J,K,L,M),A,B,C,D,E,F,G,H,I,J,K,L,M)
#define _Tuple_Type_14(A,B,C,D,E,F,G,H,I,J,K,L,M,N)     _Tuple_Type_Taged_14(_Tuple_14(A,B,C,D,E,F,G,H,I,J,K,L,M,N),A,B,C,D,E,F,G,H,I,J,K,L,M,N)
#define _Tuple_Type_15(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O)   _Tuple_Type_Taged_15(_Tuple_15(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O),A,B,C,D,E,F,G,H,I,J,K,L,M,N,O)
#define _Tuple_Type_16(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P) _Tuple_Type_Taged_16(_Tuple_16(A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P),A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P)

#define _tuple_unpack_2(t, a, b)                                               a = (t)._0; b = (t)._1;
#define _tuple_unpack_3(t, a, b, c)                                            _tuple_unpack_2(t, a, b) c = (t)._2;
#define _tuple_unpack_4(t, a, b, c, d)                                         _tuple_unpack_3(t, a, b, c) d = (t)._3;
#define _tuple_unpack_5(t, a, b, c, d, e)                                      _tuple_unpack_4(t, a, b, c, d) e = (t)._4;
#define _tuple_unpack_6(t, a, b, c, d, e, f)                                   _tuple_unpack_5(t, a, b, c, d, e) f = (t)._5;
#define _tuple_unpack_7(t, a, b, c, d, e, f, g)                                _tuple_unpack_6(t, a, b, c, d, e, f) g = (t)._6;
#define _tuple_unpack_8(t, a, b, c, d, e, f, g, h)                             _tuple_unpack_7(t, a, b, c, d, e, f, g) h = (t)._7;
#define _tuple_unpack_9(t, a, b, c, d, e, f, g, h, i)                          _tuple_unpack_8(t, a, b, c, d, e, f, g, h) i = (t)._8;
#define _tuple_unpack_10(t, a, b, c, d, e, f, g, h, i, j)                      _tuple_unpack_9(t, a, b, c, d, e, f, g, h, i) j = (t)._9;
#define _tuple_unpack_11(t, a, b, c, d, e, f, g, h, i, j, k)                   _tuple_unpack_10(t, a, b, c, d, e, f, g, h, i, j) k = (t)._10;
#define _tuple_unpack_12(t, a, b, c, d, e, f, g, h, i, j, k, l)                _tuple_unpack_11(t, a, b, c, d, e, f, g, h, i, j, k) l = (t)._11;
#define _tuple_unpack_13(t, a, b, c, d, e, f, g, h, i, j, k, l, m)             _tuple_unpack_12(t, a, b, c, d, e, f, g, h, i, j, k, l) m = (t)._12;
#define _tuple_unpack_14(t, a, b, c, d, e, f, g, h, i, j, k, l, m, n)          _tuple_unpack_13(t, a, b, c, d, e, f, g, h, i, j, k, l, m) n = (t)._13;
#define _tuple_unpack_15(t, a, b, c, d, e, f, g, h, i, j, k, l, m, n, o)       _tuple_unpack_14(t, a, b, c, d, e, f, g, h, i, j, k, l, m, n) o = (t)._14;
#define _tuple_unpack_16(t, a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p)    _tuple_unpack_15(t, a, b, c, d, e, f, g, h, i, j, k, l, m, n, o) p = (t)._15;

#define _Tuple_N_Cat(...) _ABRA_CAT(_Tuple_,VA_NARGS(__VA_ARGS__))
#define _Tuple_Type_N_Cat(...) _ABRA_CAT(_Tuple_Type_,VA_NARGS(__VA_ARGS__))

#define _Tuple_Fields_Half_N_Args(n) (n/2)
#define _Tuple_Fields_N_Cat(...) _ABRA_CAT(_Tuple_Fields_,VA_NARGS(__VA_ARGS__))
#define _Tuple_Type_Taged_N_Cat(...) _ABRA_CAT(Tuple_Type_Taged_,VA_NARGS(__VA_ARGS__))

/**
 * @def Tuple_Type_Taged
 * @brief Declares a tagged tuple type `Tag` with named fields _0.._N from the given type/name pairs.
 * @param Tag Name of the generated union type.
 * @param ... Pairs of (type, name) for each field.
 * @note Supports up to 16 elements.
 */
#define Tuple_Type_Taged(Tag, ...) typedef union Tag { _Tuple_Fields_N_Cat(__VA_ARGS__)(__VA_ARGS__) } Tag

/**
 * @def Tuple_Type
 * @brief Declares an anonymous/inline tuple type from the given type/name pairs.
 * @param ... Pairs of (type, name) for each field.
 * @return The generated union type name.
 * @note Supports up to 16 elements.
 */
#define Tuple_Type(...) _Tuple_Type_N_Cat(__VA_ARGS__)(__VA_ARGS__)
/**
 * @def Tuple
 * @brief Builds a tuple value of type T from the given initializers.
 * @param ... Initializers for each field.
 * @return Tuple value with fields _0.._N set.
 */
#define Tuple(...)      _Tuple_N_Cat(__VA_ARGS__)(__VA_ARGS__)

/**
 * @def tuple_unpack
 * @brief Unpacks tuple e (of type T) into the given variables.
 * @param T Tuple type.
 * @param e Tuple expression.
 * @param ... Variables to unpack into (must match tuple arity).
 * @note Uses do-while(0) block for statement context.
 */
#define tuple_unpack(T, e, ...) do { \
    T _tuple_tmp = (e); \
    _ABRA_CAT(_tuple_unpack_, VA_NARGS(__VA_ARGS__))(_tuple_tmp, __VA_ARGS__) \
} while (0)

/**
 * @def tuple_make
 * @brief Makes a tuple value of type T from the given initializers: ((T){ __VA_ARGS__ }).
 * @param T Tuple type.
 * @param ... Initializers for each field.
 * @return Tuple value of type T.
 */
#define tuple_make(T, ...) ((T){ __VA_ARGS__ })
/**
 * @def tuple_get
 * @brief Evaluates to t._N (field N of tuple t).
 * @param t Tuple expression.
 * @param N Field index (0-based).
 * @return Reference to field N.
 */
#define tuple_get(t,N) _ABRA_CAT(_ABRA_CAT((t),._),N)

Tuple_Type(usize, i8);
Tuple_Type(usize, i16);
Tuple_Type(usize, i32);
Tuple_Type(usize, i64);
Tuple_Type(usize, u8);
Tuple_Type(usize, u16);
Tuple_Type(usize, u32);
Tuple_Type(usize, u64);
Tuple_Type(usize, f32);
Tuple_Type(usize, f64);
Tuple_Type(usize, usize);
Tuple_Type(usize, isize);
Tuple_Type(usize, cstr);
Tuple_Type(usize, path_t);

Vec_Type(Tuple(usize, i8));
Vec_Type(Tuple(usize, i16));
Vec_Type(Tuple(usize, i32));
Vec_Type(Tuple(usize, i64));
Vec_Type(Tuple(usize, u8));
Vec_Type(Tuple(usize, u16));
Vec_Type(Tuple(usize, u32));
Vec_Type(Tuple(usize, u64));
Vec_Type(Tuple(usize, f32));
Vec_Type(Tuple(usize, f64));
Vec_Type(Tuple(usize, usize));
Vec_Type(Tuple(usize, isize));
Vec_Type(Tuple(usize, cstr));
Vec_Type(Tuple(usize, path_t));

#define _dbg_tfield(e, idx) do {                   \
    printf("_" #idx " = ");                        \
    dbg_val((e)._##idx);                           \
} while (0)

#define  dbg_tuple_1(e) do { _dbg_tfield(e, 0); } while (0)
#define  dbg_tuple_2(e) do { dbg_tuple_1(e);  printf(", "); _dbg_tfield(e, 1);  } while (0)
#define  dbg_tuple_3(e) do { dbg_tuple_2(e);  printf(", "); _dbg_tfield(e, 2);  } while (0)
#define  dbg_tuple_4(e) do { dbg_tuple_3(e);  printf(", "); _dbg_tfield(e, 3);  } while (0)
#define  dbg_tuple_5(e) do { dbg_tuple_4(e);  printf(", "); _dbg_tfield(e, 4);  } while (0)
#define  dbg_tuple_6(e) do { dbg_tuple_5(e);  printf(", "); _dbg_tfield(e, 5);  } while (0)
#define  dbg_tuple_7(e) do { dbg_tuple_6(e);  printf(", "); _dbg_tfield(e, 6);  } while (0)
#define  dbg_tuple_8(e) do { dbg_tuple_7(e);  printf(", "); _dbg_tfield(e, 7);  } while (0)
#define  dbg_tuple_9(e) do { dbg_tuple_8(e);  printf(", "); _dbg_tfield(e, 8);  } while (0)
#define dbg_tuple_10(e) do { dbg_tuple_9(e);  printf(", "); _dbg_tfield(e, 9);  } while (0)
#define dbg_tuple_11(e) do { dbg_tuple_10(e); printf(", "); _dbg_tfield(e, 10); } while (0)
#define dbg_tuple_12(e) do { dbg_tuple_11(e); printf(", "); _dbg_tfield(e, 11); } while (0)
#define dbg_tuple_13(e) do { dbg_tuple_12(e); printf(", "); _dbg_tfield(e, 12); } while (0)
#define dbg_tuple_14(e) do { dbg_tuple_13(e); printf(", "); _dbg_tfield(e, 13); } while (0)
#define dbg_tuple_15(e) do { dbg_tuple_14(e); printf(", "); _dbg_tfield(e, 14); } while (0)
#define dbg_tuple_16(e) do { dbg_tuple_15(e); printf(", "); _dbg_tfield(e, 15); } while (0)

/**
 * @def dbg_tuple
 * @brief Prints tuple e (of arity N) with file:line and the expression text.
 * @param e Tuple expression.
 * @param N Arity (number of fields, 1-16).
 * @note Output format: "file:line expr = (field0, field1, ...)".
 */
#define dbg_tuple(e, N) do {                                   \
    printf("%s:%d %s = (", __FILE__, __LINE__, #e);            \
    _ABRA_CAT(dbg_tuple_, N)(e);                               \
    printf(")\n");                                             \
} while (0)


// dst receives Tuple(usize, T)
// If dst == src the operation is illegal (different element type)
/**
 * @def vec_enumerate
 * @brief Produces an Enumerator(T): a Vec of (index, value) pairs from src.
 * @param dst Pointer to destination vector (must be Vec(Tuple(usize, T))).
 * @param src Pointer to source vector (Vec(T)).
 * @param T Element type of src.
 * @note dst and src must not be the same vector (different element types).
 * @warning Asserts if dst == src.
 */
#define vec_enumerate(dst, src, T)                                             \
    do {                                                                       \
        RUNTIME_ASSERT_EXPR((const void *)(dst) != (const void *)(src));       \
        usize _n = (src)->count;                                               \
        vec_reserve((dst), (dst)->count + _n);                                 \
        for (usize _i = 0; _i < _n; _i++) {                                    \
            (dst)->items[(dst)->count++] =                                     \
                tuple_make(Tuple(usize, T), _i, (src)->items[_i]);             \
        }                                                                      \
    } while (0)

// dst receives Tuple(A, B)
/**
 * @def vec_zip
 * @brief Produces a Zip(A, B): a Vec of (a_item, b_item) pairs, truncated to the shorter input.
 * @param dst Pointer to destination vector (must be Vec(Tuple(A, B))).
 * @param a Pointer to first source vector (Vec(A)).
 * @param b Pointer to second source vector (Vec(B)).
 * @param A Element type of a.
 * @param B Element type of b.
 * @note dst must not alias a or b.
 * @warning Asserts if dst aliases a or b.
 */
#define vec_zip(dst, a, b, A, B)                                               \
    do {                                                                       \
        RUNTIME_ASSERT_EXPR((const void *)(dst) != (const void *)(a));         \
        RUNTIME_ASSERT_EXPR((const void *)(dst) != (const void *)(b));         \
        usize _n = (a)->count < (b)->count ? (a)->count : (b)->count;          \
        vec_reserve((dst), (dst)->count + _n);                                 \
        for (usize _i = 0; _i < _n; _i++) {                                    \
            (dst)->items[(dst)->count++] =                                     \
                tuple_make(Tuple(A, B), (a)->items[_i], (b)->items[_i]);       \
        }                                                                      \
    } while (0)

/**
 * @def vec_enumerate_with
 * @brief Expression-style vec_enumerate: iterates src with index `idx`, element pointer `it`, appends `expr` to dst.
 * @param dst Pointer to destination vector.
 * @param src Pointer to source vector.
 * @param T Element type of src.
 * @param idx Index variable name (usize).
 * @param it Element pointer variable name (T*).
 * @param expr Expression yielding Tuple(usize, T) (can use idx and *it).
 * @note dst and src must not be the same vector.
 */
#define vec_enumerate_with(dst, src, T, idx, it, expr)                         \
    do {                                                                       \
        RUNTIME_ASSERT_EXPR((const void *)(dst) != (const void *)(src));       \
        usize _n = (src)->count;                                               \
        vec_reserve((dst), (dst)->count + _n);                                 \
        for (usize idx = 0; idx < _n; idx++) {                                 \
            T *it = &(src)->items[idx];                                        \
            (dst)->items[(dst)->count++] = (expr);                             \
        }                                                                      \
    } while (0)

/**
 * @def vec_zip_with
 * @brief Expression-style vec_zip: iterates a and b in lockstep, appending `expr` to dst.
 * @param dst Pointer to destination vector.
 * @param a Pointer to first source vector.
 * @param b Pointer to second source vector.
 * @param A Element type of a.
 * @param B Element type of b.
 * @param it_a Iterator variable for a (A*).
 * @param it_b Iterator variable for b (B*).
 * @param expr Expression yielding Tuple(A, B) (can use *it_a, *it_b).
 * @note dst must not alias a or b.
 */
#define vec_zip_with(dst, a, b, A, B, it_a, it_b, expr)                        \
    do {                                                                       \
        RUNTIME_ASSERT_EXPR((const void *)(dst) != (const void *)(a));         \
        RUNTIME_ASSERT_EXPR((const void *)(dst) != (const void *)(b));         \
        usize _n = (a)->count < (b)->count ? (a)->count : (b)->count;          \
        vec_reserve((dst), (dst)->count + _n);                                 \
        for (usize _i = 0; _i < _n; _i++) {                                    \
            A *it_a = &(a)->items[_i];                                         \
            B *it_b = &(b)->items[_i];                                         \
            (dst)->items[(dst)->count++] = (expr);                             \
        }                                                                      \
    } while (0)

// src is Vec(Tuple(A, B))
// Appends the first components to dst_a and the second components to dst_b
/**
 * @def vec_unzip
 * @brief Splits a Vec(Tuple(A, B)) into two vectors dst_a (first components) and dst_b (second components).
 * @param dst_a Pointer to destination vector for first components (Vec(A)).
 * @param dst_b Pointer to destination vector for second components (Vec(B)).
 * @param src Pointer to source vector (Vec(Tuple(A, B))).
 * @param A Type of first component.
 * @param B Type of second component.
 * @note dst_a and dst_b must not alias src.
 */
#define vec_unzip(dst_a, dst_b, src, A, B)                                     \
    do {                                                                       \
        RUNTIME_ASSERT_EXPR((const void *)(dst_a) != (const void *)(src));     \
        RUNTIME_ASSERT_EXPR((const void *)(dst_b) != (const void *)(src));     \
        usize _n = (src)->count;                                               \
        vec_reserve((dst_a), (dst_a)->count + _n);                             \
        vec_reserve((dst_b), (dst_b)->count + _n);                             \
        for (usize _i = 0; _i < _n; _i++) {                                    \
            (dst_a)->items[(dst_a)->count++] = (src)->items[_i]._0;            \
            (dst_b)->items[(dst_b)->count++] = (src)->items[_i]._1;            \
        }                                                                      \
    } while (0)

/**
 * @def Enumerator
 * @brief Convenience alias: Enumerator(T) == Vec(Tuple(usize, T)).
 * @param T Element type.
 * @return Type name for vector of (index, value) pairs.
 */
#define Enumerator(T) Vec(Tuple(usize,_ABRA_EXPAND(T)))
/**
 * @def Zip
 * @brief Convenience alias: Zip(T, U) == Vec(Tuple(T, U)).
 * @param T First element type.
 * @param U Second element type.
 * @return Type name for vector of pairs.
 */
#define Zip(T,U) Vec(Tuple(_ABRA_EXPAND(T),_ABRA_EXPAND(U)))

// Itera sobre um Zip(T, U) / Vec(Tuple(T, U))
// Uso:
//   vec_pair_foreach(T, U, a, b, zip) {
//      *a e *b são os componentes do par atual
//   }
/**
 * @def zip_foreach
 * @brief Iterates over a Zip(T, U) / Vec(Tuple(T, U)); exposes a_it (*T) and b_it (*U) per pair.
 * @param T First element type.
 * @param U Second element type.
 * @param ptr_to_zip Pointer to zip vector.
 * @param a_it Variable name for first component pointer (T*).
 * @param b_it Variable name for second component pointer (U*).
 * @note Uses nested for loops; a_it and b_it are pointers to current pair elements.
 */
#define zip_foreach(T, U, ptr_to_zip, a_it, b_it)                                     \
    for (Tuple(T, U) *_pair_it = (ptr_to_zip)->items,                                 \
         *_pair_end = (ptr_to_zip)->items + (ptr_to_zip)->count;                             \
         _pair_it < _pair_end;                                                 \
         _pair_it++)                                                           \
        for (T *a_it = &_pair_it->_0; a_it; a_it = NULL)                       \
            for (U *b_it = &_pair_it->_1; b_it; b_it = NULL)

// Itera sobre um Enumerator(T) / Vec(Tuple(usize, T))
// Uso:
//   enumerator_foreach(T, idx, val, enum_vec) {
//       *idx é o índice (usize) e *val é o elemento (T)
//   }
/**
 * @def enumerator_foreach
 * @brief Iterates over an Enumerator(T); exposes idx_it (*usize) and val_it (*T) per entry.
 * @param T Element type.
 * @param ptr_to_enumerator Pointer to enumerator vector.
 * @param idx_it Variable name for index pointer (usize*).
 * @param val_it Variable name for value pointer (T*).
 * @note Wrapper around zip_foreach.
 */
#define enumerator_foreach(T, ptr_to_enumerator, idx_it, val_it)                        \
    zip_foreach(usize, _ABRA_EXPAND(T), ptr_to_enumerator, idx_it, val_it)

//? TUPLE UTILS

//! DBG UTILS

#define _DBG_STR2(x) #x
#define _DBG_STR(x)  _DBG_STR2(x)
/**
 * @def _DBG_LOC
 * @brief Stringifies the debugged expression with file:line: "__FILE__:LINE expr".
 * @param x Expression to debug.
 * @return String literal with file:line and expression text.
 */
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

// values

#define _DBG_VALUES(tag, T, fmt, CAST) \
    static inline void dbg_##tag##_val_impl(const char *name, T v) { \
        printf(fmt ,(CAST)v);}
_DBG_TYPES(_DBG_VALUES)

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

static inline void dbg_bool_val_impl(const char *name, bool v) {
    printf("%s", v ? "true" : "false");
}

static inline void dbg_char_impl(const char *name, char v) {
    printf("%s = '%c' (%d)\n", name, v, (int)v);
}

static inline void dbg_char_val_impl(const char *name, char v) {
    printf("'%c'(%d)", v, (int)v);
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

static inline void dbg_cstr_val_impl(const char *name, const char *v) {
    if (v == NULL){
        printf("(null)");
    } else {
        dbg_print_escaped(v);
    }
}

static inline void dbg_ptr_impl(const char *name, const void *v) {
    printf("%s = %p\n", name, v);
}

static inline void dbg_ptr_val_impl(const char *name, const void *v) {
    printf("%p", v);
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

/**
 * @def dbg
 * @brief Prints expression x with file:line location and value, type-dispatched via _Generic.
 * @param x Expression to print (any supported type).
 * @note Supported types: all standard integers, floats, bool, cstr, and Vec(T) for default types.
 * @note Falls back to pointer printing for unknown types.
 */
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

/**
 * @def dbg_val
 * @brief Prints value of expression x (value only, no name), type-dispatched via _Generic.
 * @param x Expression to print.
 * @note Used internally by dbg_tuple and dbg_arr.
 */
#define dbg_val(x) _Generic((x), \
    bool              : dbg_bool_val_impl,    \
    signed char       : dbg_schar_val_impl,         \
    unsigned char     : dbg_uchar_val_impl,         \
    short             : dbg_short_val_impl,   \
    unsigned short    : dbg_ushort_val_impl,  \
    int               : dbg_int_val_impl,     \
    unsigned int      : dbg_uint_val_impl,    \
    long              : dbg_long_val_impl,    \
    unsigned long     : dbg_ulong_val_impl,   \
    long long         : dbg_llong_val_impl,   \
    unsigned long long: dbg_ullong_val_impl,  \
    float             : dbg_f32_val_impl,     \
    double            : dbg_f64_val_impl,     \
    long double       : dbg_ldouble_val_impl, \
    char *            : dbg_cstr_val_impl,    \
    const char *      : dbg_cstr_val_impl,    \
    _DEFAULT_SUPPORTED_TYPES(DBG_GENERIC_VEC_REGISTER) \
    default           : dbg_ptr_val_impl)(NULL, (x))

/**
 * @def dbg_arr_named
 * @brief Prints array p of length n with the given label, type-dispatched on element type.
 * @param label Label string (usually from _DBG_LOC).
 * @param p Pointer to array.
 * @param n Number of elements.
 * @note Supported element types: all standard integers, floats, bool, char, cstr.
 */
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

/**
 * @def dbg_arr_n
 * @brief Prints array p of length n using its source location as the label.
 * @param p Pointer to array.
 * @param n Number of elements.
 * @note Label generated by _DBG_LOC(p).
 */
#define dbg_arr_n(p, n)  dbg_arr_named(_DBG_LOC(p), (p), (n))
/**
 * @def dbg_arr
 * @brief Prints array a using its source location as the label.
 * @param a Array expression (computes length via sizeof).
 * @note Length computed as sizeof(a)/sizeof(a[0]).
 */
#define dbg_arr(a)       dbg_arr_named(_DBG_LOC(a), (a), sizeof(a)/sizeof((a)[0]))

/**
 * @def dbg_vec
 * @brief Prints vector v using its source location as the label.
 * @param v Vector struct (uses v.items and v.count).
 * @note Label generated by _DBG_LOC(v).
 */
#define dbg_vec(v)       dbg_arr_named(_DBG_LOC(v), (v).items, (v).count)

//Special Vector Debugging Macros for convenience

/**
 * @def DBG_VEC_T_IMPL
 * @brief Registers a dbg_vec_##T##_impl printer for a supported type T.
 * @param T Element type.
 * @note Used internally to generate vector printers for all default types.
 */
#define DBG_VEC_T_IMPL(T) \
    static inline void dbg_vec_##T##_impl(const char *name, const Vec(T) v) { \
        dbg_arr_named(name, v.items, v.count); \
    };

_DEFAULT_SUPPORTED_TYPES(DBG_VEC_T_IMPL)

//? DBG UTILS


#endif // ABRA_UTILS_H