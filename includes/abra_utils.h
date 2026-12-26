/*
AUTHORS      : Ataniel Segundo, Omar Khayyam Ravenhurst
Last Updated : 25/12/2026
Version      : 4.1.0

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
    * 2.5.0
        - HASHMAP ADDED: Hashmap_Type / Hashmap_Type_With generators and
          hashmap_new, _insert, _get, _get_entry, _contains, _remove, _reserve,
          _len, _clear, _free, _foreach
    * 3.0.0
        - API CHANGED:
            option_map(opt, fn, U) -> option_map(opt, U, fn)
    * 4.0.0
        - API CHANGED:
            vec_foreach(T, it, vec) -> vec_foreach(T, vec, it)
        - FEATURE ADDED
            vec_enumerate_foreach(T, vec, idx, it)
            vec_zip_foreach(A, B, vec_a, vec_b, a_it, b_it)
    * 4.1.0
        - FEATURE ADDED
            String_from_fmt(fmt, ...)
        - ABSTRACTION RESULT ADDED
            Result(T,E) , Result_Type(T, E)
            Ok(T, E, v) , Err(T, E, e)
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

#define _DEFAULT_SCALAR_TYPES(X) \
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
    X(cstr)              

/// Every default type; path_t is an array so it is special-cased where values are copied.
#define _DEFAULT_SUPPORTED_TYPES(X) _DEFAULT_SCALAR_TYPES(X) X(path_t)
             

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

/**
 * @def Define_Type
 * @brief AbraBell explicit static dispatch for header types
 * @param Type, Constructor Vargs
 */

#define Define_Type(T,...) _ABRA_CAT(T,_Type)(__VA_ARGS__)

/**
 * @def Create an Taged Variant of Object/Functor Name
 * @param Obj Object/Functor
 * @note returns Obj##_Taged
 */
#define Taged(Obj) _ABRA_CAT(Obj,_Taged) 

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

static inline void *_abra_panic_impl(const char *file, int line, const char *msg, ...){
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
 * @def vec_len
 * @brief Get the lenght of the vector.
 * @param vec Pointer to the vector struct.
 * @return usize with the vector lenght.
 */
#define vec_len(vec) ((vec)->count)

// SLICES ARE VIEW ONLY, SO 0 CAPACITY
#define vec_slice(T,vec,start,end) (RUNTIME_ASSERT((start >= 0) && (start < (vec)->count)), (T){.count = ((end) - (start)), .capacity = 0, .items = (vec)->items + (start)})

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

#define vec_extend(dst_vec,src_vec)                    \
    do {                                               \
        if ((src_vec)->count != 0){                    \
            vec_reserve((dst_vec), (dst_vec)->count + (src_vec)->count);  \
            memcpy((dst_vec)->items + (dst_vec)->count, (src_vec)->items, (src_vec)->count * sizeof(*(dst_vec)->items)); \
            (dst_vec)->count += (src_vec)->count;                                                                  \
        } \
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

#define vec_extend_n(dst_vec,src_vec, n) vec_append_n(dst_vec,(src_vec)->items,n)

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
 * @def Vec_Taged_Type
 * @brief Declares a Vec(T) union type with an custom item field name
 * @param Tag of Vec, T Element type.
 */
#define Vec_Taged_Type(Tag, T) \
    typedef struct { usize count; usize capacity; T *items; } Tag

/**
 * @def Vec
 * @brief Shorthand for Vec_Type(T) generated type name: Vec(T) expands to Vec_##T.
 * @param T Element type.
 * @return The generated type name (Vec_##T).
 */
#define Vec(T) _ABRA_CAT(Vec_, T)
//TODO: Review this for improvments in the futures
#define Slice(T) Vec(T)

// /**
//  * @def vec_new
//  * @brief Declares a struct type vec_##var and a zero-initialized instance named var of element type T.
//  * @param var Variable name (used to generate unique struct type name).
//  * @param T Element type.
//  * @note Creates a struct type vec_##var and an instance var = {0}.
//  */
// #define vec_new(var,T) \
//     struct vec_##var { usize count; usize capacity; T *items; }; \
//     struct vec_##var var = {0}

/**
 * @def vec_foreach
 * @brief Iterates over a Vec(T): for (T* it = ...; it < ...; it++).
 * @param T Element type.
 * @param it Iterator variable name (pointer to T).
 * @param vec Vector expression.
 * @note it is a T* pointing to the current element.
 */
#define vec_foreach(T, vec, it) for (T* it = (vec)->items; it < (vec)->items + (vec)->count; it++)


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
#define vec_map_ptr(dst, src, fn)                                             \
    do {                                                                      \
        usize _mn   = (src)->count;                                           \
        bool  _same = (const void *)(dst) == (const void *)(src);             \
        if (!_same) vec_reserve((dst), (dst)->count + _mn);                   \
        for (usize _mi = 0; _mi < _mn; _mi++) {                               \
            if (_same) (dst)->items[_mi] = fn(&(src)->items[_mi]);            \
            else       (dst)->items[(dst)->count++] = fn(&(src)->items[_mi]); \
        }                                                                     \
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

/**
 * @def vec_apply
 * @brief Apply fn to vec elements by value.
 * @param vec Pointer to vector .
 * @param fn Function taking a T; its return value, if any, is ignored.
 */
#define vec_apply(vec, fn)                                  \
    do {                                                    \
        for (usize _ai = 0; _ai < (vec)->count; _ai++)      \
            fn((vec)->items[_ai]);                          \
    } while (0)

/**
 * @def vec_apply_ptr
 * @brief Apply fn to vec elements by pointer.
 * @param vec Pointer to vector .
 * @param fn Function taking a T*; its return value, if any, is ignored.
 */
#define vec_apply_ptr(vec, fn)                              \
    do {                                                    \
        for (usize _ai = 0; _ai < (vec)->count; _ai++)      \
            fn(&(vec)->items[_ai]);                         \
    } while (0)

/**
 * @def vec_apply_with
 * @brief Runs a statement once per element of vec.
 * @param vec Pointer to the vector struct.
 * @param T Element type of vec.
 * @param it Iterator variable name (T*).
 * @param stmt Statement/expression executed for each element; can use `it` and `*it`.
 * @note Counterpart of vec_map_with for operations that do not produce a result.
 * @note For multiple statements, wrap them in braces: `{ a; b; }`.
 * @note A top-level comma in `stmt` is split by the preprocessor into extra macro arguments; wrap such expressions in parentheses.
 * @warning Do not append to or free vec inside `stmt`: reallocation invalidates `it` and changes `count` during iteration.
 * @warning `break` and `continue` act on the internal loop; `continue` skips to the next element, `break` ends the iteration early.
 */
#define vec_apply_with(vec, T, it, stmt)                    \
    do {                                                    \
        for (usize _ai = 0; _ai < (vec)->count; _ai++) {    \
            T *it = &(vec)->items[_ai];                     \
            stmt;                                           \
        }                                                   \
    } while (0)

// A Bunch Of Useful Vector Types

/**
 * @def Vec_Type_For_Defaults
 * @brief Registers Vec_Type(tag) for a single supported type tag.
 * @param tag Type tag from _DEFAULT_SUPPORTED_TYPES.
 * @note Used internally to generate Vec types for all default types.
 */
#define Vec_Type_For_Defaults(tag) Vec_Type(tag);


//! STRING UTILS

/**
 * @struct String
 * @brief Dynamic string type backed by Vec(char).
 * @note Uses Vec(char) internally for storage management.
 *       Additional fields can be added in the future without breaking ABI.
 */
Vec_Type(char); ///< Vec(char) must exist before String uses it

typedef struct {
    Vec(char) vec;  ///< Internal vector storage
} String;

Vec_Type(String); ///< needed by String_split_impl

/**
 * @def String_new(var)
 * @brief Declares and zero-initializes a String variable.
 * @param var Variable name.
 * @note Initializes the internal Vec(char) to zero.
 */
#define String_new(var) String var = {0}

/**
 * @def String_len(s)
 * @brief Returns the length of the String (number of characters).
 * @param s Pointer to String.
 * @return Length as usize.
 */
#define String_len(s) ((s)->vec.count)

/**
 * @def String_free(s)
 * @brief Frees the String's storage and resets to zero.
 * @param s Pointer to String.
 */
#define String_free(s) do { vec_free(&(s)->vec); (s)->vec = (Vec(char)){0}; } while (0)

/**
 * @def String_from_cstr(cstr)
 * @brief Creates a String from a null-terminated C string.
 * @param cstr Null-terminated C string (must not be NULL).
 * @return String containing a copy of the C string (without the null terminator).
 * @note The returned String owns its memory and must be freed with String_free().
 * @warning Does not copy the null terminator; length equals strlen(cstr).
 */
#define String_from_cstr(cstr) String_from_cstr_impl(cstr)

/**
 * @brief Internal implementation of String_from_cstr.
 * @param cstr Null-terminated C string.
 * @return String copy of the input.
 */
static inline String String_from_cstr_impl(const char *cstr){
    String s = {0};
    if (cstr == NULL) return s;
    usize len = strlen(cstr);
    vec_reserve(&s.vec, len);
    memcpy(s.vec.items, cstr, len);
    s.vec.count = len;
    return s;
}

static inline String String_from_fmt_impl(const char *fmt, ...){
    String s = {0};
    va_list ap;

    // (vsnprintf with NULL returns length needed)
    va_start(ap, fmt);
        usize len = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (len == 0) 
        return s;

    // +1 for the '\0' usage in String_as_cstr
    vec_reserve(&s.vec, len + 1);          
    va_start(ap, fmt);
        vsnprintf(s.vec.items, len + 1, fmt, ap);
    va_end(ap);
    
    s.vec.count = len;
    return s;
}
#define String_from_fmt(fmt, ...) String_from_fmt_impl(fmt, ##__VA_ARGS__)

/**
 * @def String_push(s, ch)
 * @brief Appends a single character to the String.
 * @param s Pointer to String.
 * @param ch Character to append.
 * @note Grows the string geometrically if needed.
 */
#define String_push(s, ch) vec_append(&(s)->vec, ch)

/**
 * @def String_append(s, cstr)
 * @brief Appends a C string to the String.
 * @param s Pointer to String.
 * @param cstr Null-terminated C string to append.
 * @note Appends all characters except the null terminator.
 */
#define String_append(s, cstr) String_append_impl(s, cstr)

/**
 * @brief Internal implementation of String_append.
 * @param s Pointer to String.
 * @param cstr Null-terminated C string to append.
 */
static inline void String_append_impl(String *s, const char *cstr){
    if (cstr == NULL) return;
    usize len = strlen(cstr);
    if (len == 0) return;
    vec_reserve(&s->vec, s->vec.count + len);
    memcpy(s->vec.items + s->vec.count, cstr, len);
    s->vec.count += len;
}

#define String_concat(dst_s,src_s) String_concat_impl(dst_s, src_s)

static inline void String_concat_impl(String* dst_s, String* src_s){
    usize len = String_len(src_s);
    if (len == 0) return;
    vec_reserve(&dst_s->vec, dst_s->vec.count + len);
    memcpy(dst_s->vec.items + dst_s->vec.count, src_s->vec.items, len);
    dst_s->vec.count += len;
}

/**
 * @def String_append_char(s, ch, n)
 * @brief Appends a character repeated n times to the String.
 * @param s Pointer to String.
 * @param ch Character to repeat.
 * @param n Number of repetitions.
 */
#define String_append_char(s, ch, n) String_append_char_impl(s, ch, n)

/**
 * @brief Internal implementation of String_append_char.
 * @param s Pointer to String.
 * @param ch Character to repeat.
 * @param n Number of repetitions.
 */
static inline void String_append_char_impl(String *s, char ch, usize n){
    if (n == 0) return;
    vec_reserve(&s->vec, s->vec.count + n);
    for (usize i = 0; i < n; i++) {
        s->vec.items[s->vec.count++] = ch;
    }
}

/**
 * @def String_clear(s)
 * @brief Clears the String content (sets count to 0, keeps capacity).
 * @param s Pointer to String.
 * @note Does not free memory; use String_free() to release storage.
 */
#define String_clear(s) ((s)->vec.count = 0)

/**
 * @def String_capacity(s)
 * @brief Returns the current capacity of the String.
 * @param s Pointer to String.
 * @return Capacity as usize.
 */
#define String_capacity(s) ((s)->vec.capacity)

/**
 * @def String_as_cstr(s)
 * @brief Returns a null-terminated C string view of the String.
 * @param s Pointer to String.
 * @return Pointer to the internal buffer (null-terminated).
 * @note The String ensures there's space for a null terminator at s->vec.items[s->vec.count].
 *       The returned pointer is valid until the next mutating operation on the String.
 * @warning Modifying the String may reallocate and invalidate the pointer.
 */
#define String_as_cstr(s) String_cstr_impl(s)

/**
 * @brief Ensures null-termination and returns internal buffer.
 * @param s Pointer to String.
 * @return Pointer to internal buffer.
 */
static inline char *String_cstr_impl(String *s){
    if (s->vec.capacity > s->vec.count) {
        s->vec.items[s->vec.count] = '\0';
    } else {
        vec_reserve(&s->vec, s->vec.count + 1);
        s->vec.items[s->vec.count] = '\0';
    }
    return s->vec.items;
}

/**
 * @def String_clone(dst, src)
 * @brief Clones src into dst (deep copy).
 * @param dst Pointer to destination String (will be cleared first).
 * @param src Pointer to source String.
 * @note If dst == src, does nothing.
 */
#define String_clone(dst, src) String_clone_impl(dst, src)

/**
 * @brief Internal implementation of String_clone.
 * @param dst Destination String.
 * @param src Source String.
 */
static inline void String_clone_impl(String *dst, const String *src){
    if (dst == src) return;
    String_clear(dst);
    if (src->vec.count == 0) return;
    vec_reserve(&dst->vec, src->vec.count);
    memcpy(dst->vec.items, src->vec.items, src->vec.count);
    dst->vec.count = src->vec.count;
}

/**
 * @def String_equal(a, b)
 * @brief Compares two Strings for equality.
 * @param a Pointer to first String.
 * @param b Pointer to second String.
 * @return true if equal, false otherwise.
 */
#define String_equal(a, b) String_equal_impl(a, b)

/**
 * @brief Internal implementation of String_equal.
 * @param a First String.
 * @param b Second String.
 * @return true if equal, false otherwise.
 */
static inline bool String_equal_impl(const String *a, const String *b){
    if (a->vec.count != b->vec.count) return false;
    return memcmp(a->vec.items, b->vec.items, a->vec.count) == 0;
}

/**
 * @def String_starts_with(s, prefix)
 * @brief Checks if String starts with the given prefix.
 * @param s Pointer to String.
 * @param prefix Null-terminated C string prefix.
 * @return true if s starts with prefix, false otherwise.
 */
#define String_starts_with(s, prefix) String_starts_with_impl(s, prefix)

/**
 * @brief Internal implementation of String_starts_with.
 * @param s String.
 * @param prefix C string prefix.
 * @return true if s starts with prefix.
 */
static inline bool String_starts_with_impl(const String *s, const char *prefix){
    if (prefix == NULL) return false;
    usize plen = strlen(prefix);
    if (plen > s->vec.count) return false;
    return memcmp(s->vec.items, prefix, plen) == 0;
}

/**
 * @def String_ends_with(s, suffix)
 * @brief Checks if String ends with the given suffix.
 * @param s Pointer to String.
 * @param suffix Null-terminated C string suffix.
 * @return true if s ends with suffix, false otherwise.
 */
#define String_ends_with(s, suffix) String_ends_with_impl(s, suffix)

/**
 * @brief Internal implementation of String_ends_with.
 * @param s String.
 * @param suffix C string suffix.
 * @return true if s ends with suffix.
 */
static inline bool String_ends_with_impl(const String *s, const char *suffix){
    if (suffix == NULL) return false;
    usize slen = strlen(suffix);
    if (slen > s->vec.count) return false;
    return memcmp(s->vec.items + s->vec.count - slen, suffix, slen) == 0;
}

/**
 * @def String_find(s, substr)
 * @brief Finds the first occurrence of substr in s.
 * @param s Pointer to String.
 * @param substr Null-terminated C string to find.
 * @return Index of first occurrence, or (usize)-1 if not found.
 */
#define String_find(s, substr) String_find_impl(s, substr)

/**
 * @brief Internal implementation of String_find.
 * @param s String.
 * @param substr C string to find.
 * @return Index or (usize)-1.
 */
static inline usize String_find_impl(const String *s, const char *substr){
    if (substr == NULL) return (usize)-1;
    usize slen = strlen(substr);
    if (slen == 0) return 0;
    if (slen > s->vec.count) return (usize)-1;
    for (usize i = 0; i <= s->vec.count - slen; i++) {
        if (memcmp(s->vec.items + i, substr, slen) == 0) return i;
    }
    return (usize)-1;
}

/**
 * @def String_substring(dst, src, start, len)
 * @brief Extracts a substring from src into dst.
 * @param dst Destination String (cleared first).
 * @param src Source String.
 * @param start Start index (inclusive).
 * @param len Length of substring.
 * @note If start + len > src->count, extracts up to end.
 */
#define String_substring(dst, src, start, len) String_substring_impl(dst, src, start, len)

/**
 * @brief Internal implementation of String_substring.
 * @param dst Destination.
 * @param src Source.
 * @param start Start index.
 * @param len Length.
 */
static inline void String_substring_impl(String *dst, const String *src, usize start, usize len){
    String_clear(dst);
    if (start >= src->vec.count) return;
    usize max_len = src->vec.count - start;
    if (len > max_len) len = max_len;
    if (len == 0) return;
    vec_reserve(&dst->vec, len);
    memcpy(dst->vec.items, src->vec.items + start, len);
    dst->vec.count = len;
}

/**
 * @def String_split(s, delim, parts)
 * @brief Splits String s by delimiter delim, appending parts to parts vector.
 * @param s String to split.
 * @param delim Null-terminated delimiter string.
 * @param parts Pointer to Vec(String) to receive parts.
 * @note Empty parts are included. parts must be initialized.
 */
#define String_split(s, delim, parts) String_split_impl(s, delim, parts)

/**
 * @brief Internal implementation of String_split.
 * @param s String to split.
 * @param delim Delimiter cstring.
 * @param parts Vec(String) to receive parts.
 */
static inline void String_split_impl(const String *s, const char *delim, Vec(String) *parts){
    if (delim == NULL || delim[0] == '\0') return;
    usize dlen = strlen(delim);
    usize start = 0;
    while (start < s->vec.count) {
        usize found = (usize)-1;
        for (usize i = start; i <= s->vec.count - dlen; i++) {
            if (memcmp(s->vec.items + i, delim, dlen) == 0) {
                found = i;
                break;
            }
        }
        String part = {0};
        if (found == (usize)-1) {
            String_substring_impl(&part, s, start, s->vec.count - start);
            vec_append(parts, part);
            break;
        } else {
            String_substring_impl(&part, s, start, found - start);
            vec_append(parts, part);
            start = found + dlen;
        }
    }
}

/**
 * @def String_trim(s)
 * @brief Removes whitespace characters from both ends of the String (in-place).
 * @param s Pointer to String.
 * @note Whitespace includes space, tab, newline, carriage return, vertical tab, form feed.
 * @note Modifies the String in-place; no allocation occurs.
 */
#define String_trim(s) String_trim_impl(s)

/**
 * @brief Internal implementation of String_trim.
 * @param s Pointer to String.
 */
static inline void String_trim_impl(String *s){
    if (s->vec.count == 0) return;
    usize start = 0;
    usize end = s->vec.count;
    // Trim left
    while (start < end && (s->vec.items[start] == ' ' || s->vec.items[start] == '\t' ||
                           s->vec.items[start] == '\n' || s->vec.items[start] == '\r' ||
                           s->vec.items[start] == '\v' || s->vec.items[start] == '\f')) {
        start++;
    }
    // Trim right
    while (end > start && (s->vec.items[end - 1] == ' ' || s->vec.items[end - 1] == '\t' ||
                           s->vec.items[end - 1] == '\n' || s->vec.items[end - 1] == '\r' ||
                           s->vec.items[end - 1] == '\v' || s->vec.items[end - 1] == '\f')) {
        end--;
    }
    // Shift content if needed
    if (start > 0) {
        usize new_len = end - start;
        memmove(s->vec.items, s->vec.items + start, new_len);
        s->vec.count = new_len;
    } else {
        s->vec.count = end;
    }
}

//? STRING UTILS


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

_DEFAULT_SCALAR_TYPES(Option_Type)

/* path_t is char[256]: an array cannot be initialised from a pointer (MSVC C4047),
   so Option_path_t gets a hand-written constructor that copies the bytes. */
typedef struct { bool has_value; path_t value; } Option_path_t;
static inline Option_path_t Some_path_t(const char *v){
    Option_path_t o = {0};
    o.has_value = true;
    if (v) { strncpy(o.value, v, sizeof o.value - 1); }
    return o;
}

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
 * @param U Output element type.
 * @param fn Function taking T, returning U.
 * @return Option(U) with mapped value, or None(U) if opt was None.
 */
#define option_map(opt, U, fn) \
    ((opt).has_value ? Some(fn((opt).value)) : None(U))

//? OPTION UTILS

//! RESULT UTILS

#define Result(T, E) _ABRA_CAT(_ABRA_CAT(Result_, T), _ABRA_CAT(_, E))

#define Result_Type(T, E) \
      typedef struct { bool is_ok; union { T ok; E err; };} Result(T, E)

#define  Ok(T, E, v) ((Result(T,E)){ .is_ok = true , .ok  = (v) })
#define Err(T, E, e) ((Result(T,E)){ .is_ok = false, .err = (e) })

//? RESULT UTILS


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

#define _Tuple_Fields_N_Cat(...) _ABRA_CAT(_Tuple_Fields_,VA_NARGS(__VA_ARGS__))

#define Field(a,b) a,b

/**
 * @def Tuple_Taged_Type
 * @brief Declares a tagged tuple type `Tag` with named fields _0.._N from the given type/name pairs.
 * @param Tag Name of the generated union type.
 * @param ... Pairs of (type, name) for each field.
 * @note Supports up to 16 elements.
 */
#define Tuple_Taged_Type(Tag, ...) typedef union Tag { _Tuple_Fields_N_Cat(__VA_ARGS__)(__VA_ARGS__) } Tag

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
#define tuple_get(t,N) ((t)._ABRA_CAT(_,N))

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

// Manual registration for String type (not in _DEFAULT_SUPPORTED_TYPES)
// Vec_Type(String) is declared right after String.
Option_Type(String);
Tuple_Type(usize, String);
Vec_Type(Tuple(usize, String));

// Also register char which is needed for String internals
// Vec_Type(char) is declared before String.
// Option_char / Some_char are already defined manually in the Option section.
Tuple_Type(usize, char);
Vec_Type(Tuple(usize, char));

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
 * @def vec_pop
 * @brief Removes the last element from a vector and returns it wrapped in @c Some, or @c None if the vector is empty.
 * @param vec Pointer to the vector.
 * @param T Type of the element to pop.
 * @return The last element of the vector, or @c None if the vector is empty.
 * @note Behavior is undefined if @c vec is not a valid initialized vector or if @c vec->count is inconsistent with the actual storage.
 */
#define vec_pop(vec,T) ((vec)->count > 0 ? ((vec)->count = (vec)->count - 1, Some((vec)->items[(vec)->count])) : None(T))

#define vec_remove_unordered(vec, index) (&vec_last(vec))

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

/**
 * @def vec_enumerate_foreach
 * @brief Iterates over a Vec(T), exposing the index and a pointer to each element. No Enumerator vector is built.
 * @param T Element type of vec.
 * @param vec Pointer to the vector struct.
 * @param idx Index variable name.
 * @param it Element pointer variable name (T*).
 * @note `break` and `continue` behave as in a plain for loop.
 * @note Unlike enumerator_foreach, this works directly on a Vec(T) and allocates nothing.
 */    
#define vec_enumerate_foreach(T, vec, idx, it)                                   \
    for (usize idx = 0, _ebrk = 0; !_ebrk && idx < (vec)->count; idx++)          \
        for (T *it = (_ebrk = 1, &(vec)->items[idx]); it; it = NULL, _ebrk = 0)
    
/**
 * @def vec_zip_foreach
 * @brief Iterates two vectors in lockstep, exposing a pointer to the current element of each. No Zip vector is built.
 * @param A Element type of vec_a.
 * @param B Element type of vec_b.
 * @param vec_a Pointer to the first vector struct.
 * @param vec_b Pointer to the second vector struct.
 * @param a_it Variable name for the element pointer of vec_a (declared as A*).
 * @param b_it Variable name for the element pointer of vec_b (declared as B*).
 * @note Stops at the end of the shorter vector, like vec_zip.
 * @note `break` and `continue` behave as in a plain for loop.
 * @note Unlike zip_foreach, this works directly on two Vec and allocates nothing.
 * @note The length is computed once, when the loop starts.
 * @warning Do not append to or free either vector inside the body: reallocation invalidates the pointers.
 */
#define vec_zip_foreach(A, B, vec_a, vec_b, a_it, b_it)                                  \
    for (usize _zi = 0,                                                                  \
               _zn = ((vec_a)->count < (vec_b)->count ? (vec_a)->count : (vec_b)->count),\
               _zbrk = 0;                                                                \
         !_zbrk && _zi < _zn; _zi++)                                                     \
        for (A *a_it = (_zbrk = 1, &(vec_a)->items[_zi]); a_it; a_it = NULL)             \
            for (B *b_it = &(vec_b)->items[_zi]; b_it; b_it = NULL, _zbrk = 0)
        
//? TUPLE UTILS

//! HASHMAP UTILS

/**
 * @def HASHMAP_INIT_CAP
 * @brief Slot count of the first allocation.
 * @warning Must be a power of two, at least 4.
 */
#ifndef HASHMAP_INIT_CAP
    #define HASHMAP_INIT_CAP 16
#endif

#if defined(__GNUC__)
    #define _ABRA_UNUSED __attribute__((unused))
#else
    #define _ABRA_UNUSED
#endif

// HASHING AND EQUALITY

/*
 * SipHash-2-4, adapted from the reference C implementation (CC0):
 * Copyright (c) 2012-2021 Jean-Philippe Aumasson <jeanphilippe.aumasson@gmail.com>
 * Copyright (c) 2012-2014 Daniel J. Bernstein <djb@cr.yp.to>
 * https://github.com/veorq/SipHash
 */
#define _ABRA_ROTL64(x, b) (((x) << (b)) | ((x) >> (64 - (b))))

#define _ABRA_SIPROUND                                                             \
    do {                                                                           \
        v0 += v1; v1 = _ABRA_ROTL64(v1, 13); v1 ^= v0; v0 = _ABRA_ROTL64(v0, 32);  \
        v2 += v3; v3 = _ABRA_ROTL64(v3, 16); v3 ^= v2;                             \
        v0 += v3; v3 = _ABRA_ROTL64(v3, 21); v3 ^= v0;                             \
        v2 += v1; v1 = _ABRA_ROTL64(v1, 17); v1 ^= v2; v2 = _ABRA_ROTL64(v2, 32);  \
    } while (0)

// Byte-wise little-endian access: no alignment or host endianness assumptions.
static inline u64 _abra_load_le64(const u8 *p){
    u64 x = 0;
    for (int i = 0; i < 8; i++) x |= (u64)p[i] << (8 * i);
    return x;
}
static inline void _abra_store_le64(u8 *p, u64 x){
    for (int i = 0; i < 8; i++) p[i] = (u8)(x >> (8 * i));
}

/**
 * @brief SipHash-2-4 with the reference signature.
 * @param in     Input bytes (may be NULL if inlen == 0).
 * @param inlen  Input length.
 * @param k      16-byte secret key.
 * @param out    Receives outlen bytes.
 * @param outlen 8 or 16 (asserted).
 * @return 0.
 */
static inline int abra_siphash(const void *in, const usize inlen, const void *k,
                               u8 *out, const usize outlen){
    const u8 *ni = (const u8 *)in;
    const u8 *kk = (const u8 *)k;
    RUNTIME_ASSERT_EXPR(outlen == 8 || outlen == 16);

    u64 k0 = _abra_load_le64(kk);
    u64 k1 = _abra_load_le64(kk + 8);
    u64 v0 = 0x736f6d6570736575ULL ^ k0;
    u64 v1 = 0x646f72616e646f6dULL ^ k1;
    u64 v2 = 0x6c7967656e657261ULL ^ k0;
    u64 v3 = 0x7465646279746573ULL ^ k1;
    if (outlen == 16) v1 ^= 0xee;

    usize full = inlen - (inlen % 8);
    for (usize off = 0; off < full; off += 8) {
        u64 m = _abra_load_le64(ni + off);
        v3 ^= m;
        _ABRA_SIPROUND; _ABRA_SIPROUND;
        v0 ^= m;
    }

    u64 b = (u64)inlen << 56;
    for (usize i = full; i < inlen; i++) b |= (u64)ni[i] << (8 * (i - full));
    v3 ^= b;
    _ABRA_SIPROUND; _ABRA_SIPROUND;
    v0 ^= b;

    v2 ^= (outlen == 16) ? 0xee : 0xff;
    _ABRA_SIPROUND; _ABRA_SIPROUND; _ABRA_SIPROUND; _ABRA_SIPROUND;
    _abra_store_le64(out, v0 ^ v1 ^ v2 ^ v3);

    if (outlen == 16) {
        v1 ^= 0xdd;
        _ABRA_SIPROUND; _ABRA_SIPROUND; _ABRA_SIPROUND; _ABRA_SIPROUND;
        _abra_store_le64(out + 8, v0 ^ v1 ^ v2 ^ v3);
    }
    return 0;
}

// Key used by the hashmap. All zeros until abra_hash_set_key is called.
static u8 _abra_hash_key[16];

/**
 * @brief Sets the 16-byte SipHash key. Use random bytes to resist hash flooding.
 * @warning Call before the first insert: changing the key breaks non-empty maps.
 * @warning The key is per translation unit (static): a map shared between .c
 *          files needs the same key set in each of them.
 */
static inline void abra_hash_set_key(const u8 key[16]){
    memcpy(_abra_hash_key, key, sizeof _abra_hash_key);
}

/**
 * @brief SipHash-2-4 of n bytes under the library key. Usable in custom hash functions.
 */
static inline u64 abra_hash_bytes(const void *p, usize n){
    u8 out[8];
    abra_siphash(p, n, _abra_hash_key, out, sizeof out);
    return _abra_load_le64(out);
}

static inline u64 _abra_hash_u64_value(u64 x){
    u8 b[8];
    _abra_store_le64(b, x);
    return abra_hash_bytes(b, sizeof b);
}

#define _ABRA_HASH_INTEGRAL(T)                                                 \
    static inline u64  _ABRA_CAT(_abra_hash_, T)(T v)    { return _abra_hash_u64_value((u64)v); } \
    static inline bool _ABRA_CAT(_abra_eq_, T)(T a, T b) { return a == b; }

_ABRA_HASH_INTEGRAL(i8)    _ABRA_HASH_INTEGRAL(i16)   _ABRA_HASH_INTEGRAL(i32)
_ABRA_HASH_INTEGRAL(i64)   _ABRA_HASH_INTEGRAL(u8)    _ABRA_HASH_INTEGRAL(u16)
_ABRA_HASH_INTEGRAL(u32)   _ABRA_HASH_INTEGRAL(u64)   _ABRA_HASH_INTEGRAL(usize)
_ABRA_HASH_INTEGRAL(isize) _ABRA_HASH_INTEGRAL(char)  _ABRA_HASH_INTEGRAL(bool)

// Floats: -0.0 and 0.0 are one key, and every NaN is one key (so it can be found again).
#define _ABRA_HASH_FLOAT(T)                                                    \
    static inline u64 _ABRA_CAT(_abra_hash_, T)(T v){                          \
        f64 d = (f64)v;                                                        \
        u64 bits;                                                              \
        if (d != d) return _abra_hash_u64_value(0x7ff8000000000000ULL);        \
        if (d == 0.0) d = 0.0;                                                 \
        memcpy(&bits, &d, sizeof bits);                                        \
        return _abra_hash_u64_value(bits);                                     \
    }                                                                          \
    static inline bool _ABRA_CAT(_abra_eq_, T)(T a, T b){                      \
        return a == b || (a != a && b != b);                                   \
    }

_ABRA_HASH_FLOAT(f32)
_ABRA_HASH_FLOAT(f64)

// cstr is hashed and compared by contents; NULL is its own key.
static inline u64 _abra_hash_cstr(const char *s){
    return s ? abra_hash_bytes(s, strlen(s)) : 0;
}
static inline bool _abra_eq_cstr(const char *a, const char *b){
    return (a && b) ? strcmp(a, b) == 0 : a == b;
}
static inline u64 _abra_hash_String(String s){
    return abra_hash_bytes(s.vec.items, s.vec.count);
}
static inline bool _abra_eq_String(String a, String b){
    return a.vec.count == b.vec.count &&
           (a.vec.count == 0 || memcmp(a.vec.items, b.vec.items, a.vec.count) == 0);
}

/**
 * @def Hashmap
 * @brief Type name of the map from K to V: Hashmap_##K##_##V.
 */
#define Hashmap(K,V) _ABRA_CAT(_ABRA_CAT(Hashmap,_ABRA_CAT(_,K)),_ABRA_CAT(_,V))

/** @brief Entry type name (fields key, value). */
#define Hashmap_Entry(K,V) _Hashmap_Entry(K,V)
#define _Hashmap_Entry(K,V) _ABRA_CAT(Hashmap(K,V), _Entry)
#define _Hashmap_Fn(K,V,op) _ABRA_CAT(Hashmap(K,V), _##op)

/**
 * @def Hashmap_Type_With
 * @brief Declares Hashmap(K,V) using custom hashing, e.g. for struct keys.
 * @param K Key type (single identifier).
 * @param V Value type (single identifier with a declared Option(V)).
 * @param hash_fn u64 hash_fn(K key)
 * @param eq_fn   bool eq_fn(K a, K b); equal keys must have equal hashes.
 */
#define Hashmap_Type_With(K, V, hash_fn, eq_fn)                                       \
    typedef struct { u64 hash; bool used; K key; V value; } _Hashmap_Entry(K,V);      \
    typedef struct {                                                                  \
        usize count; usize capacity; _Hashmap_Entry(K,V) *slots;                      \
    } Hashmap(K,V);                                                                   \
                                                                                      \
    /* Slot holding key, or the empty slot where it belongs. capacity must be > 0. */ \
    static inline _ABRA_UNUSED usize _Hashmap_Fn(K,V,probe)(const Hashmap(K,V) *m, K key, u64 h){  \
        usize mask = m->capacity - 1;                                                 \
        usize i = (usize)h & mask;                                                    \
        while (m->slots[i].used &&                                                    \
               !(m->slots[i].hash == h && eq_fn(m->slots[i].key, key)))               \
            i = (i + 1) & mask;                                                       \
        return i;                                                                     \
    }                                                                                 \
                                                                                      \
    static inline _ABRA_UNUSED void _Hashmap_Fn(K,V,reserve)(Hashmap(K,V) *m, usize needed){       \
        usize cap = m->capacity ? m->capacity : HASHMAP_INIT_CAP;                     \
        while (needed > cap / 4 * 3) {                                                \
            if (cap > SIZE_MAX / 2) panic("[CRITICAL] Hashmap capacity overflow");    \
            cap *= 2;                                                                 \
        }                                                                             \
        if (needed == 0 || cap == m->capacity) return;                                \
        Hashmap(K,V) grown = { m->count, cap, NULL };                                 \
        grown.slots = (_Hashmap_Entry(K,V) *)calloc(cap, sizeof *grown.slots);        \
        if (grown.slots == NULL) panic("[CRITICAL] No More Memory");                  \
        for (usize i = 0; i < m->capacity; i++) {                                     \
            if (!m->slots[i].used) continue;                                          \
            usize j = (usize)m->slots[i].hash & (cap - 1);                            \
            while (grown.slots[j].used) j = (j + 1) & (cap - 1);                      \
            grown.slots[j] = m->slots[i];                                             \
        }                                                                             \
        free(m->slots);                                                               \
        *m = grown;                                                                   \
    }                                                                                 \
                                                                                      \
    static inline _ABRA_UNUSED _Hashmap_Entry(K,V) *_Hashmap_Fn(K,V,get_entry)(                    \
            const Hashmap(K,V) *m, K key){                                            \
        if (m->count == 0) return NULL;                                               \
        usize i = _Hashmap_Fn(K,V,probe)(m, key, hash_fn(key));                       \
        return m->slots[i].used ? &m->slots[i] : NULL;                                \
    }                                                                                 \
                                                                                      \
    static inline _ABRA_UNUSED Option(V) _Hashmap_Fn(K,V,get)(const Hashmap(K,V) *m, K key){      \
        _Hashmap_Entry(K,V) *e = _Hashmap_Fn(K,V,get_entry)(m, key);                  \
        if (e == NULL) return (Option(V)){ .has_value = false };                      \
        return Some_Type(V, e->value);                                                \
    }                                                                                 \
                                                                                      \
    static inline _ABRA_UNUSED Option(V) _Hashmap_Fn(K,V,insert)(Hashmap(K,V) *m, K key, V value){ \
        u64 h = hash_fn(key);                                                         \
        if (m->capacity) {                                                            \
            usize i = _Hashmap_Fn(K,V,probe)(m, key, h);                              \
            if (m->slots[i].used) { /* replace value, keep the original key */        \
                Option(V) old = Some_Type(V, m->slots[i].value);                      \
                m->slots[i].value = value;                                            \
                return old;                                                           \
            }                                                                         \
        }                                                                             \
        _Hashmap_Fn(K,V,reserve)(m, m->count + 1);                                    \
        usize i = _Hashmap_Fn(K,V,probe)(m, key, h);                                  \
        m->slots[i].hash  = h;                                                        \
        m->slots[i].used  = true;                                                     \
        m->slots[i].key   = key;                                                      \
        m->slots[i].value = value;                                                    \
        m->count++;                                                                   \
        return (Option(V)){ .has_value = false };                                     \
    }                                                                                 \
                                                                                      \
    static inline _ABRA_UNUSED Option(V) _Hashmap_Fn(K,V,remove)(Hashmap(K,V) *m, K key){          \
        _Hashmap_Entry(K,V) *e = _Hashmap_Fn(K,V,get_entry)(m, key);                  \
        if (e == NULL) return (Option(V)){ .has_value = false };                      \
        Option(V) old = Some_Type(V, e->value);                                       \
        usize mask = m->capacity - 1;                                                 \
        usize hole = (usize)(e - m->slots);                                           \
        /* Shift back later entries of the cluster whose probe path crosses hole. */  \
        for (usize j = (hole + 1) & mask; m->slots[j].used; j = (j + 1) & mask) {     \
            usize home = (usize)m->slots[j].hash & mask;                              \
            if (((j - home) & mask) >= ((j - hole) & mask)) {                         \
                m->slots[hole] = m->slots[j];                                         \
                hole = j;                                                             \
            }                                                                         \
        }                                                                             \
        m->slots[hole].used = false;                                                  \
        m->count--;                                                                   \
        return old;                                                                   \
    }                                                                                 \
    typedef Hashmap(K,V) Hashmap(K,V) /* consumes the trailing semicolon */

/**
 * @def Hashmap_Type
 * @brief Declares Hashmap(K,V) for a built-in key type. Use once per (K,V), at file scope.
 */
#define Hashmap_Type(K,V) \
    Hashmap_Type_With(K, V, _ABRA_CAT(_abra_hash_, K), _ABRA_CAT(_abra_eq_, K))

/** @brief Declares a zero-initialized (valid, unallocated) map named var. */
#define hashmap_new(var, K, V) Hashmap(K,V) var = {0}

/** @brief Inserts or replaces. Returns Option(V): the previous value, or None if the key is new. */
#define hashmap_insert(K, V, m, key, value) _Hashmap_Fn(K,V,insert)((m), (key), (value))

/** @brief Returns Option(V) with a copy of the value, or None. */
#define hashmap_get(K, V, m, key) _Hashmap_Fn(K,V,get)((m), (key))

/** @brief Returns the entry (fields key, value) or NULL. Do not modify key.
 *  @warning Invalidated by the next insert of a new key, remove, reserve or free. */
#define hashmap_get_entry(K, V, m, key) _Hashmap_Fn(K,V,get_entry)((m), (key))

/** @brief True if key is present. */
#define hashmap_contains(K, V, m, key) (hashmap_get_entry(K, V, m, key) != NULL)

/** @brief Removes key. Returns Option(V): the removed value, or None. */
#define hashmap_remove(K, V, m, key) _Hashmap_Fn(K,V,remove)((m), (key))

/** @brief Makes room for n entries in total without further rehashing. */
#define hashmap_reserve(K, V, m, n) _Hashmap_Fn(K,V,reserve)((m), (n))

/** @brief Number of entries. */
#define hashmap_len(m) ((m)->count)

/** @brief Removes every entry, keeping the allocation. */
#define hashmap_clear(m)                                                       \
    do {                                                                       \
        if ((m)->capacity) memset((m)->slots, 0, (m)->capacity * sizeof *(m)->slots); \
        (m)->count = 0;                                                        \
    } while (0)

/** @brief Frees the table and resets the map to its empty state. */
#define hashmap_free(m) do { free((m)->slots); (m)->slots = NULL;              \
                             (m)->count = (m)->capacity = 0; } while (0)

/**
 * @def hashmap_foreach
 * @brief Iterates in unspecified order; k_it is a const K*, v_it is a V*.
 * @note break and continue behave as in a plain for loop.
 * @warning Do not insert new keys or remove keys inside the body. m is evaluated repeatedly.
 */
#define hashmap_foreach(K, V, m, k_it, v_it)                                          \
    for (usize _hi = 0, _hbrk = 0; !_hbrk && _hi < (m)->capacity; _hi++)              \
        if (!(m)->slots[_hi].used) {} else                                            \
            for (const K *k_it = (_hbrk = 1, &(m)->slots[_hi].key); k_it; k_it = NULL) \
                for (V *v_it = &(m)->slots[_hi].value; v_it; v_it = NULL, _hbrk = 0)

//? HASHMAP UTILS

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

static inline void dbg_arr_string_impl(const char *name, String* p, usize n){
    printf("%s = [\n", name);
    for (usize i = 0; i < n; i++){
        printf("  [%zu] \"",i);
        if (String_len(&p[i]) == 0){
            printf("(none)");
        } else {
            dbg_print_escaped(String_as_cstr(&p[i]));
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
    String:             dbg_arr_string_impl,  \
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