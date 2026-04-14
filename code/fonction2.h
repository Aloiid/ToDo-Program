#ifndef FONCTION2_H
#define FONCTION2_H

#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

// -------- STRUCTURE ----------
typedef struct st_tache {
    int numero;
    char* description;
    char* etat;
    struct st_tache* suivant;
} Tache;

// -------- VARIABLES GLOBALES ----------
extern Mix_Music* music;

#define NUM_FRAMES1 210   // nombre de frames du gif1 (ajout tache)
#define NUM_FRAMES2 111   // nombre de frames du gif2 (suppression tache)
#define NUM_FRAMES3 32
#define NUM_FRAMES4 15
#define NUM_FRAMES0 280

extern SDL_Texture* gif1Frames[NUM_FRAMES1];
extern SDL_Texture* gif2Frames[NUM_FRAMES2];
extern SDL_Texture* gif3Frames[NUM_FRAMES3];
extern SDL_Texture* gif4Frames[NUM_FRAMES4];
extern SDL_Texture* gif0Frames[NUM_FRAMES0];

extern Uint32 choix0Start;
extern Uint32 choix1Start;
extern Uint32 choix2Start;
extern Uint32 choix3Start;
extern Uint32 choix4Start;

// -------- FONCTIONS TACHES ----------
void ajouterTacheSDL(Tache** liste, const char* description, const char* etat);
void supprimerTacheSDL(Tache** liste, int numero);
void liberationMemoire(Tache** liste);
void sauvegarderTaches(Tache* liste, const char* filename);
void chargerTaches(Tache** liste, const char* filename);
void afficherTachesSDL(Tache* liste, SDL_Renderer* renderer, TTF_Font* font, SDL_Color color);

// -------- FONCTIONS MULTIMEDIA ----------
void PlayMusic(const char* path, int loop);
void LoadGifFrames(SDL_Renderer* renderer, SDL_Texture** frames, int numFrames, const char* folder);
void PlayGif(SDL_Renderer* renderer, SDL_Texture* frames[], int numFrames, Uint32 startTime);
void FreeGifFrames(void);

#endif
