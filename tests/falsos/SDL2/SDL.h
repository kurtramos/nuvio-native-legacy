// O minimo do SDL para os testes que compilam uma tela sem o SDL instalado (teclado_campos, texto_cru, ltmenu).
#pragma once
#include <stdint.h>
typedef uint8_t Uint8; typedef uint16_t Uint16; typedef uint32_t Uint32; typedef uint64_t Uint64;
typedef int32_t Sint32; typedef int64_t Sint64; typedef int SDL_Keycode; typedef int SDL_bool;
#define SDL_TEXTEDITINGEVENT_TEXT_SIZE 32
typedef struct SDL_Window SDL_Window;
typedef struct { int scancode; SDL_Keycode sym; } SDL_Keysym;
typedef struct { Uint32 type; Uint8 repeat; SDL_Keysym keysym; } SDL_KeyboardEvent;
typedef struct { Uint32 type; char text[32]; } SDL_TextInputEvent;
typedef union { Uint32 type; SDL_KeyboardEvent key; SDL_TextInputEvent text; } SDL_Event;
enum { SDL_KEYDOWN = 0x300, SDL_KEYUP, SDL_TEXTEDITING, SDL_TEXTINPUT };
enum { SDLK_BACKSPACE = 8, SDLK_RETURN = 13, SDLK_ESCAPE = 27, SDLK_SPACE = 32, SDLK_DELETE = 127,
       SDLK_UP = 1000, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_KP_ENTER, SDLK_AC_BACK, SDLK_HOME,
       SDLK_END, SDLK_PAGEUP, SDLK_PAGEDOWN, SDLK_MENU, SDLK_APPLICATION, SDLK_F10, SDLK_PAUSE,
       SDLK_AUDIOPLAY };
Uint32 SDL_GetTicks(void);
