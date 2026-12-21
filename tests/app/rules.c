/* AI-assisted host regression. Exclude from MPLAB. */
#include "game.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Game g;
    Input in[2] = {{0}};
    int t;
    game_init(&g, 60000);
    game_update(&g, 60999, in);
    assert(g.seconds == 30);
    game_update(&g, 61000, in);
    assert(g.seconds == 29);
    g.p[0].hp = 25;
    game_update(&g, (uint16_t)89999, in);
    assert(g.seconds == 1 && g.result == PLAY);
    game_update(&g, (uint16_t)90000, in);
    assert(g.seconds == 0 && g.result == PEACE);
    puts("PASS clock wrap, delayed frames, unequal HP timeout");

    game_init(&g, 0);
    for (t = 20; t <= 100; t += 20)
    {
        in[0].fire = true;
        game_update(&g, t, in);
    }
    assert(g.accepted[0] == 4 && g.p[0].energy == 5);
    for (; t <= 2000; t += 20)
        game_update(&g, t, in);
    assert(g.hits[0] == 4 && g.p[1].hp == 0 && g.result == P1_WIN);
    puts("PASS burst limit, hit removal, four-hit P1 win");

    game_init(&g, 0);
    g.p[0].hp = 25;
    in[1].fire = true;
    for (t = 20; t <= 2000; t += 20)
        game_update(&g, t, in);
    assert(g.result == P2_WIN && g.hits[1] == 1);
    puts("PASS P2 win, one press one shot");

    game_init(&g, 0);
    in[0].fire = in[1].fire = true;
    for (t = 20; t <= 500; t += 20)
        game_update(&g, t, in);
    assert(g.clashes == 1 && g.spark[0].x == 160 && !g.b[0][0].active && !g.b[1][0].active);
    for (; t <= 700; t += 20)
        game_update(&g, t, in);
    assert(!g.hits[0] && !g.hits[1]);
    puts("PASS collision and no delayed damage");

    game_init(&g, 0);
    in[0].x = in[0].y = -100;
    in[1].x = in[1].y = 100;
    for (t = 20; t <= 2000; t += 20)
        game_update(&g, t, in);
    assert(g.p[0].y == 240 && g.p[1].y == 192 && g.p[0].x == 24 && g.p[1].x == 248);
    assert(g.p[0].energy == 100);
    puts("PASS half fields, HUD margins and energy cap");
    game_init(&g, 0);
    in[0] = (Input){0, 0, true};
    in[1] = (Input){0};
    for (int k = 0; k < GAME_MAX_BULLETS; k++)
        g.b[0][k] = (Bullet){25, 300, true};
    game_update(&g, 20, in);
    assert(!g.accepted[0] && !in[0].fire && g.p[0].energy == 100);
    game_init(&g, 0);
    g.p[0].hp = g.p[1].hp = 25;
    g.b[0][7] = (Bullet){150, 95, true};
    g.b[1][7] = (Bullet){150, 380, true};
    game_update(&g, 20, in);
    assert(g.result == PEACE && g.seconds == 30 && !g.p[0].hp && !g.p[1].hp);
    game_init(&g, 1000);
    assert(g.result == PLAY && !g.hits[0] && !g.b[0][7].active && g.p[1].hp == 100);
    puts("PASS full pool, simultaneous defeat and reset");
    return 0;
}
