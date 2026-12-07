#include "bagetscript.h"

#include <math.h>
#include <stdint.h>
#include <time.h>

static uint64_t etat;

static uint64_t melanger(uint64_t x)
{
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

static void initialiser(void)
{
    uint64_t graine = (uint64_t)time(NULL);
    graine = melanger(graine ^ ((uint64_t)clock() << 32));
    graine = melanger(graine ^ (uint64_t)(uintptr_t)&graine);
    graine = melanger(graine ^ (uint64_t)(uintptr_t)&etat);
    etat = graine ? graine : 1;
}

static uint64_t suivant(void)
{
    etat ^= etat >> 12;
    etat ^= etat << 25;
    etat ^= etat >> 27;
    return etat * 0x2545F4914F6CDD1DULL;
}

static double reel(void)
{
    return (suivant() >> 11) * (1.0 / 9007199254740992.0);
}

static const char* verifier_bornes(const BgtValue* args)
{
    if (args[0].type != BGT_NOMBRE || args[1].type != BGT_NOMBRE)
        return "deux nombres attendus : minimum et maximum";
    if (!isfinite(args[0].nombre) || !isfinite(args[1].nombre))
        return "les bornes doivent être des nombres finis";
    if (args[0].nombre > args[1].nombre)
        return "le minimum doit être inférieur ou égal au maximum";
    return NULL;
}

static BgtValue nombre_aleatoire(const BgtValue* args, int count)
{
    (void)count;
    const char* erreur = verifier_bornes(args);
    if (erreur)
        return bgt_erreur(erreur);

    double min = args[0].nombre, max = args[1].nombre;
    return bgt_nombre(min + reel() * (max - min));
}

static BgtValue entier_aleatoire(const BgtValue* args, int count)
{
    (void)count;
    const char* erreur = verifier_bornes(args);
    if (erreur)
        return bgt_erreur(erreur);

    double min = args[0].nombre, max = args[1].nombre;
    if (floor(min) != min || floor(max) != max)
        return bgt_erreur("les bornes doivent être des nombres entiers");

    return bgt_nombre(min + floor(reel() * (max - min + 1)));
}

BGT_EXPORT int bgt_module_init(const BgtApi* api)
{
    if (api->version != BGT_API_VERSION)
        return 1;

    initialiser();
    api->register_function(api->ctx, "nombre_aleatoire", 2, nombre_aleatoire);
    api->register_function(api->ctx, "entier_aleatoire", 2, entier_aleatoire);
    return 0;
}