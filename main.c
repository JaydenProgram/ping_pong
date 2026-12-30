/*
  Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely.
*/
#include "SDL3/SDL_init.h"
#include "SDL3/SDL_keyboard.h"
#include "SDL3/SDL_keycode.h"
#include "SDL3/SDL_log.h"
#include "SDL3/SDL_pixels.h"
#include "SDL3/SDL_rect.h"
#include "SDL3/SDL_render.h"
#include "SDL3/SDL_scancode.h"
#include "SDL3/SDL_stdinc.h"
#include "SDL3/SDL_timer.h"
#include "SDL3/SDL_video.h"
#include <stdint.h>
#include <time.h>
#define SDL_MAIN_USE_CALLBACKS 1  /* use the callbacks instead of main() */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#define PONG_HEIGHT 600
#define PONG_WIDTH 600

#define PlAYER_HEIGHT 48
#define PLAYER_WIDTH 10

#define BALL_SIZE 10

static Uint64 last_time = 0;

typedef enum 
{
    MOVE_DIR_UP,
    MOVE_DIR_DOWN,
    MOVE_DIR_LEFT,
    MOVE_DIR_RIGHT
} MoveDir;

typedef struct
{
    float p1_xpos, p1_ypos;
    float p2_xpos, p2_ypos;
    float p1_width, p1_height;
    float p2_width, p2_height;

    float ball_xpos, ball_ypos;
    float ball_xvel, ball_yvel;

    bool game_over;

} PongContext;

typedef struct
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    PongContext pong_ctx;

} AppState;

static void set_rect_xy(SDL_FRect *r, short x, short y)
{
    r->x = (float) x;
    r->y = (float) y;
}

void pong_initialize(PongContext *ctx)
{
    ctx->p1_xpos = (float) 0;
    ctx->p2_xpos = (float) PONG_WIDTH - PLAYER_WIDTH;

    ctx->p1_ypos = ctx->p2_ypos = (float) (PONG_HEIGHT / 2.0) - (PlAYER_HEIGHT / 2.0);
    
    ctx->p1_width = ctx->p2_width = (float) PLAYER_WIDTH;
    ctx->p1_height = ctx->p2_height = (float) PlAYER_HEIGHT;

    ctx->ball_xpos = (float) PONG_WIDTH / 2;
    ctx->ball_ypos = (float) PONG_HEIGHT / 2;
    SDL_srand(0);
    ctx->ball_xvel = SDL_rand(2) == 1 ? -1 : 1;
    ctx->ball_yvel = SDL_rand(2) == 1 ? -1 : 1;

    ctx->game_over = false;
}

/* This function runs once at startup. */
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{

    AppState *as = (AppState *)SDL_calloc(1, sizeof(AppState));
    if (!as)
    {
        return SDL_APP_FAILURE;
    }

    *appstate = as;

    /* Create the window */
    if (!SDL_CreateWindowAndRenderer("Ping Pong", PONG_WIDTH, PONG_HEIGHT, SDL_WINDOW_RESIZABLE, &as->window, &as->renderer)) {
        SDL_Log("Couldn't create window and renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    pong_initialize(&as->pong_ctx);
    last_time = SDL_GetTicks();       
    return SDL_APP_CONTINUE;
}

void move_p1(PongContext *ctx, MoveDir move_dir, float dt)
{
    switch (move_dir) {
    case MOVE_DIR_UP:
        if (ctx->p1_ypos > 0)
        {
          ctx->p1_ypos -= 400 * dt;
        }
       break;
    case MOVE_DIR_DOWN:
        if (ctx->p1_ypos < (PONG_HEIGHT - PlAYER_HEIGHT))
        {
          ctx->p1_ypos += 400 * dt;
        }
        break;
    default:
        break;
    }
}

void move_p2(PongContext *ctx, MoveDir move_dir, float dt)
{
    switch (move_dir) {
    case MOVE_DIR_UP:
        if(ctx->p2_ypos > 0)
        {
          ctx->p2_ypos -= 400 * dt;
        }
        break;
    case MOVE_DIR_DOWN:
        if (ctx->p2_ypos < (PONG_HEIGHT - PlAYER_HEIGHT))
        {
          ctx->p2_ypos += 400 * dt;
        }
        break;
    default:
        break;
    }
}

void move_ball(PongContext *ctx, SDL_FRect ball_rect, SDL_FRect p1_rect, SDL_FRect p2_rect, float dt)
{

  if (ctx->ball_xpos <= -BALL_SIZE || ctx->ball_xpos >= PONG_WIDTH)
  {
    ctx->game_over = true;
  }
  
  if (ctx->ball_ypos <= 0 || ctx->ball_ypos >= (PONG_HEIGHT - BALL_SIZE))
  {
    ctx->ball_yvel = -ctx->ball_yvel;
  }

  if (SDL_HasRectIntersectionFloat(&ball_rect, &p1_rect) || SDL_HasRectIntersectionFloat(&ball_rect, &p2_rect))
  {
    ctx->ball_xvel = -ctx->ball_xvel;
  }

  ctx->ball_xpos += ctx->ball_xvel * 200 * dt;
  ctx->ball_ypos += ctx->ball_yvel * 200 * dt;
}

static SDL_AppResult handle_key_event(PongContext *ctx, SDL_Keycode key_code) 
{
    switch (key_code) {
        #ifndef SDL_PLATFORM_EMSCRIPTEN
            /* Quit */
            case SDLK_ESCAPE:
            case SDLK_Q:
                return SDL_APP_SUCCESS;
        #endif
        case SDLK_RETURN:
          if (ctx->game_over == true) pong_initialize(ctx);
        default:
            break;
    }
    
    return SDL_APP_SUCCESS;
}

/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    PongContext *ctx = &((AppState *)appstate)->pong_ctx;

    switch (event->type) {
        case SDL_EVENT_QUIT:
            return SDL_APP_SUCCESS;
        case SDL_EVENT_KEY_DOWN:
            handle_key_event(ctx, event->key.key);
            break;
        default:
            break;
    }
    return SDL_APP_CONTINUE;
}

/* This function runs once per frame, and is the heart of the program. */
SDL_AppResult SDL_AppIterate(void *appstate)
{
    AppState *as = (AppState *)appstate;
    PongContext *ctx = &as->pong_ctx;
    SDL_FRect p1_rect;
    SDL_FRect p2_rect;
    SDL_FRect ball_rect;
    const bool *keys = SDL_GetKeyboardState(((void *)0));
    const Uint64 now = SDL_GetTicks();
    const char *msg = "Game over! Press Enter to continue";
    float x = (PONG_WIDTH - SDL_strlen(msg) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE) / 2.0f;
    float y = (PONG_HEIGHT - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE) / 2.0f;
    const float dt = ((float) (now - last_time)) / 1000.0f;

    if (!appstate)
    {
        return SDL_APP_FAILURE;
    }

    

    SDL_SetRenderDrawColor(as->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(as->renderer);

    SDL_SetRenderDrawColor(as->renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    p1_rect.w = p2_rect.w = PLAYER_WIDTH;
    p1_rect.h = p2_rect.h = PlAYER_HEIGHT;

    set_rect_xy(&p1_rect, ctx->p1_xpos, ctx->p1_ypos);
    set_rect_xy(&p2_rect, ctx->p2_xpos, ctx->p2_ypos);

    ball_rect.w = ball_rect.h = BALL_SIZE;
    set_rect_xy(&ball_rect, ctx->ball_xpos, ctx->ball_ypos);

    if (!ctx->game_over)
    {
      if (keys[SDL_SCANCODE_W]==true)
      {
          move_p1(ctx, MOVE_DIR_UP, dt);
      } else if (keys[SDL_SCANCODE_S]==true)
      {
          move_p1(ctx, MOVE_DIR_DOWN, dt);
      }

      if (keys[SDL_SCANCODE_UP]==true)
      {
          move_p2(ctx, MOVE_DIR_UP, dt);
      } else if (keys[SDL_SCANCODE_DOWN]==true)
      {
          move_p2(ctx, MOVE_DIR_DOWN, dt);
      }
      move_ball(ctx, ball_rect, p1_rect, p2_rect, dt);
    } else {
      SDL_RenderDebugText(as->renderer, x, y, msg);
    }

    SDL_RenderFillRect(as->renderer, &p1_rect);
    SDL_RenderFillRect(as->renderer, &p2_rect);
    SDL_RenderFillRect(as->renderer, &ball_rect);

    SDL_RenderPresent(as->renderer);

    last_time = now;

    return SDL_APP_CONTINUE;
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
}
