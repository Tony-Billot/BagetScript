#include "bagetscript.h"

#ifdef _WIN32

#include "renderer/framebuffer.h"
#include "shapes/circle.h"
#include "shapes/line.h"
#include "shapes/square.h"

#include <math.h>
#include <stdlib.h>

typedef struct
{
    HWND hwnd;
    int ouverte;
    Framebuffer image;
} Fenetre;

typedef enum { FORME_DISQUE, FORME_CERCLE, FORME_RECTANGLE, FORME_LIGNE } TypeForme;

static const char* const NOMS_FORMES[] = {"disque", "cercle", "rectangle", "ligne"};

typedef struct
{
    TypeForme type;
    int x, y;
    int a, b;
    Color couleur;
} Forme;

static int sont_des_nombres(const BgtValue* args, int debut, int nombre)
{
    for (int i = debut; i < debut + nombre; i++)
        if (args[i].type != BGT_NOMBRE || !isfinite(args[i].nombre))
            return 0;
    return 1;
}

static int entier(BgtValue valeur)
{
    return (int)floor(valeur.nombre);
}

static unsigned char composante(BgtValue valeur)
{
    double c = valeur.nombre;
    return (unsigned char)(c < 0 ? 0 : c > 255 ? 255 : c);
}

#define FENETRE(valeur) ((Fenetre*)(valeur).objet)
#define FORME(valeur)   ((Forme*)(valeur).objet)
#define COULEUR(valeur) (*(Color*)(valeur).objet)

static LRESULT CALLBACK procedure_fenetre(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_CLOSE)
    {
        Fenetre* fenetre = (Fenetre*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
        if (fenetre)
            fenetre->ouverte = 0;
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

static HWND creer_hwnd(int largeur, int hauteur, const char* titre)
{
    HINSTANCE instance = GetModuleHandleW(NULL);

    static int classe_enregistree = 0;
    if (!classe_enregistree)
    {
        WNDCLASSW classe = {0};
        classe.lpfnWndProc = procedure_fenetre;
        classe.hInstance = instance;
        classe.lpszClassName = L"BagetScriptGraphique";
        classe.hCursor = LoadCursor(NULL, IDC_ARROW);
        RegisterClassW(&classe);
        classe_enregistree = 1;
    }

    wchar_t titre_large[256];
    if (!MultiByteToWideChar(CP_UTF8, 0, titre, -1, titre_large, 256))
        titre_large[0] = L'\0';

    DWORD style = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX;
    RECT zone = {0, 0, largeur, hauteur};
    AdjustWindowRect(&zone, style, FALSE);

    return CreateWindowExW(0, L"BagetScriptGraphique", titre_large, style,
                           CW_USEDEFAULT, CW_USEDEFAULT,
                           zone.right - zone.left, zone.bottom - zone.top,
                           NULL, NULL, instance, NULL);
}

static void afficher_image(Fenetre* fenetre)
{
    MSG message;
    while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (fenetre->ouverte)
        displayFramebuffer(&fenetre->image, fenetre->hwnd);
    Sleep(16);
}

static void liberer_fenetre(void* donnees)
{
    Fenetre* fenetre = (Fenetre*)donnees;
    if (fenetre->ouverte)
    {
        SetWindowLongPtrW(fenetre->hwnd, GWLP_USERDATA, 0);
        DestroyWindow(fenetre->hwnd);
    }
    free(fenetre->image.pixels);
    free(fenetre);
}

static BgtValue bgt_creer_fenetre(const BgtValue* args, int count)
{
    (void)count;
    if (!sont_des_nombres(args, 0, 2) || args[2].type != BGT_TEXTE)
        return bgt_erreur("creer_fenetre attend une largeur, une hauteur et un titre");

    int largeur = entier(args[0]);
    int hauteur = entier(args[1]);
    if (largeur <= 0 || hauteur <= 0 || largeur > 10000 || hauteur > 10000)
        return bgt_erreur("creer_fenetre : taille invalide");

    Fenetre* fenetre = (Fenetre*)malloc(sizeof(Fenetre));
    if (!fenetre)
        return bgt_erreur("creer_fenetre : mémoire insuffisante");

    fenetre->hwnd = creer_hwnd(largeur, hauteur, args[2].texte);
    if (!fenetre->hwnd)
    {
        free(fenetre);
        return bgt_erreur("creer_fenetre : impossible de créer la fenêtre");
    }
    fenetre->ouverte = 1;
    SetWindowLongPtrW(fenetre->hwnd, GWLP_USERDATA, (LONG_PTR)fenetre);
    ShowWindow(fenetre->hwnd, SW_SHOW);

    fenetre->image = createFrameBuffer(largeur, hauteur);
    clearFramebuffer(&fenetre->image, (Color){255, 255, 255, 255});
    return bgt_nouvel_objet("fenetre", fenetre, liberer_fenetre);
}

static BgtValue bgt_couleur(const BgtValue* args, int count)
{
    (void)count;
    if (!sont_des_nombres(args, 0, 3))
        return bgt_erreur("couleur attend trois nombres : rouge, vert, bleu (0 à 255)");

    Color* couleur = (Color*)malloc(sizeof(Color));
    if (!couleur)
        return bgt_erreur("couleur : mémoire insuffisante");
    *couleur = (Color){composante(args[0]), composante(args[1]), composante(args[2]), 255};
    return bgt_nouvel_objet("couleur", couleur, free);
}

static BgtValue nouvelle_forme(const BgtValue* args, int nombres, TypeForme type, const char* nom)
{
    if (!sont_des_nombres(args, 0, nombres) || !bgt_est_objet(args[nombres], "couleur"))
        return bgt_erreur(nom);

    Forme* forme = (Forme*)malloc(sizeof(Forme));
    if (!forme)
        return bgt_erreur("mémoire insuffisante");

    forme->type = type;
    forme->x = entier(args[0]);
    forme->y = entier(args[1]);
    forme->a = entier(args[2]);
    forme->b = nombres > 3 ? entier(args[3]) : 0;
    forme->couleur = COULEUR(args[nombres]);

    if (type == FORME_LIGNE)
    {
        forme->a -= forme->x;
        forme->b -= forme->y;
    }
    return bgt_nouvel_objet(NOMS_FORMES[type], forme, free);
}

static BgtValue bgt_disque(const BgtValue* args, int count)
{
    (void)count;
    return nouvelle_forme(args, 3, FORME_DISQUE, "disque attend x, y, rayon et une couleur");
}

static BgtValue bgt_cercle(const BgtValue* args, int count)
{
    (void)count;
    return nouvelle_forme(args, 3, FORME_CERCLE, "cercle attend x, y, rayon et une couleur");
}

static BgtValue bgt_rectangle(const BgtValue* args, int count)
{
    (void)count;
    return nouvelle_forme(args, 4, FORME_RECTANGLE, "rectangle attend x, y, largeur, hauteur et une couleur");
}

static BgtValue bgt_ligne(const BgtValue* args, int count)
{
    (void)count;
    return nouvelle_forme(args, 4, FORME_LIGNE, "ligne attend x1, y1, x2, y2 et une couleur");
}

static BgtValue fenetre_effacer(const BgtValue* args, int count)
{
    (void)count;
    if (!bgt_est_objet(args[1], "couleur"))
        return bgt_erreur("effacer attend une couleur");
    clearFramebuffer(&FENETRE(args[0])->image, COULEUR(args[1]));
    return bgt_booleen(1);
}

static int est_forme(BgtValue valeur)
{
    for (size_t i = 0; i < sizeof(NOMS_FORMES) / sizeof(NOMS_FORMES[0]); i++)
        if (bgt_est_objet(valeur, NOMS_FORMES[i]))
            return 1;
    return 0;
}

static BgtValue fenetre_dessiner(const BgtValue* args, int count)
{
    (void)count;
    if (!est_forme(args[1]))
        return bgt_erreur("dessiner attend une forme");

    Framebuffer* image = &FENETRE(args[0])->image;
    Forme* f = FORME(args[1]);
    switch (f->type)
    {
        case FORME_DISQUE:
        case FORME_CERCLE:
        {
            Circle c = {{f->x, f->y}, f->a};
            drawCircleEx(image, &c, f->couleur, f->type == FORME_DISQUE);
            break;
        }
        case FORME_RECTANGLE:
        {
            Square s = {{f->x, f->y}, {f->x + f->a - 1, f->y + f->b - 1}};
            drawSquare(image, &s, f->couleur);
            break;
        }
        case FORME_LIGNE:
        {
            Line l = {{f->x, f->y}, {f->x + f->a, f->y + f->b}};
            drawLine(image, &l, f->couleur);
            break;
        }
    }
    return bgt_booleen(1);
}

static BgtValue fenetre_rafraichir(const BgtValue* args, int count)
{
    (void)count;
    afficher_image(FENETRE(args[0]));
    return bgt_booleen(FENETRE(args[0])->ouverte);
}

static BgtValue fenetre_attendre_fermeture(const BgtValue* args, int count)
{
    (void)count;
    while (FENETRE(args[0])->ouverte)
        afficher_image(FENETRE(args[0]));
    return bgt_booleen(1);
}

static BgtValue forme_deplacer(const BgtValue* args, int count)
{
    (void)count;
    if (!sont_des_nombres(args, 1, 2))
        return bgt_erreur("deplacer attend deux nombres : dx et dy");
    FORME(args[0])->x += entier(args[1]);
    FORME(args[0])->y += entier(args[2]);
    return bgt_booleen(1);
}

static BgtValue forme_placer(const BgtValue* args, int count)
{
    (void)count;
    if (!sont_des_nombres(args, 1, 2))
        return bgt_erreur("placer attend deux nombres : x et y");
    FORME(args[0])->x = entier(args[1]);
    FORME(args[0])->y = entier(args[2]);
    return bgt_booleen(1);
}

static BgtValue forme_colorer(const BgtValue* args, int count)
{
    (void)count;
    if (!bgt_est_objet(args[1], "couleur"))
        return bgt_erreur("colorer attend une couleur");
    FORME(args[0])->couleur = COULEUR(args[1]);
    return bgt_booleen(1);
}

static BgtValue forme_x(const BgtValue* args, int count)
{
    (void)count;
    return bgt_nombre(FORME(args[0])->x);
}

static BgtValue forme_y(const BgtValue* args, int count)
{
    (void)count;
    return bgt_nombre(FORME(args[0])->y);
}

BGT_EXPORT int bgt_module_init(const BgtApi* api)
{
    if (api->version != BGT_API_VERSION)
        return 1;

    api->register_function(api->ctx, "creer_fenetre", 3, bgt_creer_fenetre);
    api->register_function(api->ctx, "couleur",       3, bgt_couleur);
    api->register_function(api->ctx, "disque",        4, bgt_disque);
    api->register_function(api->ctx, "cercle",        4, bgt_cercle);
    api->register_function(api->ctx, "rectangle",     5, bgt_rectangle);
    api->register_function(api->ctx, "ligne",         5, bgt_ligne);

    api->register_method(api->ctx, "fenetre", "effacer",            1, fenetre_effacer);
    api->register_method(api->ctx, "fenetre", "dessiner",           1, fenetre_dessiner);
    api->register_method(api->ctx, "fenetre", "rafraichir",         0, fenetre_rafraichir);
    api->register_method(api->ctx, "fenetre", "attendre_fermeture", 0, fenetre_attendre_fermeture);

    for (size_t i = 0; i < sizeof(NOMS_FORMES) / sizeof(NOMS_FORMES[0]); i++)
    {
        api->register_method(api->ctx, NOMS_FORMES[i], "deplacer", 2, forme_deplacer);
        api->register_method(api->ctx, NOMS_FORMES[i], "placer",   2, forme_placer);
        api->register_method(api->ctx, NOMS_FORMES[i], "colorer",  1, forme_colorer);
        api->register_method(api->ctx, NOMS_FORMES[i], "x",        0, forme_x);
        api->register_method(api->ctx, NOMS_FORMES[i], "y",        0, forme_y);
    }
    return 0;
}

#else

BGT_EXPORT int bgt_module_init(const BgtApi* api)
{
    (void)api;
    return 1;
}

#endif