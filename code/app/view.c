/**
 * @file view.c
 * @brief Frame snapshots, effect dispatch and result timing.
 *
 * @details Copies live state before rendering and delivers each new impact once.
 * Accumulates board tick differences to maintain the effects clock
 * across 16-bit timer wraparound.
 *
 * @note Developed with OpenAI Codex assistance. See docs/contributions.md.
 */
#include "view.h"
#include "../display/renderer.h"

#define GAME_FRAME_MS 40u /**< Target display interval in ms. Results can bypass this delay. */

#if GAME_ROUND_MS == 0 || GAME_ROUND_MS >= 65536UL || GAME_STEP_MS == 0 || GAME_FRAME_MS == 0
#error Timing intervals must fit the wrapping board clock and be nonzero.
#endif
#if GAME_SHIP_SIZE != 48 || GAME_BULLET_SIZE != 8 || GAME_MAX_BULLETS != RENDERER_SHOTS
#error Keep the game and renderer dimensions in sync.
#endif
#if GAME_HIT_DAMAGE != 25 || RENDERER_MAX_HEARTS != 4 || GAME_MAX_HP != 100
#error Each heart represents one 25 HP hit.
#endif

static RendererFrame frame;
static Spark impacts[GAME_MAX_BULLETS];
static unsigned seen_clashes;
static uint16_t last_frame;
static uint32_t elapsed, result_time;
static bool painted, result_requested;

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
    unsigned i, j, count = game->clashes - seen_clashes;
    /* A slow frame can only recover events still in the ring. */
    frame.seconds = (uint8_t)game->seconds;
    for (i = 0; i < 2; ++i)
    {
        RendererPlayer *p = &frame.players[i];
        p->x = game->p[i].x;
        p->y = game->p[i].y;
        p->hearts = (uint8_t)(game->p[i].hp / GAME_HIT_DAMAGE);
        p->energy = (uint8_t)game->p[i].energy;
        for (j = 0; j < GAME_MAX_BULLETS; ++j)
        {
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
    unsigned i;
    for (i = 0; i < 2; ++i)
    {
        const RendererPlayer *p = &frame.players[i];
        if (!p->hearts)
            Renderer_DestroyShip(i + 1, p->x, p->y, elapsed);
    }
    result_requested = true;
    result_time = elapsed;
    Renderer_ShowResult(result == P1_WIN ? RENDERER_P1_WIN
                                         : result == P2_WIN ? RENDERER_P2_WIN : RENDERER_DRAW);
}

bool view_tick(const Game *live, uint16_t now)
{
    uint16_t age = (uint16_t)(now - last_frame);
    Result result = live->result;
    if (painted && age < GAME_FRAME_MS && (result_requested || result == PLAY))
        return result_requested && Renderer_ResultVisible();

    /* Accumulate wrapping clock deltas even if a result stays up for minutes. */
    elapsed = painted ? elapsed + age : (uint16_t)(now - live->start);
    last_frame = now;
    painted = true;
    if (!result_requested)
    {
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
