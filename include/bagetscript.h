#ifndef BAGETSCRIPT_H
#define BAGETSCRIPT_H

#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BGT_API_VERSION 3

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
    BGT_LISTE,
    BGT_DICTIONNAIRE,
    BGT_TUPLE,
    BGT_OBJET,
    BGT_ERREUR
} BgtType;

typedef void (*BgtLiberer)(void* donnees);

typedef struct BgtValue
{
    BgtType type;
    double nombre;
    const char* texte;
    int booleen;
    void* objet;
    const char* classe;
    BgtLiberer liberer;
    const struct BgtValue* elements;
    int taille;
} BgtValue;

typedef BgtValue (*BgtNativeFn)(const BgtValue* args, int count);

typedef struct
{
    int version;
    void* ctx;
    void (*register_function)(void* ctx, const char* name, int arity, BgtNativeFn fn);
    void (*register_method)(void* ctx, const char* classe, const char* name, int arity, BgtNativeFn fn);
} BgtApi;

static inline BgtValue bgt_nombre(double n)        { BgtValue v = {BGT_NOMBRE, n, 0, 0, 0, 0, 0};  return v; }
static inline BgtValue bgt_texte(const char* t)    { BgtValue v = {BGT_TEXTE, 0, t, 0, 0, 0, 0};   return v; }
static inline BgtValue bgt_booleen(int b)          { BgtValue v = {BGT_BOOLEEN, 0, 0, b, 0, 0, 0}; return v; }
static inline BgtValue bgt_nombre(double n)        { BgtValue v = {BGT_NOMBRE, n, 0, 0, 0, 0, 0, 0, 0};  return v; }
static inline BgtValue bgt_texte(const char* t)    { BgtValue v = {BGT_TEXTE, 0, t, 0, 0, 0, 0, 0, 0};   return v; }
static inline BgtValue bgt_booleen(int b)          { BgtValue v = {BGT_BOOLEEN, 0, 0, b, 0, 0, 0, 0, 0}; return v; }
static inline BgtValue bgt_erreur(const char* msg) { BgtValue v = {BGT_ERREUR, 0, msg, 0, 0, 0, 0, 0, 0}; return v; }

static inline BgtValue bgt_nouvel_objet(const char* classe, void* donnees, BgtLiberer liberer)
{
    BgtValue v = {BGT_OBJET, 0, 0, 0, donnees, classe, liberer, 0, 0};
    return v;
}

static inline BgtValue bgt_liste(const BgtValue* elements, int taille, BgtLiberer liberer)
{
    BgtValue v = {BGT_LISTE, 0, 0, 0, 0, 0, liberer, elements, taille};
    return v;
}

static inline BgtValue bgt_tuple(const BgtValue* elements, int taille, BgtLiberer liberer)
{
    BgtValue v = {BGT_TUPLE, 0, 0, 0, 0, 0, liberer, elements, taille};
    return v;
}

static inline BgtValue bgt_dictionnaire(const BgtValue* elements, int taille, BgtLiberer liberer)
{
    BgtValue v = {BGT_DICTIONNAIRE, 0, 0, 0, 0, 0, liberer, elements, taille};
    return v;
}

static inline int bgt_est_objet(BgtValue v, const char* classe)
{
    return v.type == BGT_OBJET && v.classe && strcmp(v.classe, classe) == 0;
}

#ifdef __cplusplus
}
#endif

#endif