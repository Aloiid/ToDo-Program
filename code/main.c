#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <stdio.h>
#include <stdlib.h>
#include "fonction2.h"

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480
#define INTRO_TIME 3
#define GIF_TIME   10   // secondes de gif

// Variables
static SDL_Window* window = NULL;
static SDL_Renderer* renderer = NULL;
static SDL_Texture* Menu = NULL;
static SDL_Texture* texteIntro = NULL;
static SDL_Texture* texteIntro1 = NULL;
static SDL_Texture* texteMenu = NULL;
static SDL_Texture* texteMenu1 = NULL;
static SDL_Texture* texteChoix1 = NULL;
static SDL_Texture* texteChoix2 = NULL;
static SDL_Texture* texteChoix3 = NULL;
static SDL_Texture* texteChoix4 = NULL;
Tache* listeTaches = NULL;

static TTF_Font* police = NULL;
static int musicElevator1On = 0;  // musique ascenseur en cours (CHOIX1 - GIF)
static int musicAddOn       = 0;  // musique écran "ajouter une tache"
static int musicDeleteOn    = 0;
static int musicMenuOn = 0; // pour savoir si la musique du menu tourne
static int musicViewOn = 0;
int skipGif = 0;  // 0 = normal, 1 = skip demandé

SDL_Color rouge = {255, 0, 0, 255};
SDL_Color bleu  = {30, 144, 255, 255};
SDL_Color Cmenu = {189, 183, 107, 255};
SDL_Color Cmenu1 = {168, 48, 57, 255};
SDL_Color Cmenu2 = {123, 104,238, 255};
SDL_Color orange = {211, 100,28, 255};
SDL_Color blu = {0, 88, 255, 255};
SDL_Color orange2 = {195, 82, 6, 255};

// États possibles
enum {
    STATE_INTRO1,
    STATE_INTRO2,
    STATE_MENU,
    STATE_CHOIX1,
    STATE_CHOIX2,
    STATE_CHOIX3,
    STATE_QUIT
};

static int menuState = STATE_INTRO1;
static Uint32 introStart = 0;
static const Uint32 introDuration = 5000;

/********************************************************/
//pour la saisie du texte todolist
char inputBuffer[256] = "";  // buffer de saisie
int inputPos = 0;            // position dans le buffer
int saisieActive = 0;        // flag pour savoir si on tape une tâche

/********************************************************************************/

SDL_Texture* CreateTextTexture(const char* texte, SDL_Color couleur) {
    SDL_Surface* surfaceTexte = TTF_RenderUTF8_Solid(police, texte, couleur);
    if (!surfaceTexte) {
        SDL_Log("Erreur création surface texte: %s", TTF_GetError());
        return NULL;
    }
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surfaceTexte);
    SDL_FreeSurface(surfaceTexte);
    return texture;
}

/********************************************************************************/

int InitApp() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        SDL_Log("Erreur SDL_Init : %s", SDL_GetError());
        return -1;
    }

    if (TTF_Init() == -1) {
        SDL_Log("Erreur TTF_Init : %s", TTF_GetError());
        return -1;
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        SDL_Log(" Erreur Mix_OpenAudio : %s", Mix_GetError());
    }

    window = SDL_CreateWindow("T0D0L1ST by ALIP",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              WINDOW_WIDTH, WINDOW_HEIGHT,
                              0);
    if (!window) return -1;

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) return -1;

        // Charger l'icône
    char *icon_path = NULL;
    SDL_asprintf(&icon_path, "%sassets/img/sad_girl.bmp", SDL_GetBasePath());
    SDL_Surface *icon_surface = SDL_LoadBMP(icon_path);
    SDL_free(icon_path);

    if (icon_surface) {
        SDL_SetWindowIcon(window, icon_surface);
        SDL_FreeSurface(icon_surface);
    } else {
        SDL_Log("Impossible de charger l'icône : %s", SDL_GetError());
    }



    // Musique menu
    char *music_path = NULL;
    SDL_asprintf(&music_path, "%sassets/soundtrack/Smenu1.mp3", SDL_GetBasePath());
    music = Mix_LoadMUS(music_path);
    SDL_free(music_path);

    if (music) {
        Mix_PlayMusic(music, -1);
    }

    // Fond
    char *bmp_path = NULL;
    SDL_asprintf(&bmp_path, "%sassets/img/lain2.bmp", SDL_GetBasePath());
    SDL_Surface *surface = SDL_LoadBMP(bmp_path);
    SDL_free(bmp_path);
    if (surface) {
        Menu = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
    }

    // Police
    char *font_path = NULL;
    SDL_asprintf(&font_path, "%sassets/fonts/arial.ttf", SDL_GetBasePath());
    police = TTF_OpenFont(font_path, 40);
    SDL_free(font_path);

    if (!police) return -1;

    // Textes
    texteIntro  = CreateTextTexture("Alip", Cmenu);
    texteIntro1  = CreateTextTexture("Vous présente : ", Cmenu);
    texteMenu   = CreateTextTexture("T0 D0 L15T ", Cmenu1);
    texteMenu1  = CreateTextTexture("Faites un choix", Cmenu);
    texteChoix1 = CreateTextTexture("1. Ajouter une tâche", Cmenu2);
    texteChoix2 = CreateTextTexture("2. Afficher les tâches", Cmenu2);
    texteChoix3 = CreateTextTexture("3. Supprimer une tâche", Cmenu2);
    texteChoix4 = CreateTextTexture("4. Quitter...", Cmenu1);

    menuState = STATE_INTRO1;
    introStart = SDL_GetTicks();

    // gif
    LoadGifFrames(renderer, gif1Frames, NUM_FRAMES1, "assets/gif/poop");
    LoadGifFrames(renderer, gif2Frames, NUM_FRAMES2, "assets/gif/tvmoi");
    LoadGifFrames(renderer, gif3Frames, NUM_FRAMES3, "assets/gif/slab1");
    LoadGifFrames(renderer, gif4Frames, NUM_FRAMES4, "assets/gif/horror1");

      // Charger les tâches sauvegardées
    chargerTaches(&listeTaches, "tasks.txt");

    return 0;
}

/********************************************************************************/

void HandleEvents(int* running) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) *running = 0;

        // === SAISIE (CHOIX 1) ===
        if (menuState == STATE_CHOIX1) {
            if (event.type == SDL_TEXTINPUT) {
                size_t len = strlen(inputBuffer);
                size_t add = strlen(event.text.text);
                if (len + add < sizeof(inputBuffer) - 1) {
                    strcat(inputBuffer, event.text.text);
                    inputPos = (int)strlen(inputBuffer);
                }
                continue; // bloque propagation
            }
            else if (event.type == SDL_KEYDOWN) {
                SDL_Keycode k = event.key.keysym.sym;

                if (k == SDLK_BACKSPACE && inputPos > 0) {
                    inputBuffer[--inputPos] = '\0';
                }
                else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && inputPos > 0) {
                    ajouterTacheSDL(&listeTaches, inputBuffer, "A faire");
                    sauvegarderTaches(listeTaches, "tasks.txt");

                    inputBuffer[0] = '\0';
                    inputPos = 0;
                    if (saisieActive) { SDL_StopTextInput(); saisieActive = 0; }

                    menuState = STATE_MENU;
                    PlayMusic("assets/soundtrack/Smenu1.mp3", -1);
                    musicMenuOn = 1;
                }
                continue; // bloque touches globales (dont M ici)
            }
        }

        // === SUPPRESSION (CHOIX 2) ===
            if (menuState == STATE_CHOIX3 && event.type == SDL_KEYDOWN) {
                SDL_Keycode k = event.key.keysym.sym;
                if (k >= SDLK_1 && k <= SDLK_9) {
                    int numero = k - SDLK_0;
                    supprimerTacheSDL(&listeTaches, numero);
                    sauvegarderTaches(listeTaches, "tasks.txt");

                    menuState = STATE_MENU;
                    PlayMusic("assets/soundtrack/Smenu1.mp3", -1);
                    musicMenuOn = 1;
                }
                continue; //PAS de continue ici → laisse passer au bloc global
            }


        // === AFFICHAGE (CHOIX 3) ===
        if (menuState == STATE_CHOIX2 && event.type == SDL_KEYDOWN) {
            SDL_Keycode k = event.key.keysym.sym;
            if (k == SDLK_m) {
                menuState = STATE_MENU;

                Mix_HaltMusic();
                if (music) { Mix_FreeMusic(music); music = NULL; }
                PlayMusic("assets/soundtrack/Smenu1.mp3", -1);

                musicMenuOn = 1;
                musicAddOn = 0;
                musicDeleteOn = 0;
                musicViewOn = 0;
            }
            continue;
        }

 // --- événements généraux ---
        if (event.type == SDL_QUIT) *running = 0;

        if (event.type == SDL_KEYDOWN) {
            SDL_Keycode k = event.key.keysym.sym;

            // Bloquer les raccourcis globaux si on est en saisie
            if (menuState == STATE_CHOIX1 && saisieActive) {
                if (k != SDLK_RETURN && k != SDLK_KP_ENTER &&
                    k != SDLK_BACKSPACE && k != SDLK_ESCAPE) {
                    continue; // ignore toutes les autres touches
                }
            }

            if (k == SDLK_ESCAPE) *running = 0;

            // retour direct au menu avec "m"
            if (k == SDLK_m) {
                menuState = STATE_MENU;
                if (saisieActive) { SDL_StopTextInput(); saisieActive = 0; }
                PlayMusic("assets/soundtrack/Smenu1.mp3", -1);
                musicMenuOn = 1;
            }

            if (menuState == STATE_INTRO1 && k == SDLK_SPACE) {
                menuState = STATE_INTRO2;
            }
            else if (menuState == STATE_INTRO2 && k == SDLK_SPACE) {
                menuState = STATE_MENU;
            }
            else if (menuState == STATE_MENU) {
                if (k == SDLK_1) {
                    menuState = STATE_CHOIX1;
                    choix1Start = SDL_GetTicks();

                    Mix_HaltMusic();
                    if (music) { Mix_FreeMusic(music); music = NULL; }
                    musicMenuOn = 0;

                    PlayMusic("assets/soundtrack/japan.mp3", -1);
                    musicElevator1On = 1;

                    // activer la saisie
                    inputBuffer[0] = '\0';
                    inputPos = 0;
                    if (!saisieActive) {
                        SDL_StartTextInput();
                        saisieActive = 1;
                    }
                }
                else if (k == SDLK_2) {
                    menuState = STATE_CHOIX2;
                    choix2Start = SDL_GetTicks();
                }
                else if (k == SDLK_3) {
                    menuState = STATE_CHOIX3;
                    choix3Start = SDL_GetTicks();
                }
                else if (k == SDLK_4) {
                    menuState = STATE_QUIT;
                    choix4Start = SDL_GetTicks();
                }
            }
        }
    }
}

void Render() {
    SDL_SetRenderDrawColor(renderer, 33, 33, 33, 255);
    SDL_RenderClear(renderer);

    if (Menu) {
        SDL_Rect dst = {0, 0, WINDOW_WIDTH, WINDOW_HEIGHT};
        SDL_RenderCopy(renderer, Menu, NULL, &dst);
    }

    if (menuState == STATE_INTRO1) {
            if (SDL_GetTicks() - introStart < 3000) { // 3 sec
                SDL_Rect dst = {100, 50, 400, 80};
                SDL_RenderCopy(renderer, texteIntro, NULL, &dst);
            } else {
                menuState = STATE_INTRO2;
                introStart = SDL_GetTicks(); // reset timer
            }
        }

        else if (menuState == STATE_INTRO2) {
            if (SDL_GetTicks() - introStart < 3000) { // encore 3 sec
                SDL_Rect dst = {100, 50, 400, 80};
                SDL_RenderCopy(renderer, texteIntro1, NULL, &dst);
            } else {
                menuState = STATE_MENU;
            }
        }


    else if (menuState == STATE_MENU) {
        if (texteMenu) {
            SDL_Rect dst = {10, 10, 300, 60};
            SDL_RenderCopy(renderer, texteMenu, NULL, &dst);
        }
        if (texteMenu1){
            SDL_Rect dst = {20, 70, 300, 60};
            SDL_RenderCopy(renderer, texteMenu1, NULL, &dst);
        }
        if (texteChoix1) {
            SDL_Rect dst = {100, 130, 400, 50};
            SDL_RenderCopy(renderer, texteChoix1, NULL, &dst);
        }
        if (texteChoix2) {
            SDL_Rect dst = {100, 180, 400, 50};
            SDL_RenderCopy(renderer, texteChoix2, NULL, &dst);
        }
        if (texteChoix3) {
            SDL_Rect dst = {100, 230, 400, 50};
            SDL_RenderCopy(renderer, texteChoix3, NULL, &dst);
        }
        if (texteChoix4) {
            SDL_Rect dst = {400, 350, 200, 60};
            SDL_RenderCopy(renderer, texteChoix4, NULL, &dst);
        }
    }

//selection du choix 1 pour ajouter des taches
   else if (menuState == STATE_CHOIX1) {
    Uint32 elapsed = (SDL_GetTicks() - choix1Start) / 1000; // secondes écoulées

    if (elapsed < 3) {
        // Étape 1 : message d'intro pendant 3 secondes
        SDL_Surface* s1 = TTF_RenderUTF8_Solid(police, "Vous avez choisi de créer une tâche...", Cmenu);
        SDL_Texture* t1 = SDL_CreateTextureFromSurface(renderer, s1);
        SDL_FreeSurface(s1);
        SDL_Rect r1 = {20, 90, 400, 60};
        SDL_RenderCopy(renderer, t1, NULL, &r1);
        SDL_DestroyTexture(t1);

        SDL_Surface* s2 = TTF_RenderUTF8_Solid(police, "Bon choix.", Cmenu1);
        SDL_Texture* t2 = SDL_CreateTextureFromSurface(renderer, s2);
        SDL_FreeSurface(s2);
        SDL_Rect r2 = {400, 350, 200, 60};
        SDL_RenderCopy(renderer, t2, NULL, &r2);
        SDL_DestroyTexture(t2);
    }
    else if (elapsed < 8) {
        // Étape 2 : gif pendant 5 secondes
        PlayGif(renderer, gif1Frames, NUM_FRAMES1, choix1Start + INTRO_TIME * 1000);
    }
    else {
        // Étape 3 : saisie de la tâche

        // musique (si pas déjà lancée)
        if (musicElevator1On) {
            Mix_HaltMusic();
            musicElevator1On = 0;
        }
        if (!musicAddOn) {
            char *music_path = NULL;
            SDL_asprintf(&music_path, "%sassets/soundtrack/add_task.mp3", SDL_GetBasePath());
            if (music) { Mix_FreeMusic(music); music = NULL; }
            music = Mix_LoadMUS(music_path);
            SDL_free(music_path);
            if (music) Mix_PlayMusic(music, -1);
            musicAddOn = 1;
        }

        // fond
        char *img_path = NULL;
        SDL_asprintf(&img_path, "%sassets/img/fond1.bmp", SDL_GetBasePath());
        SDL_Surface* bg = SDL_LoadBMP(img_path);
        SDL_free(img_path);
        if (bg) {
            SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, bg);
            SDL_FreeSurface(bg);
            SDL_RenderCopy(renderer, tex, NULL, NULL);
            SDL_DestroyTexture(tex);
        }

        // titre
        SDL_Surface* sTitre = TTF_RenderUTF8_Solid(police, "Ajouter une tâche hihi :", Cmenu);
        SDL_Texture* tTitre = SDL_CreateTextureFromSurface(renderer, sTitre);
        SDL_FreeSurface(sTitre);
        SDL_Rect rTitre = {100, 50, 400, 60};
        SDL_RenderCopy(renderer, tTitre, NULL, &rTitre);
        SDL_DestroyTexture(tTitre);

        // texte saisi ou placeholder
        const char* toShow = (inputBuffer[0] ? inputBuffer : "Tapez votre tâche :");
        SDL_Color col = inputBuffer[0] ? orange2 : rouge;

        SDL_Surface* sInput = TTF_RenderUTF8_Solid(police, toShow, col);
        SDL_Texture* tInput = SDL_CreateTextureFromSurface(renderer, sInput);
        SDL_FreeSurface(sInput);
        SDL_Rect rInput = {80, 200, 500, 50};
        SDL_RenderCopy(renderer, tInput, NULL, &rInput);
        SDL_DestroyTexture(tInput);
    }
}

//choix numéro DEUX pour supprimer les tachesd
else if (menuState == STATE_CHOIX3) {
    Uint32 elapsed = (SDL_GetTicks() - choix2Start) / 1000;

    if (elapsed < INTRO_TIME) {
        // Texte pendant 3 sec
        SDL_Surface* surface1 = TTF_RenderUTF8_Solid(police, "Vous avez choisi de supprimer une tâche...", Cmenu1);
        SDL_Texture* texte1 = SDL_CreateTextureFromSurface(renderer, surface1);
        SDL_FreeSurface(surface1);
        SDL_Rect dst1 = {20, 90, 600, 50};
        SDL_RenderCopy(renderer, texte1, NULL, &dst1);
        SDL_DestroyTexture(texte1);

        // Musique sybau (intro)
        if (!musicDeleteOn) {
            char *music_path = NULL;
            SDL_asprintf(&music_path, "%sassets/soundtrack/sybau.mp3", SDL_GetBasePath());
            if (music) { Mix_FreeMusic(music); music = NULL; }
            music = Mix_LoadMUS(music_path);
            SDL_free(music_path);
            if (music) Mix_PlayMusic(music, -1);
            musicDeleteOn = 1;
        }
    }
    else if (elapsed < INTRO_TIME + GIF_TIME) {
        // GIF + sybau continue
        PlayGif(renderer, gif2Frames, NUM_FRAMES2, choix2Start + INTRO_TIME * 1000);
    }
    else {
        //stop sybau → lancer SmenuSolo.mp3
        if (musicDeleteOn) {
            Mix_HaltMusic();
            if (music) { Mix_FreeMusic(music); music = NULL; }
            char *music_path = NULL;
            SDL_asprintf(&music_path, "%sassets/soundtrack/SmenuSolo.mp3", SDL_GetBasePath());
            music = Mix_LoadMUS(music_path);
            SDL_free(music_path);
            if (music) Mix_PlayMusic(music, -1);
            musicDeleteOn = 0;
        }

        // Fond
        char *img_path = NULL;
        SDL_asprintf(&img_path, "%sassets/img/lain.bmp", SDL_GetBasePath());
        SDL_Surface* newSurface = SDL_LoadBMP(img_path);
        SDL_free(img_path);

        if (newSurface) {
            SDL_Texture* newTex = SDL_CreateTextureFromSurface(renderer, newSurface);
            SDL_FreeSurface(newSurface);
            SDL_RenderCopy(renderer, newTex, NULL, NULL);
            SDL_DestroyTexture(newTex);
        }

        // Instructions
        SDL_Surface* surface3 = TTF_RenderUTF8_Solid(police, "Appuyez sur le numero de la tache à supprimer :", rouge);
        SDL_Texture* texte3 = SDL_CreateTextureFromSurface(renderer, surface3);
        SDL_FreeSurface(surface3);
        SDL_Rect dst3 = {50, 20, 550, 40};
        SDL_RenderCopy(renderer, texte3, NULL, &dst3);
        SDL_DestroyTexture(texte3);

        // === Affichage des tâches existantes ===
        Tache* tmp = listeTaches;
        int y = 80;
        while (tmp) {
            char buffer[512];
            snprintf(buffer, sizeof(buffer), "%d. %s [%s]", tmp->numero, tmp->description, tmp->etat);

            SDL_Surface* s = TTF_RenderUTF8_Solid(police, buffer, orange2);
            SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, s);
            SDL_FreeSurface(s);
            SDL_Rect dst = {50, y, 500, 40};
            SDL_RenderCopy(renderer, t, NULL, &dst);
            SDL_DestroyTexture(t);

            y += 50;
            tmp = tmp->suivant;
        }

        // Cas aucune tâche
        if (!listeTaches) {
            SDL_Surface* s = TTF_RenderUTF8_Solid(police, "Aucune tâche à supprimer.", rouge);
            SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, s);
            SDL_FreeSurface(s);
            SDL_Rect dst = {100, 200, 400, 40};
            SDL_RenderCopy(renderer, t, NULL, &dst);
            SDL_DestroyTexture(t);
            }
        }
    }

else if (menuState == STATE_CHOIX2) {
    Uint32 elapsed = (SDL_GetTicks() - choix3Start) / 1000;

    if (elapsed < INTRO_TIME) {
        SDL_Surface* s = TTF_RenderUTF8_Solid(police, "Chargement de vos tâches...", Cmenu1);
        SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, s);
        SDL_FreeSurface(s);
        SDL_Rect dst = {100, 50, 400, 80};
        SDL_RenderCopy(renderer, t, NULL, &dst);
        SDL_DestroyTexture(t);
    if (!musicDeleteOn) {
            char *music_path = NULL;
            SDL_asprintf(&music_path, "%sassets/soundtrack/glitch2.mp3", SDL_GetBasePath());
            if (music) { Mix_FreeMusic(music); music = NULL; }
            music = Mix_LoadMUS(music_path);
            SDL_free(music_path);
            if (music) Mix_PlayMusic(music, -1);
            musicDeleteOn = 1;
        }
    }
    else if (elapsed < INTRO_TIME + 3) {
        PlayGif(renderer, gif3Frames, NUM_FRAMES3, choix3Start + INTRO_TIME * 1000);
    }
    else {
        if (musicDeleteOn) {
            Mix_HaltMusic();
            if (music) { Mix_FreeMusic(music); music = NULL; }
            char *music_path = NULL;
            SDL_asprintf(&music_path, "%sassets/soundtrack/you.mp3", SDL_GetBasePath());
            music = Mix_LoadMUS(music_path);
            SDL_free(music_path);
            if (music) Mix_PlayMusic(music, -1);
            musicDeleteOn = 0;
        }

        // --- fond ---
        char *img_path = NULL;
        SDL_asprintf(&img_path, "%sassets/img/plane.bmp", SDL_GetBasePath());
        SDL_Surface* bg = SDL_LoadBMP(img_path);
        SDL_free(img_path);
        if (bg) {
            SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, bg);
            SDL_FreeSurface(bg);
            SDL_RenderCopy(renderer, tex, NULL, NULL);
            SDL_DestroyTexture(tex);
        }

        // --- Charger et afficher les tâches ---
        chargerTaches(&listeTaches, "tasks.txt");
        if (listeTaches) {
            afficherTachesSDL(listeTaches, renderer, police, orange);
        } else {
            SDL_Surface* s = TTF_RenderUTF8_Solid(police, "Aucune tâche enregistrée.", rouge);
            SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, s);
            SDL_FreeSurface(s);
            SDL_Rect dst = {100, 50, 400, 70};
            SDL_RenderCopy(renderer, t, NULL, &dst);
            SDL_DestroyTexture(t);
            }
        }
    }
    else if (menuState == STATE_QUIT) {
    Uint32 elapsed = (SDL_GetTicks() - choix4Start) / 1000;

    if (elapsed < INTRO_TIME) {
        SDL_Surface* s = TTF_RenderUTF8_Solid(police, "Fermeture du programme...", rouge);
        SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, s);
        SDL_FreeSurface(s);
        SDL_Rect dst = {100, 50, 400, 50};
        SDL_RenderCopy(renderer, t, NULL, &dst);
        SDL_DestroyTexture(t);

        PlayMusic("assets/soundtrack/glitch.mp3", -1);
    }
    else if (elapsed < INTRO_TIME + GIF_TIME) {
        PlayGif(renderer, gif4Frames, NUM_FRAMES4, choix4Start + INTRO_TIME * 1000);
    }
    else {
        PlayMusic("assets/soundtrack/miku_bye.mp3", -1);
        SDL_Surface* s = TTF_RenderUTF8_Solid(police, "4D105 ;\)", rouge);
        SDL_Texture* t = SDL_CreateTextureFromSurface(renderer, s);
        SDL_FreeSurface(s);
        SDL_Rect dst = {400, 350, 200, 60};
        SDL_RenderCopy(renderer, t, NULL, &dst);
        SDL_DestroyTexture(t);

        SDL_RenderPresent(renderer);
        SDL_Delay(1500); // attendre 3s
        exit(0); // fermer proprement
    }
}
    SDL_RenderPresent(renderer);
}


/********************************************************************************/

void Cleanup() {
    FreeGifFrames();
    if (music) Mix_FreeMusic(music);
    Mix_CloseAudio();
    if (texteIntro) SDL_DestroyTexture(texteIntro);
    if (texteMenu) SDL_DestroyTexture(texteMenu);
    if (texteChoix1) SDL_DestroyTexture(texteChoix1);
    if (texteChoix2) SDL_DestroyTexture(texteChoix2);
    if (texteChoix3) SDL_DestroyTexture(texteChoix3);
    if (texteChoix4) SDL_DestroyTexture(texteChoix4);
    if (Menu) SDL_DestroyTexture(Menu);
    if (police) TTF_CloseFont(police);
    TTF_Quit();
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
}

/********************************************************************************/

int main(int argc, char* argv[]) {
    if (InitApp() < 0) return -1;

    int running = 1;
    while (running) {
        HandleEvents(&running);
        Render();
        SDL_Delay(16); // ~60 FPS
    }

    Cleanup();
    return 0;
}
