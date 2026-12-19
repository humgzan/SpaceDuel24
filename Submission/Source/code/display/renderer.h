/**
 * @file renderer.h
 * @brief Declare the scene, score display, effects and result API.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Display: Siqi Chen.
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Sitronix ST7796S controller data sheet.
 */

#ifndef SPACE_DUEL_RENDERER_H
#define SPACE_DUEL_RENDERER_H
#include <stdint.h>

#define RENDERER_SKY_RGB565 0xAEDFu /**< light blue */
#define RENDERER_PLAYER1 1u /**< Direct drawing ID for the lower player. */
#define RENDERER_PLAYER2 2u /**< Direct drawing ID for the upper player. */
#define RENDERER_MAX_HEARTS 4u /**< Health display capacity per ship. */
#define RENDERER_SHOTS 8u /**< Copy every app slot, including inactive gaps. */

/* Set consistently for all translation units. White overrides clouds. */
#ifndef RENDERER_ENABLE_CLOUDS
#define RENDERER_ENABLE_CLOUDS 1 /**< Set to 0 for a static sky. */
#endif
#ifndef RENDERER_WHITE_BACKGROUND
#define RENDERER_WHITE_BACKGROUND 0 /**< Set to 1 to override both sky modes. */
#endif
#ifndef RENDERER_HP_BAR
#define RENDERER_HP_BAR 0 /**< 0: four hearts, 1: 8x190 red bar */
#endif

/* All calls from main, never an ISR. SPI transfers are synchronous.
 * Origin top left, x right, y down. Objects use their top-left pixel.
 * Playfield x=14..301, y=20..459. 48x48 ships: x=14..254,
 * P1 bottom y=240..412, P2 top y=20..192. 8x8 shots: x=14..294,
 * y=20..452. Out-of-bounds frame objects are hidden.
 * Direct API player IDs are 1/2. Frame indices are 0/1 like joystick.
 * Convert index once in app: index == 0 ? RENDERER_PLAYER1 : RENDERER_PLAYER2.
 */

/* A shot stores its top-left pixel and an activity flag. */
typedef struct { int16_t x, y; uint8_t active; } RendererShot;

/* Ship origin in pixels, HUD values and eight slots in game order. */
typedef struct {
    int16_t x, y;
    uint8_t hearts, energy;  /* 4/3/2/1/0 hearts = 100/75/50/25/0 HP */
    RendererShot shots[RENDERER_SHOTS];
} RendererPlayer;

/* A frame freezes both players and the remaining whole seconds. */
typedef struct {
    RendererPlayer players[2];
    uint8_t seconds;
} RendererFrame;

/* Result requests wait for active impact animations. */
typedef enum {
    RENDERER_DRAW=0, RENDERER_P1_WIN=1, RENDERER_P2_WIN=2
} RendererResult;

/**
 * @brief Initialize the rendering state.
 * @details Clears the scene and pending results. Starts with full health, full
 *     energy and 30 seconds.
 */
void Renderer_Init(void); /* after LCD init, once per match */

/**
 * @brief Advance the scrolling sky.
 * @param[in] round_ms Milliseconds since the round began.
 * @details Scrolls clouds when enabled. Stops on a result request.
 */
void Renderer_UpdateBackground(uint32_t round_ms);

/**
 * @brief Set health as a percentage.
 * @param[in] player Renderer ID 1 for P1 or 2 for P2.
 * @param[in] percent Percentage from 0 to 100.
 * @details Caps health at 100. Updates the HUD with one heart per 25
 *     percentage points, rounded up, or a bar when enabled.
 */
void Renderer_SetHP(uint8_t player, uint8_t percent);

/**
 * @brief Set the heart count.
 * @param[in] player Renderer ID 1 for P1 or 2 for P2.
 * @param[in] remaining Remaining hearts, 0 to 4.
 * @details Caps the count at four and updates HUD health.
 */
void Renderer_SetHearts(uint8_t player, uint8_t remaining);

/**
 * @brief Set the energy bar.
 * @param[in] player Renderer ID 1 for P1 or 2 for P2.
 * @param[in] energy Energy percentage, 0 to 100.
 * @details Caps the value at 100 and updates the energy bar.
 */
void Renderer_SetEnergy(uint8_t player, uint8_t energy);

/**
 * @brief Draw both countdowns.
 * @param[in] seconds Seconds to display, 0 to 99.
 * @details Displays up to 99 seconds for both players.
 */
void Renderer_SetTimer(uint8_t seconds);

/**
 * @brief Commit a complete scene.
 * @param[in] frame Stable snapshot with both players and all eight slots each.
 * @details Updates the HUD and changed regions. Hides out-of-bounds objects
 *     and ships with zero hearts. Ignores null frames and frames after a
 *     result request.
 */
void Renderer_DrawFrame(const RendererFrame *frame);

/**
 * @brief Display a ship.
 * @param[in] player Renderer ID 1 for P1 or 2 for P2.
 * @param[in] x Left edge in pixels.
 * @param[in] y Top edge in pixels.
 * @details Shows the ship at that origin during play.
 */
void Renderer_DrawShip(uint8_t player, uint16_t x, uint16_t y);

/**
 * @brief Remove a ship at the given origin.
 * @param[in] x Left edge in pixels.
 * @param[in] y Top edge in pixels.
 * @details Removes any ship at that origin and restores the underlying scene.
 */
void Renderer_ClearShip(uint16_t x, uint16_t y);

/**
 * @brief Move a ship using the last displayed scene.
 * @param[in] player Renderer ID 1 for P1 or 2 for P2.
 * @param[in] old_x Previous left edge in pixels.
 * @param[in] old_y Previous top edge in pixels.
 * @param[in] new_x New left edge in pixels.
 * @param[in] new_y New top edge in pixels.
 * @details Uses the last rendered position when the supplied previous origin
 *     is stale.
 */
void Renderer_MoveShip(uint8_t player, uint16_t old_x, uint16_t old_y,
                       uint16_t new_x, uint16_t new_y);

/**
 * @brief Insert a projectile.
 * @param[in] player Renderer ID 1 for P1 or 2 for P2.
 * @param[in] x Left edge in pixels.
 * @param[in] y Top edge in pixels.
 * @details Adds a shot during play. Skips duplicates for that player and
 *     requests beyond eight active slots.
 */
void Renderer_DrawBullet(uint8_t player, uint16_t x, uint16_t y);

/**
 * @brief Remove shots at the given origin.
 * @param[in] x Left edge in pixels.
 * @param[in] y Top edge in pixels.
 * @details Removes shots from either player at that origin.
 */
void Renderer_ClearBullet(uint16_t x, uint16_t y);

/* Use one monotonic millisecond clock, including across uint32_t wrap.
 * Submit the hit frame first. SpawnSpark takes center; DestroyShip takes
 * last ship top-left. Keep the destroyed player at zero hearts in frames.
 * Call UpdateEffects every loop. Effects expire in 160/360 ms.
 * ShowResult waits for active effects while UpdateEffects continues. */

/**
 * @brief Trigger a projectile impact.
 * @param[in] cx Horizontal center in pixels.
 * @param[in] cy Vertical center in pixels.
 * @param[in] now_ms Continuous effects clock in milliseconds.
 * @details Starts a 160 ms spark. Reuses slot zero if all four slots are busy.
 */
void Renderer_SpawnSpark(int16_t cx, int16_t cy, uint32_t now_ms);

/**
 * @brief Trigger ship destruction.
 * @param[in] player Renderer ID 1 for P1 or 2 for P2.
 * @param[in] x Left edge in pixels.
 * @param[in] y Top edge in pixels.
 * @param[in] now_ms Continuous effects clock in milliseconds.
 * @details Removes the ship, clears its health and starts a 360 ms explosion.
 *     Keep its hearts at zero in subsequent frames.
 */
void Renderer_DestroyShip(uint8_t player, uint16_t x, uint16_t y, uint32_t now_ms);

/**
 * @brief Advance active effects.
 * @param[in] now_ms Continuous effects clock in milliseconds.
 * @details Advances effects and displays a pending result when the last effect
 *     expires. Continue calling after the final hit.
 */
void Renderer_UpdateEffects(uint32_t now_ms);

/**
 * @brief Request a result banner.
 * @param[in] result Draw, P1 win or P2 win.
 * @details Requests the result after the last frame. Defers the banner while
 *     effects are active.
 */
void Renderer_ShowResult(RendererResult result);

/**
 * @brief Check whether the result is visible.
 * @return 1 when the renderer enters result mode, otherwise 0. This flag does
 *     not verify panel output.
 */
uint8_t Renderer_ResultVisible(void);

/**
 * @brief Advance celebration fireworks.
 * @param[in] elapsed_ms Milliseconds since the result request.
 * @details Animates fireworks in 180 ms phases once the result is visible.
 */
void Renderer_UpdateResult(uint32_t elapsed_ms); /* since result request */

#endif
