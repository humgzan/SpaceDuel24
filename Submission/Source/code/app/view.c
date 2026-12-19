/**
 * @file view.c
 * @brief Capture stable frames and schedule effects during LCD transfers.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Game logic: Jason Zhang. Initial integration: Justin Xu.
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Space Duel 24 game, board, input, display and audio APIs.
 */

#include "view.h"
#include "../display/renderer.h"

#define GAME_FRAME_MS 40u /**< Frame target in ms. */

/* Check timing, object sizes and health scales at build time. */
#if GAME_ROUND_MS == 0 || GAME_ROUND_MS >= 65536UL || GAME_STEP_MS == 0 || GAME_FRAME_MS == 0
#error Timing intervals must fit the wrapping board clock and be nonzero.
#endif
#if GAME_SHIP_SIZE != 48 || GAME_BULLET_SIZE != 8 || GAME_MAX_BULLETS != RENDERER_SHOTS
#error Keep the game and renderer dimensions in sync.
#endif
#if GAME_HIT_DAMAGE != 25 || RENDERER_MAX_HEARTS != 4 || GAME_MAX_HP != 100
#error Each heart represents one 25 HP hit.
#endif

/* Keep a frozen frame and its new impact centers across LCD callbacks. */
static RendererFrame frame;
static Spark impacts[GAME_MAX_BULLETS];
static unsigned seen_clashes;  /* Clashes already sent to the renderer. */
static uint16_t last_frame;  /* Last frame tick in ms. */

/* Effects clock and result start in ms. */
static uint32_t elapsed, result_time;
static bool painted, result_requested;  /* First frame and result flags. */

/* Reset frame timing and clear the old result before the next round. */
void view_begin(void)
{
    /* main initializes the first screen. Clear later rounds before the
     * game clock starts so a full LCD redraw costs neither player time. */
    if (result_requested)
        Renderer_Init();
    result_requested = false;
    painted = false;
    seen_clashes = 0;
}

/**
 * @brief Freeze one display frame before an LCD callback can change the game.
 * @param[in] game Live state at the start of the frame.
 * @return Number of new impact centers copied, capped at the ring capacity.
 */
static unsigned snapshot(const Game *game)
{
    /* Track player i, slot j and the number of new impacts since the last
     * frame. */
    unsigned i, j, count = game->clashes - seen_clashes;
    /* A slow frame can only recover events still in the ring. */
    frame.seconds = (uint8_t)game->seconds;
    for (i = 0; i < 2; ++i)
    {
        /* Destination ship in the frame. */
        RendererPlayer *p = &frame.players[i];
        p->x = game->p[i].x;
        p->y = game->p[i].y;
        p->hearts = (uint8_t)(game->p[i].hp / GAME_HIT_DAMAGE);
        p->energy = (uint8_t)game->p[i].energy;
        /* Copy all slots. A gap can precede another active shot. */
        for (j = 0; j < GAME_MAX_BULLETS; ++j)
        {
            /* Source shot, active or idle. */
            const Bullet *b = &game->b[i][j];
            p->shots[j].x = b->x;
            p->shots[j].y = b->y;
            p->shots[j].active = game->result == PLAY && b->active;
        }
    }
    /* Each clash writes one slot. A spark can span multiple game steps,
     * but its display animation must start only once. */
    if (count > GAME_MAX_BULLETS)
        count = GAME_MAX_BULLETS;
    seen_clashes = game->clashes;
    for (j = 0; j < count; ++j)
        impacts[j] = game->spark[(seen_clashes - count + j) % GAME_MAX_BULLETS];
    return count;
}

/**
 * @brief Submit destruction effects and request the result banner once.
 * @param[in] result Final outcome associated with the captured frame.
 */
static void finish_round(Result result)
{
    unsigned i;  /* Index of each ship checked for destruction. */
    for (i = 0; i < 2; ++i)
    {
        const RendererPlayer *p = &frame.players[i];  /* Last ship position. */
        if (!p->hearts)
            Renderer_DestroyShip(i + 1, p->x, p->y, elapsed);
    }
    result_requested = true;
    result_time = elapsed;
    Renderer_ShowResult(result == P1_WIN ? RENDERER_P1_WIN
                                         : result == P2_WIN ? RENDERER_P2_WIN : RENDERER_DRAW);
}

/* Draw when due. Return true while the result is visible. */
bool view_tick(const Game *live, uint16_t now)
{
    uint16_t age = (uint16_t)(now - last_frame);  /* Frame age in ms. */
    Result result = live->result;  /* Outcome before LCD callbacks. */
    if (painted && age < GAME_FRAME_MS && (result_requested || result == PLAY))
        return result_requested && Renderer_ResultVisible();

    /* Accumulate tick deltas across wraps during long results. */
    elapsed = painted ? elapsed + age : (uint16_t)(now - live->start);
    last_frame = now;
    painted = true;
    if (!result_requested)
    {
        /* Capture the frame before drawing. Index j visits each new impact
         * once. */
        unsigned j, count = snapshot(live);
        Renderer_DrawFrame(&frame);
        if (result == PLAY)
            Renderer_UpdateBackground(elapsed);
        for (j = 0; j < count; ++j)
            Renderer_SpawnSpark(impacts[j].x, impacts[j].y, elapsed);
        if (result != PLAY)
            finish_round(result);
    }
    Renderer_UpdateEffects(elapsed);
    if (result_requested)
        Renderer_UpdateResult(elapsed - result_time);
    /* ShowResult defers the banner while sparks or explosions are active. */
    return result_requested && Renderer_ResultVisible();
}
