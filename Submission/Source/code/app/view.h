/**
 * @file view.h
 * @brief Connect a live match to a stable display frame.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Game logic: Jason Zhang. Initial integration: Justin Xu.
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Space Duel 24 game, board, input, display and audio APIs.
 */

#ifndef SPACE_DUEL_VIEW_H
#define SPACE_DUEL_VIEW_H

#include "game.h"

/**
 * @brief Prepare one round after renderer initialization.
 * @details Call before starting the game clock. Clearing the previous result
 * may require a full panel redraw during a rematch.
 */
void view_begin(void);

/**
 * @brief Draw a frame when due and service the result transition.
 * @param[in] live Initialized match. Keep the object valid throughout the call.
 * @param[in] now Current wrapping 16-bit board tick in milliseconds.
 * @return True while the result banner is visible, including subsequent calls.
 *
 * @details Call from the outer foreground loop, including after play ends.
 * LCD transfers can service input and advance the live match. The view
 * captures a snapshot before drawing. Never call this from the LCD callback.
 */
bool view_tick(const Game *live, uint16_t now);

#endif
