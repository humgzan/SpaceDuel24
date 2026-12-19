/**
 * @file diagnostics.c
 * @brief Exercise the display bus, calibration and drawing primitives.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Shared board setup: Space Duel 24 team.
 * OpenAI Codex assisted with this example and its documentation.
 * Reference: Space Duel 24 game, board, input, display and audio APIs.
 */

#include "../../code/board/board.h"
#include "../../code/drivers/spi.h"
#include "../../code/display/st7796.h"
#include "../../code/display/renderer.h"

/* Store both input filters, the selected settings and the final P1 snapshot. */
static JoystickState sticks;
static JoystickConfig config;
static JoystickPlayerInput player;
static const uint16_t tile[16][16] = {{0}}; /**< Black RGB565 tile. */
volatile unsigned diagnostic_stage; /**< 1 bus, 2 input, 3 graphics, 4 done. */

/**
 * @brief Hold a diagnostic image while the timer runs.
 * @param ms Short delay in milliseconds, below one Timer1 counter wrap.
 */
static void hold_image(uint16_t ms)
{
    uint16_t start = board_millis();  /* Start tick for this delay in ms. */
    while ((uint16_t)(board_millis() - start) < ms)
        Siqi_ST7796_Service();
}

/**
 * @brief Apply fixed P2 axes and sample a fresh P1 center with both sticks at
 *     rest.
 * @return False on setup, conversion or calibration failure.
 */
static bool check_inputs(void)
{
    unsigned i;  /* Number of completed center samples. */
    joystick_default_config(&config);
    if (!board_inputs_init(&sticks, &config, BOARD_FCY_HZ, board_millis()))
        return false;
    if (!joystick_set_calibration(&sticks, JOYSTICK_PLAYER_2, &config.players[1]) ||
        !joystick_recalibrate(&sticks, JOYSTICK_PLAYER_1))
        return false;
    /* Collect a fresh sample on each poll, even when the LCD is idle. */
    for (i = 0; i < config.centerSamples; ++i)
    {
        hold_image(BOARD_INPUT_POLL_MS);
        if (!board_inputs_poll(&sticks, board_millis()))
            return false;
    }
    return joystick_get_player(&sticks, JOYSTICK_PLAYER_1, &player) && player.ready;
}

/**
 * @brief Display a tile, then test individual HUD, ship and shot operations.
 * @return Runs indefinitely. Inspect diagnostic_stage and player in the
 *     debugger.
 */
int main(void)
{
    /* Probe bytes after the initial 0xA5. */
    static const uint8_t probe[] = {0x55u, 0xAAu};
    board_clock_init();
    Siqi_PinsInit();
    Siqi_SPI_Init();
    diagnostic_stage = 1;
    /* CS remains high. A logic analyzer can check MOSI without LCD commands. */
    (void)Siqi_SPI_Transfer(0xA5u);
    Siqi_SPI_WriteBuffer(probe, sizeof probe);
    if (Siqi_SPI_HasError())
        for (;;) { }
    /* The scaled black tile should be centered on white during calibration. */
    Siqi_ST7796_Init();
    Siqi_ST7796_FillScreen(0xFFFFu);
    Siqi_ST7796_DrawSprite16(136, 216, tile, 3u);
    diagnostic_stage = 2;
    if (!check_inputs())
        for (;;) { }
    hold_image(600u);
    /* Show the HUD, draw a shot, move the ship and restore its background. */
    diagnostic_stage = 3;
    Renderer_Init();
    Renderer_DrawShip(1, 100, 350);
    Renderer_SetHP(1, 75);
    Renderer_SetHearts(2, 2);
    Renderer_SetEnergy(1, 50);
    Renderer_SetTimer(12);
    Renderer_DrawBullet(1, 120, 312);
    hold_image(800u);
    Renderer_ClearBullet(120, 312);
    Renderer_MoveShip(1, 100, 350, 148, 350);
    hold_image(800u);
    Renderer_ClearShip(148, 350);
    /* Leave the last stage visible to the debugger until reset. */
    if (!Siqi_SPI_HasError())
        diagnostic_stage = 4;
    for (;;) { }
}
