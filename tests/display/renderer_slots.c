/* Host only. Link with renderer.c and a temporary entry point, never the LCD. */
#include <assert.h>
#include <string.h>
#include "../../code/display/renderer.h"
#include "../../code/display/st7796.h"
#include "../../code/display/graphics_assets.h"

#if RENDERER_SHOTS != 8
#error Match the eight application projectile slots per player
#endif

/* Host stub for the cooperative LCD callback. */
void Siqi_ST7796_Service(void) { }

static uint16_t pixels[480][320], baseline[480][320];
static unsigned clears, writes;

void Siqi_ST7796_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    assert(x+w<=320 && y+h<=480);
    ++writes;
    for (int r=y; r<y+h; ++r)
        for (int c=x; c<x+w; ++c) pixels[r][c]=color;
}

void Siqi_ST7796_FillScreen(uint16_t color)
{
    ++clears;
    Siqi_ST7796_FillRect(0,0,320,480,color);
}

static void check_frame(RendererFrame *frame)
{
    Renderer_DrawFrame(frame);
    for (int p=0; p<2; ++p)
        for (int i=0; i<8; ++i) {
            RendererShot q=frame->players[p].shots[i];
            if (!q.active) continue;
            for (int y=q.y; y<q.y+8; ++y)
                for (int x=q.x; x<q.x+8; ++x)
                    assert(pixels[y][x]==(p ? COLOR_RED : COLOR_CYAN));
        }
}

int renderer_slots_test(void)
{
    RendererFrame f={0};
    Renderer_Init();
    f.seconds=30;
    for (int p=0; p<2; ++p) {
        f.players[p].energy=100;
        f.players[p].hearts=4;
        /* Invalid ship origin hides the sprite while preserving the HUD. */
    }
    check_frame(&f);
    memcpy(baseline,pixels,sizeof pixels);
    writes=0;
    Renderer_UpdateBackground(960);
#if RENDERER_ENABLE_CLOUDS && !RENDERER_WHITE_BACKGROUND
    assert(writes && memcmp(baseline,pixels,sizeof pixels));
#else
    assert(!writes);
    for (int y=20; y<460; ++y)
        for (int x=14; x<302; ++x)
            assert(pixels[y][x]==(RENDERER_WHITE_BACKGROUND ? COLOR_WHITE : RENDERER_SKY_RGB565));
#endif
    Renderer_UpdateBackground(0);
    assert(!memcmp(baseline,pixels,sizeof pixels));
    for (int p=0; p<2; ++p) {
        f.players[p].shots[7]=(RendererShot){140,400,1};
        check_frame(&f);
        f.players[p].shots[7].active=0;
        check_frame(&f);
        assert(!memcmp(baseline,pixels,sizeof pixels));
    }
    for (int p=0; p<2; ++p)
        for (int i=0; i<8; ++i)
            f.players[p].shots[i]=(RendererShot){14+40*i,p ? 110 : 400,1};
    check_frame(&f);
    for (int p=0; p<2; ++p)
        for (int i=0; i<8; ++i) f.players[p].shots[i].y+=16;
    check_frame(&f);
    for (int p=0; p<2; ++p) memset(f.players[p].shots,0,sizeof f.players[p].shots);
    check_frame(&f);
    assert(!memcmp(baseline,pixels,sizeof pixels));
    assert(clears==1);

    /* AI-assisted regression for PR #12. Inverse-map the visible banner
     * from screen coordinates into the five original letter bitmaps. */
    Renderer_ShowResult(RENDERER_DRAW);
    assert(Renderer_ResultVisible());
    const uint16_t *glyph[] = {Bitmap_P, Bitmap_E, Bitmap_A, Bitmap_C, Bitmap_E};
    const int start[] = {126, 177, 222, 270, 321};
    const int width[] = {39, 33, 36, 39, 33};
    for (int y = 126; y < 354; ++y) {
        int i = 4;
        while (y < start[i]) --i;
        int offset = y - start[i];
        for (int x = 136; x < 184; ++x) {
            int row = (183 - x) / 3;
            int ink = offset < width[i] && (glyph[i][row] & (0x8000u >> (offset / 3)));
            assert((pixels[y][x] == COLOR_BLUE) == ink);
        }
    }
    memcpy(baseline, pixels, sizeof pixels);
    for (unsigned phase = 1; phase <= 10; ++phase) {
        Renderer_UpdateResult(180u * phase);
        for (int y = 126; y < 354; ++y)
            assert(!memcmp(&pixels[y][136], &baseline[y][136], 48 * sizeof(uint16_t)));
    }
    return 0;
}
