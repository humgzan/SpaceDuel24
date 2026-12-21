/**
 * @file game.h
 * @brief Hardware-independent rules and state for one SpaceDuel24 match.
 *
 * @details Defines player commands, object pools and the public match API.
 * P1 uses index 0 at the bottom and P2 uses index 1 at the top.
 * Screen coordinates increase to the right and down from the top left.
 *
 * @note AI-assisted. See docs/contributions.md.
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
#define GAME_SPAWN_INSET 24        /**< Gap from each outer field edge at spawn. */
#define GAME_PLAYER_SPEED 4        /**< Pixels per axis at full input per step. */
#define GAME_AXIS_MAX 100          /**< Maximum absolute input percentage. */
#define GAME_MAX_HP 100            /**< Initial health per player. */
#define GAME_MAX_ENERGY 100        /**< Initial energy and recharge ceiling. */
/** @} */

/** @name Round timing and combat rules
 *  @{
 */
#define GAME_ROUND_MS 30000u       /**< Round duration in ms. Keep below the 65536 ms tick period. */
#define GAME_STEP_MS 20u           /**< Minimum interval between game steps in ms. */
#define GAME_SHOT_COST 25          /**< Energy spent per accepted shot. Rejected shots cost nothing. */
#define GAME_HIT_DAMAGE 25         /**< HP lost per hit. The HUD maps each hit to one of four hearts. */
#define GAME_ENERGY_REGEN 1        /**< Energy restored per executed step after firing, capped at 100. */
/** @} */

/** @name Object capacity and geometry
 *  @{
 */
#define GAME_MAX_BULLETS 8         /**< Shot slots per player and capacity of the shared impact ring. */
#define GAME_SHIP_SIZE 48          /**< Side length of the square ship hitbox in pixels. */
#define GAME_BULLET_SIZE 8         /**< Side length of the square projectile in pixels. */
#define GAME_BULLET_SPEED 6        /**< Projectile travel in pixels per step, checked one pixel at a time. */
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
    bool fire; /**< One pending request, independent of the held button level. */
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
    Bullet b[2][GAME_MAX_BULLETS];   /**< Per-player pools. Active slots can have gaps. */
    Spark spark[GAME_MAX_BULLETS];   /**< Latest impacts. Next write uses clashes modulo GAME_MAX_BULLETS. */
    Result result;        /**< Current match outcome. */

    uint16_t start;       /**< Round start tick in ms. */
    uint16_t last;        /**< Most recent step tick in ms, initially equal to start. */
    uint16_t seconds;     /**< Remaining whole seconds rounded up for the HUD. */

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
 * A step clears both fire flags even when energy or shot capacity is insufficient.
 * Calls before the next step leave the flags pending. Late calls skip missed steps.
 * A finished round remains unchanged until game_init() is called.
 */
void game_update(Game *g, uint16_t now, Input in[2]);

#endif
