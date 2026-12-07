#ifndef BAGETSCRIPT_H
#define BAGETSCRIPT_H

#ifdef __cplusplus
extern "C" {
#endif

#define BGT_API_VERSION 1

#if defined(_WIN32)
#  define BGT_EXPORT __declspec(dllexport)
#else
#  define BGT_EXPORT __attribute__((visibility("default")))
#endif

typedef enum
{
    BGT_NOMBRE,
    BGT_TEXTE,
    BGT_BOOLEEN,
    BGT_ERREUR
} BgtType;

typedef struct
{
    BgtType type;
    double nombre;
    const char* texte;
    int booleen;
} BgtValue;

typedef BgtValue (*BgtNativeFn)(const BgtValue* args, int count);

typedef struct
{
    int version;
    void* ctx;
    void (*register_function)(void* ctx, const char* name, int arity, BgtNativeFn fn);
} BgtApi;

static inline BgtValue bgt_nombre(double n)        { BgtValue v = {BGT_NOMBRE, n, 0, 0};  return v; }
static inline BgtValue bgt_texte(const char* t)    { BgtValue v = {BGT_TEXTE, 0, t, 0};   return v; }
static inline BgtValue bgt_booleen(int b)          { BgtValue v = {BGT_BOOLEEN, 0, 0, b}; return v; }
static inline BgtValue bgt_erreur(const char* msg) { BgtValue v = {BGT_ERREUR, 0, msg, 0}; return v; }

#ifdef __cplusplus
}
#endif

#endif