#define FCY 16000000UL
#pragma config POSCMOD = NONE, OSCIOFNC = OFF, FCKSM = CSDCMD, FNOSC = FRCPLL
#pragma config FWDTEN = OFF, ICS = PGx1, JTAGEN = OFF

#include <xc.h>
#include <stdint.h>
#include <libpic30.h>
#include "siqi_pins.h"
#include "siqi_spi.h"
#include "siqi_st7796.h"
#include "renderer.h"
#include "graphics_assets.h"

#define WHITE 0xFFFFu
#define GREEN 0x07E0u
#define RED 0xF800u
#define BLACK 0x0000u
#define SHIP_SIZE 48
#define BULLET_SIZE 8
#define MAX_BULLETS 4u
#define ROUND_SECONDS 30u
#define FINAL_SHOT_TICK 221u /* Last hit at tick 250: timer reads 20. */
#define TICKS_PER_SECOND 25u
#define ROUND_TICKS (ROUND_SECONDS * TICKS_PER_SECOND)
#define SHOT_COST 25u
#define BULLET_SPEED 8

typedef struct {
    int16_t x, y, vx, vy;
    uint8_t hp, energy;
} Plane;

typedef struct {
    int16_t x, y;
    uint8_t active;
} Bullet;

static Plane p[2];
static Bullet b[2][MAX_BULLETS];
static volatile uint16_t clock_ticks;

void __attribute__((interrupt, no_auto_psv)) _T1Interrupt(void)
{
    IFS0bits.T1IF = 0;
    if (clock_ticks < ROUND_TICKS) ++clock_ticks;
}

static void Timer1_Start(void)
{
    T1CON = 0;
    TMR1 = 0;
    T1CONbits.TCKPS = 3;
    PR1 = 2500u - 1u; // 40 ms at FCY = 16 MHz, prescale 256
    clock_ticks = 0u;
    IFS0bits.T1IF = 0;
    IPC0bits.T1IP = 4;
    IEC0bits.T1IE = 1;
    T1CONbits.TON = 1;
}

static void Timer1_Stop(void)
{
    T1CONbits.TON = 0;
    IEC0bits.T1IE = 0;
    IFS0bits.T1IF = 0;
}

static void ClearRect(int16_t x, int16_t y, int16_t w, int16_t h)
{
    if (w > 0 && h > 0)
        Siqi_ST7796_FillRect((uint16_t)x, (uint16_t)y,
                             (uint16_t)w, (uint16_t)h, WHITE);
}

static int16_t Bounce(int16_t pos, int16_t *v, int16_t lo, int16_t hi)
{
    pos += *v;
    if (pos <= lo) { pos = lo; *v = -(*v); }
    if (pos >= hi) { pos = hi; *v = -(*v); }
    return pos;
}

static void MovePlanes(uint16_t tick)
{
    uint8_t i;
    for (i = 0u; i < 2u; ++i) {
        if (tick <= 20u) {
            // Approach firing lanes from opposite sides.
            p[i].x += (i == 0u) ? 3 : -3;
        } else {
            p[i].x = Bounce(p[i].x, &p[i].vx, 112, 136);
        }
        if (i == 0u)
            p[i].y = Bounce(p[i].y, &p[i].vy, 300, 385);
        else
            p[i].y = Bounce(p[i].y, &p[i].vy, 45, 135);
    }
}

static void Fire(uint8_t i)
{
    uint8_t j;
    if (p[i].energy < SHOT_COST || p[i].hp == 0u) return;
    for (j = 0u; j < MAX_BULLETS; ++j) {
        if (!b[i][j].active) {
            b[i][j].x = p[i].x + (SHIP_SIZE - BULLET_SIZE)/2;
            b[i][j].y = (i == 0u) ? p[i].y - BULLET_SIZE : p[i].y + SHIP_SIZE;
            b[i][j].active = 1u;
            p[i].energy -= SHOT_COST;
            return;
        }
    }
}

static uint8_t HitsPlane(const Bullet *s, int16_t old_y, const Plane *target)
{
    int16_t top = (old_y < s->y) ? old_y : s->y;
    int16_t bottom = ((old_y > s->y) ? old_y : s->y) + BULLET_SIZE;
    // Swept rectangle prevents fast bullets from skipping through a ship.
    return (s->x < target->x + SHIP_SIZE &&
            s->x + BULLET_SIZE > target->x &&
            top < target->y + SHIP_SIZE && bottom > target->y);
}

static void AdvanceBullets(void)
{
    uint8_t i, j, target;
    int16_t old_y;
    for (i = 0u; i < 2u; ++i) {
        target = 1u - i;
        for (j = 0u; j < MAX_BULLETS; ++j) {
            if (!b[i][j].active) continue;
            old_y = b[i][j].y;
            b[i][j].y += (i == 0u) ? -BULLET_SPEED : BULLET_SPEED;
            if (p[target].hp > 0u && HitsPlane(&b[i][j], old_y, &p[target])) {
                --p[target].hp; // The only place where health is reduced.
                b[i][j].active = 0u;
            } else if (b[i][j].y < 25 || b[i][j].y > 450) {
                b[i][j].active = 0u;
            }
        }
    }
}

static void Step(uint16_t tick)
{
    uint8_t i;
    MovePlanes(tick);
    AdvanceBullets();
    if (p[0].hp == 0u || p[1].hp == 0u) return;
    // Scripted trigger inputs, not scripted damage.
    if (tick == 30u || tick == 95u || tick == FINAL_SHOT_TICK) Fire(0u);
    if (tick == 55u) Fire(1u);
    if (tick % 4u == 0u) {
        for (i = 0u; i < 2u; ++i)
            if (p[i].energy < 100u) ++p[i].energy;
    }
}

static void ClearOldShip(const Plane *old, const Plane *now)
{
    int16_t ox = old->x, oy = old->y, nx = now->x, ny = now->y;
    int16_t top, bottom;
    if (now->hp == 0u || nx-ox >= SHIP_SIZE || ox-nx >= SHIP_SIZE ||
        ny-oy >= SHIP_SIZE || oy-ny >= SHIP_SIZE) {
        ClearRect(ox, oy, SHIP_SIZE, SHIP_SIZE);
        return;
    }
    if (ny > oy) ClearRect(ox, oy, SHIP_SIZE, ny-oy);
    if (ny < oy) ClearRect(ox, ny+SHIP_SIZE, SHIP_SIZE, oy-ny);
    top = (oy > ny) ? oy : ny;
    bottom = ((oy < ny) ? oy : ny) + SHIP_SIZE;
    if (nx > ox) ClearRect(ox, top, nx-ox, bottom-top);
    if (nx < ox) ClearRect(nx+SHIP_SIZE, top, ox-nx, bottom-top);
}

/* Keep the existing Renderer heart and energy icons. */
static void UpdateHUD(uint8_t i)
{
    Renderer_SetHearts(i+1u, p[i].hp);
    Renderer_SetEnergy(i+1u, p[i].energy);
}

static void DrawFrame(const Plane old_p[2], Bullet old_b[2][MAX_BULLETS], uint16_t tick)
{
    uint8_t i,j;
    for (i=0u;i<2u;++i) {
        for (j=0u;j<MAX_BULLETS;++j) {
            if (old_b[i][j].active) {
                int16_t x=old_b[i][j].x, y=old_b[i][j].y;
                Renderer_ClearBullet(x,y);
                if (y<241 && y+BULLET_SIZE>239)
                    Siqi_ST7796_FillRect(x,239u,8u,2u,COLOR_DARKGRAY);
            }
        }
        if (old_p[i].hp) ClearOldShip(&old_p[i],&p[i]);
    }
    for (i=0u;i<2u;++i) {
        if (p[i].hp) Renderer_DrawShip(i+1u,p[i].x,p[i].y);
        for (j=0u;j<MAX_BULLETS;++j)
            if (b[i][j].active) Renderer_DrawBullet(i+1u,b[i][j].x,b[i][j].y);
        UpdateHUD(i);
    }
    Renderer_SetTimer((uint8_t)(ROUND_SECONDS-tick/TICKS_PER_SECOND));
}

/* Draw the original bitmaps, including 180-degree rotation for P2.
 * WIN uses the original 32-bit rows; LOSE uses four original letters. */
static uint8_t ResultPixel(uint8_t win, uint8_t row, uint8_t col)
{
    const uint16_t *letter;
    if (win) return (uint8_t)((Bitmap_WIN[row] >> (31u-col)) & 1ul);
    switch (col/16u) {
        case 0: letter=Bitmap_L; break;
        case 1: letter=Bitmap_O; break;
        case 2: letter=Bitmap_S; break;
        default: letter=Bitmap_E; break;
    }
    return (uint8_t)((letter[row] >> (15u-col%16u)) & 1u);
}

static void ResultBanner(uint8_t player, uint8_t win)
{
    uint8_t width=win?32u:64u, scale=3u, r,c,first;
    uint16_t color=win?COLOR_BLUE:COLOR_RED;
    uint16_t x=(320u-width*scale)/2u;
    uint16_t y=player==2u?96u:336u;
    Siqi_ST7796_FillRect(48u,y-12u,224u,72u,COLOR_WHITE);
    Siqi_ST7796_FillRect(48u,y-12u,224u,4u,color);
    Siqi_ST7796_FillRect(48u,y+56u,224u,4u,color);
    Siqi_ST7796_FillRect(48u,y-12u,4u,72u,color);
    Siqi_ST7796_FillRect(268u,y-12u,4u,72u,color);
    for (r=0u;r<16u;++r) {
        c=0u;
        while (c<width) {
            if (!ResultPixel(win,player==2u?15u-r:r,player==2u?width-1u-c:c)) {++c;continue;}
            first=c++;
            while(c<width && ResultPixel(win,player==2u?15u-r:r,player==2u?width-1u-c:c)) ++c;
            Siqi_ST7796_FillRect(x+first*scale,y+r*scale,(c-first)*scale,scale,color);
        }
    }
}

/* Original twelve-point firework pattern. */
static void Firework(uint16_t x,uint16_t y,uint16_t color)
{
    static const int8_t offset[12][2]={{0,-16},{8,-14},{14,-8},{16,0},
        {14,8},{8,14},{0,16},{-8,14},{-14,8},{-16,0},{-14,-8},{-8,-14}};
    uint8_t i;
    Siqi_ST7796_FillRect(x-2u,y-2u,5u,5u,COLOR_YELLOW);
    for(i=0u;i<12u;++i)
        Siqi_ST7796_FillRect((uint16_t)((int16_t)x+offset[i][0]),
            (uint16_t)((int16_t)y+offset[i][1]),3u,3u,color);
}

static void ShowResult(void)
{
    uint8_t i,winner;
    if (p[0].hp==p[1].hp) return; /* No false winner on a tie. */
    winner=p[0].hp>p[1].hp?1u:2u;
    /* Clear playfields, but preserve the original HUD and final timer. */
    Siqi_ST7796_FillRect(20u,25u,280u,211u,COLOR_WHITE);
    Siqi_ST7796_FillRect(20u,244u,280u,211u,COLOR_WHITE);
    ResultBanner(1u,winner==1u);
    ResultBanner(2u,winner==2u);
    for(i=0u;i<4u;++i) {
        Firework(65u+60u*i,winner==1u?278u:50u,i%2u?COLOR_CYAN:COLOR_ORANGE);
        Firework(65u+60u*i,winner==1u?430u:200u,i%2u?COLOR_ORANGE:COLOR_CYAN);
        __delay_ms(120);
    }
}

static void RunRound(void)
{
    Plane old_p[2];
    Bullet old_b[2][MAX_BULLETS];
    uint8_t i, j;
    uint16_t tick = 0u, target;
    p[0] = (Plane){64,350,2,-2,3u,100u};
    p[1] = (Plane){184,70,-2,2,3u,100u};
    for (i = 0u; i < 2u; ++i)
        for (j = 0u; j < MAX_BULLETS; ++j) b[i][j].active = 0u;
    Renderer_Init();
    Siqi_ST7796_FillRect(0u,239u,320u,2u,COLOR_DARKGRAY);
    Renderer_SetTimer(ROUND_SECONDS);
    Renderer_DrawShip(1u,p[0].x,p[0].y);
    Renderer_DrawShip(2u,p[1].x,p[1].y);
    Timer1_Start();
    while (tick < ROUND_TICKS && p[0].hp && p[1].hp) {
        target = clock_ticks;
        if (target == tick) continue;
        for (i = 0u; i < 2u; ++i) {
            old_p[i] = p[i];
            for (j = 0u; j < MAX_BULLETS; ++j) old_b[i][j] = b[i][j];
        }
        // Catch up game logic if LCD drawing is slower than a timer tick.
        while (tick < target && p[0].hp && p[1].hp) Step(++tick);
        if (!p[0].hp || !p[1].hp || tick == ROUND_TICKS) {
            Timer1_Stop();
            for (i = 0u; i < 2u; ++i)
                for (j = 0u; j < MAX_BULLETS; ++j) b[i][j].active = 0u;
        }
        DrawFrame(old_p,old_b,tick);
    }
    Timer1_Stop();
    ShowResult();
    __delay_ms(3000);
}

int main(void)
{
    Siqi_PinsInit();
    Siqi_SPI_Init();
    Siqi_ST7796_Init();
    while (1) RunRound();
    return 0;
}
