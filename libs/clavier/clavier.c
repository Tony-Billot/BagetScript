#include "bagetscript.h"

#include <windows.h>

#define ETAT_RELACHEE        0
#define ETAT_VIENT_APPUYEE   1
#define ETAT_MAINTENUE       2
#define ETAT_VIENT_RELACHEE  3

typedef struct
{
    int code;
    int enfoncee;
    int etat;
    char nom[16];
} Touche;

static Touche touches[256];

static void initialiser(void)
{
    for (int i = 0; i < 256; i++)
    {
        touches[i].code = i;
        touches[i].enfoncee = 0;
        touches[i].etat = ETAT_RELACHEE;
    }

    for (int lettre = 'A'; lettre <= 'Z'; lettre++)
    {
        touches[lettre].nom[0] = (char)lettre;
        touches[lettre].nom[1] = '\0';
    }
}

static void mettre_a_jour(Touche* touche)
{
    int enfoncee_maintenant = 0;

    if (GetAsyncKeyState(touche->code) & 0x8000)
    {
        enfoncee_maintenant = 1;
    }

    if (enfoncee_maintenant == 1 && touche->enfoncee == 0)
    {
        touche->etat = ETAT_VIENT_APPUYEE;
    }
    else if (enfoncee_maintenant == 1 && touche->enfoncee == 1)
    {
        touche->etat = ETAT_MAINTENUE;
    }
    else if (enfoncee_maintenant == 0 && touche->enfoncee == 1)
    {
        touche->etat = ETAT_VIENT_RELACHEE;
    }
    else
    {
        touche->etat = ETAT_RELACHEE;
    }

    touche->enfoncee = enfoncee_maintenant;
}

static BgtValue nouvelle_touche(int code)
{
    return bgt_nouvel_objet("touche", &touches[code], NULL);
}

static BgtValue recuperer_touches(const BgtValue* args, int count)
{
    (void)args;
    (void)count;

    static BgtValue liste[26];

    for (int i = 0; i < 26; i++)
    {
        liste[i] = nouvelle_touche('A' + i);
    }

    return bgt_tuple(liste, 26, NULL);
}

static BgtValue touches_appuyees(const BgtValue* args, int count)
{
    (void)args;
    (void)count;

    static BgtValue liste[26];
    int nombre = 0;

    for (int code = 'A'; code <= 'Z'; code++)
    {
        if (GetAsyncKeyState(code) & 0x8000)
        {
            liste[nombre] = nouvelle_touche(code);
            nombre = nombre + 1;
        }
    }

    return bgt_tuple(liste, nombre, NULL);
}


static BgtValue lettre_a(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('A'); }
static BgtValue lettre_b(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('B'); }
static BgtValue lettre_c(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('C'); }
static BgtValue lettre_d(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('D'); }
static BgtValue lettre_e(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('E'); }
static BgtValue lettre_f(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('F'); }
static BgtValue lettre_g(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('G'); }
static BgtValue lettre_h(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('H'); }
static BgtValue lettre_i(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('I'); }
static BgtValue lettre_j(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('J'); }
static BgtValue lettre_k(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('K'); }
static BgtValue lettre_l(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('L'); }
static BgtValue lettre_m(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('M'); }
static BgtValue lettre_n(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('N'); }
static BgtValue lettre_o(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('O'); }
static BgtValue lettre_p(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('P'); }
static BgtValue lettre_q(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('Q'); }
static BgtValue lettre_r(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('R'); }
static BgtValue lettre_s(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('S'); }
static BgtValue lettre_t(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('T'); }
static BgtValue lettre_u(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('U'); }
static BgtValue lettre_v(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('V'); }
static BgtValue lettre_w(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('W'); }
static BgtValue lettre_x(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('X'); }
static BgtValue lettre_y(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('Y'); }
static BgtValue lettre_z(const BgtValue* args, int count) { (void)args; (void)count; return nouvelle_touche('Z'); }

static BgtValue touche_etat(const BgtValue* args, int count)
{
    (void)count;
    Touche* touche = (Touche*)args[0].objet;
    mettre_a_jour(touche);
    return bgt_nombre(touche->etat);
}

static BgtValue touche_nom(const BgtValue* args, int count)
{
    (void)count;
    Touche* touche = (Touche*)args[0].objet;
    return bgt_texte(touche->nom);
}

BGT_EXPORT int bgt_module_init(const BgtApi* api)
{
    initialiser();
    api->register_function(api->ctx, "LETTRE_A", 0, lettre_a);
    api->register_function(api->ctx, "LETTRE_B", 0, lettre_b);
    api->register_function(api->ctx, "LETTRE_C", 0, lettre_c);
    api->register_function(api->ctx, "LETTRE_D", 0, lettre_d);
    api->register_function(api->ctx, "LETTRE_E", 0, lettre_e);
    api->register_function(api->ctx, "LETTRE_F", 0, lettre_f);
    api->register_function(api->ctx, "LETTRE_G", 0, lettre_g);
    api->register_function(api->ctx, "LETTRE_H", 0, lettre_h);
    api->register_function(api->ctx, "LETTRE_I", 0, lettre_i);
    api->register_function(api->ctx, "LETTRE_J", 0, lettre_j);
    api->register_function(api->ctx, "LETTRE_K", 0, lettre_k);
    api->register_function(api->ctx, "LETTRE_L", 0, lettre_l);
    api->register_function(api->ctx, "LETTRE_M", 0, lettre_m);
    api->register_function(api->ctx, "LETTRE_N", 0, lettre_n);
    api->register_function(api->ctx, "LETTRE_O", 0, lettre_o);
    api->register_function(api->ctx, "LETTRE_P", 0, lettre_p);
    api->register_function(api->ctx, "LETTRE_Q", 0, lettre_q);
    api->register_function(api->ctx, "LETTRE_R", 0, lettre_r);
    api->register_function(api->ctx, "LETTRE_S", 0, lettre_s);
    api->register_function(api->ctx, "LETTRE_T", 0, lettre_t);
    api->register_function(api->ctx, "LETTRE_U", 0, lettre_u);
    api->register_function(api->ctx, "LETTRE_V", 0, lettre_v);
    api->register_function(api->ctx, "LETTRE_W", 0, lettre_w);
    api->register_function(api->ctx, "LETTRE_X", 0, lettre_x);
    api->register_function(api->ctx, "LETTRE_Y", 0, lettre_y);
    api->register_function(api->ctx, "LETTRE_Z", 0, lettre_z);
    api->register_function(api->ctx, "toutes_les_touches", 0, recuperer_touches);
    api->register_function(api->ctx, "touches_appuyees",   0, touches_appuyees);

    api->register_method(api->ctx, "touche", "etat", 0, touche_etat);
    api->register_method(api->ctx, "touche", "nom", 0, touche_nom);
    return 0;
}
