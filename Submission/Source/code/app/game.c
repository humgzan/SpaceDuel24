/**
 * @file game.c
 * @brief Resolve movement, firing and collisions for a 30 s round.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Game logic: Jason Zhang.
 * OpenAI Codex assisted with implementation and documentation.
 * Reference: Space Duel 24 game rules and two-player display layout.
 */

#include "game.h"
#include <string.h>

/* Reset the match at tick now (ms). The caller owns the game state. */
void game_init(Game *g, uint16_t now)
{
    int i;  /* Player index, bottom first. */
    memset(g, 0, sizeof(*g));
    g->start = g->last = now;
    g->seconds = GAME_ROUND_MS / 1000u;
    /* Place both ships at equal distances from their outer edges. */
    for (i = 0; i < 2; i++)
    {
        g->p[i].x = (GAME_FIELD_LEFT + GAME_FIELD_RIGHT - GAME_SHIP_SIZE) / 2;
        g->p[i].y = i == 0 ? GAME_FIELD_BOTTOM - GAME_SPAWN_INSET - GAME_SHIP_SIZE
                           : GAME_FIELD_TOP + GAME_SPAWN_INSET;
        g->p[i].energy = GAME_MAX_ENERGY;
        g->p[i].hp = GAME_MAX_HP;
    }
}

/**
 * @brief Clamp an integer to inclusive bounds.
 * @param n Candidate value.
 * @param low Minimum allowed value.
 * @param high Maximum allowed value.
 * @return The bounded value.
 */
static int limit(int n, int low, int high)
{
    if (n < low)
        return low;
    if (n > high)
        return high;
    return n;
}

/**
 * @brief Try to allocate a projectile at the ship nose.
 * @param[in,out] g Active match. Charge energy only after a slot is found.
 * @param[in] i Shooter index, 0 or 1.
 */
static void fire(Game *g, int i)
{
    Player *p = &g->p[i];  /* Shooter and energy account. */
    int k;  /* Candidate projectile slot. */
    if (p->energy < GAME_SHOT_COST)
        return;
    /* A full pool rejects the request without charging energy. */
    for (k = 0; k < GAME_MAX_BULLETS; k++)
    {
        Bullet *b = &g->b[i][k];  /* Slot to check for reuse. */
        if (b->active)
            continue;
        b->x = p->x + (GAME_SHIP_SIZE - GAME_BULLET_SIZE) / 2;
        b->y = i == 0 ? p->y - GAME_BULLET_SIZE : p->y + GAME_SHIP_SIZE;
        b->active = true;
        p->energy -= GAME_SHOT_COST;
        g->accepted[i]++;
        return;
    }
}

/**
 * @brief Resolve projectile pairs before checking hits on ships.
 * @param[in,out] g Match containing the current projectile positions.
 * @details Check both ships before declaring a winner so simultaneous lethal
 * hits produce a draw.
 */
static void collide(Game *g)
{
    int i, j;  /* Opposing shot indices, then shooter and shot. */
    for (i = 0; i < GAME_MAX_BULLETS; i++)
    {
        Bullet *a = &g->b[0][i];  /* Candidate P1 shot. */
        if (!a->active)
            continue;
        for (j = 0; j < GAME_MAX_BULLETS; j++)
        {
            Bullet *b = &g->b[1][j];  /* Opposing shot. */
            if (!b->active)
                continue;
            if (a->x < b->x + GAME_BULLET_SIZE && b->x < a->x + GAME_BULLET_SIZE &&
                a->y < b->y + GAME_BULLET_SIZE && b->y < a->y + GAME_BULLET_SIZE)
            {
                /* Record the impact center before releasing both shots. */
                Spark *s = &g->spark[g->clashes % GAME_MAX_BULLETS];
                s->x = (a->x + b->x + GAME_BULLET_SIZE) / 2;
                s->y = (a->y + b->y + GAME_BULLET_SIZE) / 2;
                g->clashes++;
                a->active = b->active = false;
                break;
            }
        }
    }
    /* Apply damage only from shots that survived the pair checks. */
    for (i = 0; i < 2; i++)
    {
        Player *target = &g->p[1 - i];  /* Ship opposite the shooter. */
        for (j = 0; j < GAME_MAX_BULLETS; j++)
        {
            Bullet *b = &g->b[i][j];  /* Remaining shot in this pool. */
            if (!b->active)
                continue;
            if (b->x < target->x + GAME_SHIP_SIZE && target->x < b->x + GAME_BULLET_SIZE &&
                b->y < target->y + GAME_SHIP_SIZE && target->y < b->y + GAME_BULLET_SIZE)
            {
                b->active = false;
                target->hp = limit(target->hp - GAME_HIT_DAMAGE, 0, GAME_MAX_HP);
                g->hits[i]++;
            }
        }
    }
    /* Both ships may have received lethal hits on this same substep. */
    if (!g->p[0].hp && !g->p[1].hp)
        g->result = PEACE;
    else if (!g->p[0].hp)
        g->result = P2_WIN;
    else if (!g->p[1].hp)
        g->result = P1_WIN;
}

/**
 * @brief Apply one movement, firing and regeneration step.
 * @param[in,out] g Active match.
 * @param[in,out] in Two player commands. Each fire request is consumed once.
 * @details Check collisions at spawn and after every pixel of projectile
 *     travel.
 */
static void step(Game *g, Input in[2])
{
    int i, k, d;  /* Player, shot slot and travel distance in pixels. */
    for (i = 0; i < 2; i++)
    {
        Player *p = &g->p[i];  /* Ship controlled by this input. */
        /* The entire ship must fit between top and bottom, in pixels. */
        int top = i == 0 ? GAME_FIELD_CENTER : GAME_FIELD_TOP;
        int bottom = i == 0 ? GAME_FIELD_BOTTOM : GAME_FIELD_CENTER;
        p->x = limit(p->x + in[i].x * GAME_PLAYER_SPEED / GAME_AXIS_MAX, GAME_FIELD_LEFT,
                     GAME_FIELD_RIGHT - GAME_SHIP_SIZE);
        p->y = limit(p->y + in[i].y * GAME_PLAYER_SPEED / GAME_AXIS_MAX, top,
                     bottom - GAME_SHIP_SIZE);
        if (in[i].fire)
            fire(g, i);
        in[i].fire = false;
        p->energy = limit(p->energy + GAME_ENERGY_REGEN, 0, GAME_MAX_ENERGY);
    }
    /* Test spawn positions before moving either projectile pool. */
    collide(g);
    /* Check each pixel so fast shots cannot cross unnoticed. */
    for (d = 0; d < GAME_BULLET_SPEED && g->result == PLAY; d++)
    {
        for (i = 0; i < 2; i++)
        {
            for (k = 0; k < GAME_MAX_BULLETS; k++)
            {
                /* Shot moving toward the other half. */
                Bullet *b = &g->b[i][k];
                if (!b->active)
                    continue;
                b->y += i == 0 ? -1 : 1;
                if (b->y < GAME_FIELD_TOP || b->y + GAME_BULLET_SIZE > GAME_FIELD_BOTTOM)
                    b->active = false;
            }
        }
        collide(g);
    }
}

/* Update the match at tick now (ms). A movement step consumes both fire
 * flags. */
void game_update(Game *g, uint16_t now, Input in[2])
{
    uint16_t elapsed = (uint16_t)(now - g->start);  /* Round age in ms. */
    if (g->result != PLAY)
        return;
    /* The deadline takes precedence over a pending movement step. */
    if (elapsed >= GAME_ROUND_MS)
    {
        g->seconds = 0;
        g->result = PEACE;
        return;
    }
    /* Round up so the last fraction of a second still displays 01. */
    g->seconds = (GAME_ROUND_MS - elapsed + 999u) / 1000u;
    /* Skip missed movement steps. The countdown follows elapsed time. */
    if ((uint16_t)(now - g->last) >= GAME_STEP_MS)
    {
        g->last = now;
        step(g, in);
    }
}
