/**
 * @file game.h
 * @brief Define match state, player commands and combat rules.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Game logic: Jason Zhang.
 * OpenAI Codex assisted with implementation and documentation.
 * Reference: Space Duel 24 game rules and two-player display layout.
 */

#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <stdbool.h>

/** @name Playfield limits in pixels, with exclusive right and bottom edges
 *  @{
 */
#define GAME_FIELD_LEFT 24         /**< First usable column after the HUD. */
#define GAME_FIELD_RIGHT 296       /**< First reserved column on the right. */
#define GAME_FIELD_TOP 28          /**< First usable row. */
#define GAME_FIELD_CENTER 240      /**< First row of the lower half. */
#define GAME_FIELD_BOTTOM 452      /**< First row reserved for the lower HUD. */
#define GAME_SPAWN_INSET 24        /**< Gap from the edge at spawn in px. */
#define GAME_PLAYER_SPEED 4        /**< Max pixels per axis per step. */
#define GAME_AXIS_MAX 100          /**< Maximum absolute input percentage. */
#define GAME_MAX_HP 100            /**< Initial health per player. */
#define GAME_MAX_ENERGY 100        /**< Initial energy and recharge ceiling. */
/** @} */

/** @name Round timing and combat rules
 *  @{
 */
#define GAME_ROUND_MS 30000u       /**< Round length in ms, below 65536. */
#define GAME_STEP_MS 20u           /**< Minimum time between steps in ms. */
#define GAME_SHOT_COST 25          /**< Cost per accepted shot. */
#define GAME_HIT_DAMAGE 25         /**< HP lost per hit, or one heart. */
#define GAME_ENERGY_REGEN 1        /**< Energy per step, capped at 100. */
/** @} */

/** @name Object capacity and geometry
 *  @{
 */
#define GAME_MAX_BULLETS 8         /**< Slots per ship and impact ring size. */
#define GAME_SHIP_SIZE 48          /**< Ship hitbox side in pixels. */
#define GAME_BULLET_SIZE 8         /**< Shot hitbox side in pixels. */
#define GAME_BULLET_SPEED 6        /**< Travel in single-pixel steps. */
/** @} */

/** @brief Outcome of the current round. */
typedef enum
{
    PLAY,   /**< The match accepts updates. */
    P1_WIN, /**< Only the bottom ship survived. */
    P2_WIN, /**< Only the top ship survived. */
    PEACE   /**< Time expired or both ships were destroyed together. */
} Result;

/**
 * @brief Stores the current state of one player.
 *
 * The position identifies the top-left corner of the ship.
 */
typedef struct
{
    int x;      /**< Horizontal position in pixels. */
    int y;      /**< Vertical position in pixels. */

    int hp;     /**< Remaining health, 0 to 100. */
    int energy; /**< Available firing energy, 0 to 100. */
} Player;

/** @brief One reusable projectile slot. Ignore coordinates when inactive. */
typedef struct
{
    int x;       /**< Left edge in pixels. */
    int y;       /**< Top edge in pixels. */
    bool active; /**< True while the shot participates in collision checks. */
} Bullet;

/** @brief Impact center. The renderer controls animation duration. */
typedef struct
{
    int x; /**< Horizontal center in pixels. */
    int y; /**< Vertical center in pixels. */
} Spark;

/** @brief Commands for one player, retained until the next game step. */
typedef struct
{
    int x;     /**< Horizontal command, -100 left to +100 right. */
    int y;     /**< Vertical command, -100 up to +100 down. */
    bool fire; /**< Queued request, independent of switch level. */
} Input;

/**
 * @brief Caller-owned state and cumulative event counts for one round.
 *
 * Audio and display consumers track the counters independently.
 * Reading an event in one module does not remove it from the other.
 */
typedef struct
{
    Player p[2];          /**< Bottom and top ships in player-index order. */
    Bullet b[2][GAME_MAX_BULLETS];   /**< Shot pools may contain gaps. */
    Spark spark[GAME_MAX_BULLETS];   /**< Ring of recent impact centers. */
    Result result;        /**< Current match outcome. */

    uint16_t start;       /**< Round start tick in ms. */
    uint16_t last;        /**< Latest step tick in ms. */
    uint16_t seconds;     /**< Whole seconds left, rounded up. */

    unsigned accepted[2]; /**< Successful shots by each player. */
    unsigned hits[2];     /**< Hits inflicted by each player. */
    unsigned clashes;     /**< Number of opposing shot pairs canceled. */
} Game;

/**
 * @brief Start a round or reset an existing one.
 * @param[out] g Writable match storage. All previous state is discarded.
 * @param[in] now Current wrapping 16-bit board tick in milliseconds.
 */
void game_init(Game *g, uint16_t now);

/**
 * @brief Check the deadline and advance at most one game step.
 * @param[in,out] g Match previously initialized by game_init().
 * @param[in] now Current tick in ms from the same clock used at initialization.
 * @param[in,out] in Two writable commands in P1, P2 order.
 *
 * @details Call from the foreground. Timeout takes precedence over movement.
 * Each step clears both fire flags, including rejected shots.
 * Early calls keep requests pending. Late calls skip missed steps.
 * A finished round remains unchanged until game_init() is called.
 */
void game_update(Game *g, uint16_t now, Input in[2]);

#endif
