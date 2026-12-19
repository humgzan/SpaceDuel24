/**
 * @file renderer.c
 * @brief Update the playfield, status bars and result animations.
 *
 * @author Space Duel 24 team
 * @date 2026-12-19
 *
 * EE 2361, Fall 2026, Final Project
 * Display: Siqi Chen.
 * OpenAI Codex assisted with integration, formatting and comments.
 * Reference: Sitronix ST7796S controller data sheet.
 */

#include "renderer.h"
#include "st7796.h"
#include "graphics_assets.h"
#include <string.h>

/* Four slots hold sparks. The final two hold one explosion per ship. */
#define fill Siqi_ST7796_FillRect
#define FX_COUNT 6
#define CHUNK 48  /* Pixels per comparison buffer. */
#if RENDERER_WHITE_BACKGROUND
#define SKY COLOR_WHITE
#else
#define SKY RENDERER_SKY_RGB565
#endif
#if RENDERER_ENABLE_CLOUDS && !RENDERER_WHITE_BACKGROUND
#define CLOUD_COUNT 6

/* Up to three white spans per row. Each pair stores the start and the first
 * column after the span. */
typedef struct { uint8_t edge[6]; } CloudRow;
typedef struct {
    const CloudRow *rows;  /* Visible spans indexed by row. */
    int16_t y, x0;  /* Lane and starting position in pixels. */
    uint8_t w, h, ms_per_pixel;  /* Size in pixels and scroll interval. */
} Cloud;


/* Cloud outlines use short rows of spans instead of full bitmaps. */
static const CloudRow shape0[22] = {
    {{26,27}},
    {{22,31}},
    {{20,33}},
    {{16,17,19,34}},
    {{12,35}},
    {{11,36,37,38}},
    {{10,41}},
    {{9,43}},
    {{8,44}},
    {{7,44}},
    {{4,45}},
    {{2,46}},
    {{1,50}},
    {{1,51}},
    {{1,52}},
    {{0,52}},
    {{1,53}},
    {{1,52}},
    {{1,52}},
    {{2,51}},
    {{3,50}},
    {{5,48}},
};
static const CloudRow shape1[16] = {
    {{20,21}},
    {{17,24}},
    {{16,25}},
    {{12,13,15,26}},
    {{9,27}},
    {{8,27}},
    {{7,27}},
    {{5,6,7,29}},
    {{2,32}},
    {{1,34}},
    {{1,34}},
    {{0,35}},
    {{1,34}},
    {{1,34}},
    {{3,32}},
    {{5,30}},
};

/* Separate lanes keep clouds out of both HUD strips and both clocks. */
static const Cloud clouds[CLOUD_COUNT] = {
    {shape1, 48,  62,35,16,120}, {shape0,109,197,53,22,80},
    {shape1,181,103,35,16,120}, {shape0,251, 38,53,22,80},
    {shape1,327,242,35,16,120}, {shape0,399,139,53,22,80}
};

#else
#define CLOUD_COUNT 0
#endif

/* Each effect has a pixel center, a start tick in ms and an animation phase.
 * Kind 0 is idle, 1 is a spark and 2 is an explosion. */
typedef struct { int x,y; uint32_t start; uint8_t phase,kind; } Effect;

/* A scene stores positions and effects so any row can be reconstructed. */
typedef struct {
    RendererPlayer p[2];
    Effect fx[FX_COUNT];
#if CLOUD_COUNT
    int16_t cloud_x[CLOUD_COUNT];
#endif
} Scene;
typedef struct { int x,y,r,b; } Box; /* right and bottom exclusive */

/* Compare the last drawn scene with the next one before sending pixels. */
static Scene current, next;

/* Cache health, energy, seconds and firework phase to skip unchanged draws. */
static uint8_t hp_cache[2], energy_cache[2], seconds_prev, fire_phase;

/* Negative values mean no visible or pending result. */
static int result_mode, pending;

/* Return true for the two public player IDs. */
static int valid(unsigned p) { return p==1 || p==2; }

/* Check the 48 px ship origin against the half assigned to index i. */
static int ship_ok(unsigned i,int x,int y)
{
    return x>=14 && x<=254 && (i ? (y>=20 && y<=192) : (y>=240 && y<=412));
}

/* Return true if the entire 8 px shot fits inside the playfield. */
static int shot_ok(int x,int y)
{
    return x>=14 && x<=294 && y>=20 && y<=452;
}

/* Return the smaller bound for clipping. */
static int min2(int a,int b) { return a<b?a:b; }

/* Return the larger bound for clipping. */
static int max2(int a,int b) { return a>b?a:b; }

/* Up to two boxes per changed object. Merge intersecting regions. */
static Box boxes[2*(2+2*RENDERER_SHOTS+FX_COUNT+CLOUD_COUNT)];
static unsigned count;  /* Number of regions awaiting comparison. */

/* Clip a rectangle to the playfield and merge any intersecting boxes. */
static void region(int x,int y,int width,int height)
{
    /* Candidate bounds use exclusive right and bottom edges. */
    Box a = {max2(14,x),max2(20,y),min2(302,x+width),min2(460,y+height)};
    unsigned i=0;  /* Index of the next overlap test. */
    if(a.x>=a.r || a.y>=a.b) return;
    /* A merge can reach a box skipped earlier. Restart the scan after each
     * merge. */
    while(i<count) {
        Box b=boxes[i];  /* Previously marked rectangle. */
        if(a.x>=b.r || b.x>=a.r || a.y>=b.b || b.y>=a.b) { ++i; continue; }
        a.x=min2(a.x,b.x); a.y=min2(a.y,b.y);
        a.r=max2(a.r,b.r); a.b=max2(a.b,b.b);
        boxes[i]=boxes[--count];
        i=0;
    }
    boxes[count++]=a;
}

/* Mark a square at (x,y) for comparison, with size in pixels. */
static void dirty(int x,int y,int size)
{
    region(x,y,size,size);
}

/* Fill the part of [start,end) that lies inside a row of w pixels. */
static void span(uint16_t *line,int w,int start,int end,uint16_t color)
{
    int k;  /* Column within the row buffer. */
    for(k=max2(start,0);k<min2(end,w);++k) line[k]=color;
}

/* Composite just one row of a dirty area, bottom layer first. */
static void row(const Scene *s,int x,int y,int w,uint16_t *line)
{
    unsigned i,j;  /* Layer object and span or shot index. */
    int k;  /* Local pixel offset or ray direction. */
    /* Ship on this half of the screen. */
    const RendererPlayer *p=&s->p[y<240];
    for(k=0;k<w;++k) line[k]=SKY;
#if CLOUD_COUNT
    for(i=0;i<CLOUD_COUNT;++i) {
        const Cloud *c=&clouds[i];  /* Shape in the current lane. */
        int r=y-c->y, dx=s->cloud_x[i]-x;  /* Source row and local x offset. */
        const uint8_t *edge;  /* Start and end pairs for this row. */
        if(r<0 || r>=c->h || dx>=w || dx+c->w<=0) continue;
        /* Seated P2 sees upright clouds on the top half. */
        edge=c->rows[y<240 ? c->h-1-r : r].edge;
        for(j=0;j<6 && edge[j+1];j+=2)
            span(line,w,dx+edge[j],dx+edge[j+1],COLOR_WHITE);
        break;
    }
#endif
    /* White ship pixels reveal the background. Each sprite pixel spans three
     * display pixels. */
    if(p->hearts && y>=p->y && y<p->y+48) {
        const uint16_t *src=(y<240?Sprite_P2_Down:Sprite_P1_Up)[(y-p->y)/3];
        for(k=max2(0,p->x-x);k<min2(w,p->x+48-x);++k) {
            uint16_t pixel=src[(x+k-p->x)/3];
            if(pixel!=COLOR_WHITE) line[k]=pixel;
        }
    }
    /* Overlay both projectile pools, including slots after inactive gaps. */
    for(i=0;i<2;++i) for(j=0;j<RENDERER_SHOTS;++j) {
        const RendererShot *q=&s->p[i].shots[j];  /* Shot at this slot. */
        if(q->active && y>=q->y && y<q->y+8)
            span(line,w,q->x-x,q->x-x+8,i?COLOR_RED:COLOR_CYAN);
    }
    /* Draw effects last so a spark remains visible over a ship. */
    for(i=0;i<FX_COUNT;++i) {
        const Effect *e=&s->fx[i];  /* Current spark or explosion. */
        int dy,dx,r,t;  /* Offsets, radius and stroke width in pixels. */
        if(!e->kind) continue;
        dy=y-e->y;
        if(dy<0) dy=-dy;
        r=2+e->phase*(e->kind==2?4:2);
        t=e->kind;
        if(dy>r+t) continue;
        dx=e->x-x;
        if(e->phase<2 && dy<=t) span(line,w,dx-t,dx+t+1,COLOR_YELLOW);
        for(k=-1;k<=1;k+=2) {
            int d=dx+k*r;  /* Horizontal ray position in this row. */
            if(dy<=t) span(line,w,d-t,d+t+1,COLOR_ORANGE);
            if(dy>=r-t) span(line,w,dx-t,dx+t+1,COLOR_ORANGE);
            d=dx+k*(r*3/4);
            if(dy>=r*3/4-t && dy<=r*3/4+t)
                span(line,w,d-t,d+t+1,e->phase<2?COLOR_YELLOW:COLOR_RED);
        }
    }
}

/* Compare final colors, including bullets and effects. Never whiten
 * the entire previous ship. Identical overlap pixels generate no SPI. */
static void commit_scene(void)
{
    unsigned i,j;  /* Object index and projectile slot. */
    int x,y,k,start,w;  /* Chunk origin, cursor, run start and width. */
    /* Two 48-pixel RGB565 buffers use 192 bytes in total. */
    uint16_t before[CHUNK],after[CHUNK];
    count=0;
    for(i=0;i<2;++i) {
        /* Compare both ship positions and every slot in the old and new
         * snapshots. */
        const RendererPlayer *a=&current.p[i], *b=&next.p[i];
        if(a->x!=b->x || a->y!=b->y || (!a->hearts)!=(!b->hearts)) {
            if(a->hearts) dirty(a->x,a->y,48);
            if(b->hearts) dirty(b->x,b->y,48);
        }
        for(j=0;j<RENDERER_SHOTS;++j) {
            const RendererShot *q=&a->shots[j], *r=&b->shots[j];
            if(q->active==r->active && q->x==r->x && q->y==r->y) continue;
            if(q->active) dirty(q->x,q->y,8);
            if(r->active) dirty(r->x,r->y,8);
        }
    }
    for(i=0;i<FX_COUNT;++i) {
        /* Mark the old and new bounds when an effect changes phase. */
        const Effect *a=&current.fx[i], *b=&next.fx[i];
        if(a->kind==b->kind && a->phase==b->phase && a->x==b->x && a->y==b->y) continue;
        if(a->kind) dirty(a->x-24,a->y-24,49);
        if(b->kind) dirty(b->x-24,b->y-24,49);
    }
#if CLOUD_COUNT
    for(i=0;i<CLOUD_COUNT;++i) {
        /* The cloud shape is fixed. Only its horizontal position changes. */
        const Cloud *c=&clouds[i];
        if(current.cloud_x[i]==next.cloud_x[i]) continue;
        region(current.cloud_x[i],c->y,c->w,c->h);
        region(next.cloud_x[i],c->y,c->w,c->h);
    }
#endif
    for(i=0;i<count;++i) {
        Box b=boxes[i];  /* Merged region to scan. */
        for(y=b.y;y<b.b;++y) for(x=b.x;x<b.r;x+=CHUNK) {
            w=min2(CHUNK,b.r-x);
            Siqi_ST7796_Service();
            row(&current,x,y,w,before);
            row(&next,x,y,w,after);
            /* Skip unchanged pixels. Group adjacent changes of one color
             * into a single LCD transfer. */
            for(k=0;k<w;) {
                if(before[k]==after[k]) { ++k; continue; }
                start=k++;
                while(k<w && before[k]!=after[k] && after[k]==after[start]) ++k;
                fill(x+start,y,k-start,1,after[start]);
            }
        }
    }
    current=next;
}
/* Absolute round time prevents frame-rate-dependent drift. At wrap the
 * cloud is fully outside the field, so it re-enters from the right. */
void Renderer_UpdateBackground(uint32_t round_ms)
{
#if CLOUD_COUNT
    unsigned i;  /* Cloud lane. */
    int changed=0;  /* True when at least one lane moved. */
    if(result_mode>=0 || pending>=0) return;
    for(i=0;i<CLOUD_COUNT;++i) {
        const Cloud *c=&clouds[i];  /* Lane position and scroll rate. */
        unsigned period=288u+c->w;  /* Wrap distance in pixels. */
        /* Distance traveled this cycle. */
        int shift=(int)((round_ms/c->ms_per_pixel)%period);
        int x=c->x0-shift;  /* New left edge in pixels. */
        if(x<14-c->w) x+=(int)period;
        if(x!=current.cloud_x[i]) changed=1;
        next.cloud_x[i]=x;
    }
    if(changed) commit_scene();
#else
    (void)round_ms;
#endif
}

/* Seven rows per countdown digit. Each row uses six bits. */
static const uint8_t digit_bitmap[10][7]={
  {0x1C,0x22,0x22,0x22,0x22,0x22,0x1C},
  {0x08,0x18,0x08,0x08,0x08,0x08,0x1C},
  {0x1C,0x22,0x02,0x0C,0x10,0x20,0x3E},
  {0x1C,0x22,0x02,0x1C,0x02,0x22,0x1C},
  {0x04,0x0C,0x14,0x24,0x3E,0x04,0x04},
  {0x3E,0x20,0x3C,0x02,0x02,0x22,0x1C},
  {0x1C,0x22,0x20,0x3C,0x22,0x22,0x1C},
  {0x3E,0x02,0x04,0x08,0x10,0x10,0x10},
  {0x1C,0x22,0x22,0x1C,0x22,0x22,0x1C},
  {0x1C,0x22,0x22,0x1E,0x02,0x22,0x1C}
};

/* Draw one digit at (x,y). Rotate the bitmap for the opposite seat. */
static void draw_digit(uint16_t x,uint16_t y,uint8_t digit,uint8_t rot180)
{
    /* Row, column, pixel bit, source column and row mask. */
    uint8_t r,c,rr,cc,bits;
    if(digit>9u) return;
    for(r=0;r<7u;++r){
        bits=digit_bitmap[digit][rot180 ? (uint8_t)(6u-r):r];
        for(c=0;c<6u;++c){
            cc=rot180 ? (uint8_t)(5u-c):c;
            rr=(uint8_t)((bits>>(5u-cc))&1u);
            Siqi_ST7796_FillRect((uint16_t)(x+2u*c),(uint16_t)(y+2u*r),
                                  2u,2u,rr ? COLOR_BLACK : SKY);
        }
    }
}

/* Draw seconds at both ends, capped at 99. Skip unchanged values. */
void Renderer_SetTimer(uint8_t seconds)
{
    uint8_t tens,ones;  /* Digits of the shared timer. */
    if(seconds>99u)seconds=99u;
    if(seconds_prev==seconds)return;
    tens=(uint8_t)(seconds/10u);ones=(uint8_t)(seconds%10u);
    /* For the opposite player the entire two-digit string rotates. */
    draw_digit(161u,6u,tens,1u);draw_digit(146u,6u,ones,1u);
    draw_digit(146u,460u,tens,0u);draw_digit(161u,460u,ones,0u);
    seconds_prev=seconds;
}

/* Update only the part of the bar that changed between the old and new
 * percentages. */
static void bar(unsigned i,int x,int n,int old,uint16_t color)
{
    int top=i?25:265;  /* Top of the bar in display rows. */
    int h=n*190/100, prev=0;  /* New and previous heights in pixels. */
    int lo,hi;  /* Range of heights to repaint. */
    if(old>100) {
        fill(x,top,8,190,COLOR_LIGHTGRAY);
        prev=0;
    } else prev=old*190/100;
    lo=min2(h,prev); hi=max2(h,prev);
    if(hi>lo) fill(x,top+(i?lo:190-hi),8,hi-lo,h>prev?color:COLOR_LIGHTGRAY);
}

/* Display the requested health as a bar or up to four hearts. */
void Renderer_SetHP(uint8_t player,uint8_t percent)
{
    unsigned i=player-1u;  /* Convert the player ID to a cache index. */
    if(!valid(player)) return;
    if(percent>100) percent=100;
    if(hp_cache[i]==percent) return;
#if RENDERER_HP_BAR
    bar(i,306,percent,hp_cache[i],COLOR_RED);
#else
    {
        /* Eight one-byte rows encode a single heart. */
        static const uint8_t heart[8]={0x66,0xff,0xff,0xff,0x7e,0x3c,0x18,0x00};
        /* Track the heart, row and column, then compare current and previous
         * heart counts. */
        unsigned j,r,c,alive=(percent+24u)/25u,old=(hp_cache[i]+24u)/25u;
        for(j=0;j<4;++j) {
            /* Heart origin along the side of the display. */
            unsigned y=i?36+50*j:428-50*j;
            if(hp_cache[i]<=100 && (j<old)==(j<alive)) continue;
            for(r=0;r<8;++r) for(c=0;c<8;++c)
                if(heart[i?7-r:r] & (0x80u>>c))
                    fill(302+2*c,y+2*r,2,2,j<alive?COLOR_RED:COLOR_LIGHTGRAY);
        }
    }
#endif
    hp_cache[i]=percent;
}

/* Convert a remaining heart count to a capped health percentage. */
void Renderer_SetHearts(uint8_t player,uint8_t n)
{
    Renderer_SetHP(player,n>=4?100:25*n);
}

/* Set the energy bar for player to n percent, capped at 100. */
void Renderer_SetEnergy(uint8_t player,uint8_t n)
{
    unsigned i=player-1u;  /* Index of the cached energy value. */
    if(!valid(player)) return;
    if(n>100) n=100;
    if(energy_cache[i]!=n) bar(i,6,n,energy_cache[i],COLOR_BLUE);
    energy_cache[i]=n;
}

/* Reset the scene and force a full HUD refresh at the start of a round. */
void Renderer_Init(void)
{
    unsigned i;  /* Cloud or player index. */
    memset(&current,0,sizeof current);
#if CLOUD_COUNT
    for(i=0;i<CLOUD_COUNT;++i) current.cloud_x[i]=302;
#endif
    next=current;
    pending=result_mode=-1;
    /* The first update must draw even if the last round had the same values. */
    seconds_prev=255;
    Siqi_ST7796_FillScreen(SKY);
    Renderer_UpdateBackground(0);
    for(i=0;i<2;++i) {
        hp_cache[i]=energy_cache[i]=255;
        Renderer_SetHP(i+1,100);
        Renderer_SetEnergy(i+1,100);
    }
    Renderer_SetTimer(30);
}

/* Copy a complete frame before comparing scenes. Preserve inactive slots. */
void Renderer_DrawFrame(const RendererFrame *f)
{
    unsigned i,j;  /* Player and projectile indices. */
    if(!f || result_mode>=0 || pending>=0) return;
    for(i=0;i<2;++i) {
        RendererPlayer *p=&next.p[i];  /* Destination in the next scene. */
        *p=f->players[i];
        Renderer_SetHearts(i+1,p->hearts);
        Renderer_SetEnergy(i+1,p->energy);
        if(!ship_ok(i,p->x,p->y)) p->hearts=0;
        for(j=0;j<RENDERER_SHOTS;++j) {
            RendererShot *q=&p->shots[j];  /* Hide shots outside the field. */
            if(!shot_ok(q->x,q->y)) q->active=0;
        }
    }
    Renderer_SetTimer(f->seconds);
    commit_scene();
}

/* Draw a valid ship at its top-left corner during normal play. */
void Renderer_DrawShip(uint8_t player,uint16_t x,uint16_t y)
{
    unsigned i=player-1u;  /* Player array index. */
    if(result_mode>=0 || pending>=0 || !valid(player) ||
       x>254 || y>412 || !ship_ok(i,x,y)) return;
    next.p[i].x=x; next.p[i].y=y; next.p[i].hearts=1;
    commit_scene();
}

/* Move a ship to (x,y) even when (ox,oy) differs from the last frame. */
void Renderer_MoveShip(uint8_t player,uint16_t ox,uint16_t oy,uint16_t x,uint16_t y)
{
    /* Use the last visible position after a skipped frame. */
    if(!valid(player)) return;
    if(ox==x && oy==y && current.p[player-1].hearts &&
       current.p[player-1].x==(int)x && current.p[player-1].y==(int)y) return;
    Renderer_DrawShip(player,x,y);
}

/* Remove any ship at this origin and restore the underlying scene. */
void Renderer_ClearShip(uint16_t x,uint16_t y)
{
    unsigned i;  /* Index of the ship being checked. */
    if(result_mode>=0 || x>254 || y>412) return;
    for(i=0;i<2;++i)
        if(next.p[i].x==(int)x && next.p[i].y==(int)y) next.p[i].hearts=0;
    commit_scene();
}

/* Add a shot at (x,y) if this player has a free slot and no matching shot. */
void Renderer_DrawBullet(uint8_t player,uint16_t x,uint16_t y)
{
    /* Scan index and free slot, or capacity if full. */
    unsigned j,slot=RENDERER_SHOTS;
    RendererShot *q;  /* Shot array for the selected player. */
    if(!valid(player) || result_mode>=0 || pending>=0 ||
       x>294 || y>452 || !shot_ok(x,y)) return;
    q=next.p[player-1].shots;
    for(j=0;j<RENDERER_SHOTS;++j) {
        if(!q[j].active) slot=j;
        else if(q[j].x==(int)x && q[j].y==(int)y) return;
    }
    if(slot==RENDERER_SHOTS) return;
    q[slot]=(RendererShot){(int16_t)x,(int16_t)y,1};
    commit_scene();
}

/* Remove matching shots from both pools and repaint their old positions. */
void Renderer_ClearBullet(uint16_t x,uint16_t y)
{
    unsigned i,j;  /* Player and shot indices. */
    if(result_mode>=0 || x>294 || y>452) return;
    for(i=0;i<2;++i) for(j=0;j<RENDERER_SHOTS;++j) {
        RendererShot *q=&next.p[i].shots[j];  /* Candidate shot. */
        if(q->x==(int)x && q->y==(int)y) q->active=0;
    }
    commit_scene();
}

/* Start a 160 ms spark at the collision center. Reuse slot zero when full. */
void Renderer_SpawnSpark(int16_t x,int16_t y,uint32_t now)
{
    unsigned i;  /* Spark slot index. */
    if(result_mode>=0 || pending>=0 || x<14 || x>301 || y<20 || y>459) return;
    for(i=0;i<4;++i) if(!next.fx[i].kind) break;
    if(i==4) i=0;
    next.fx[i]=(Effect){x,y,now,0,1};
    commit_scene();
}

/* Hide the ship and start a 360 ms explosion at its center. */
void Renderer_DestroyShip(uint8_t player,uint16_t x,uint16_t y,uint32_t now)
{
    unsigned i=player-1u;  /* Index selects a dedicated explosion slot. */
    if(!valid(player) || result_mode>=0 || pending>=0 ||
       x>254 || y>412 || !ship_ok(i,x,y)) return;
    next.p[i].hearts=0;
    next.fx[4+i]=(Effect){x+24,y+24,now,0,2};
    Renderer_SetHP(player,0);
    commit_scene();
}

/* Advance effects using the current tick in ms. Show a waiting result after
 * the last effect ends. */
void Renderer_UpdateEffects(uint32_t now)
{
    unsigned i;  /* Effect slot. */
    int live=0;  /* Any effect still visible. */
    if(result_mode>=0) return;
    for(i=0;i<FX_COUNT;++i) {
        Effect *e=&next.fx[i];  /* Effect being advanced. */
        uint32_t age;  /* Elapsed milliseconds since this effect began. */
        if(!e->kind) continue;
        age=now-e->start;
        if(age>=(e->kind==2?360u:160u)) e->kind=0;
        else {
            e->phase=(uint8_t)(age/(e->kind==2?60u:40u));
            live=1;
        }
    }
    commit_scene();
    if(!live && pending>=0) Renderer_ShowResult((RendererResult)pending);
}

/* Return one bit of WIN or LOSE at the unscaled row and column. */
static uint8_t ResultPixel(uint8_t win, uint8_t row, uint8_t col)
{
    const uint16_t *letter;  /* One of the four LOSE glyphs. */
    if (win) return (uint8_t)((Bitmap_WIN[row] >> (31u-col)) & 1ul);
    switch (col/16u) {
        case 0: letter=Bitmap_L; break;
        case 1: letter=Bitmap_O; break;
        case 2: letter=Bitmap_S; break;
        default: letter=Bitmap_E; break;
    }
    return (uint8_t)((letter[row] >> (15u-col%16u)) & 1u);
}

/* Center a win or loss message and rotate it for the upper player. */
static void ResultBanner(uint8_t player, uint8_t win)
{
    /* Track the glyph width, scale, row, column and first column of a filled
     * run. */
    uint8_t width=win?32u:64u, scale=3u, r,c,first;
    uint16_t color=win?COLOR_GREEN:COLOR_DARKGRAY;  /* Text and border color. */
    uint16_t x=(320u-width*scale)/2u;  /* Centered text origin in pixels. */
    uint16_t y=player==2u?96u:336u;  /* Text row for the selected seat. */
    Siqi_ST7796_FillRect(48u,y-12u,224u,72u,COLOR_WHITE);
    Siqi_ST7796_FillRect(48u,y-12u,224u,4u,color);
    Siqi_ST7796_FillRect(48u,y+56u,224u,4u,color);
    Siqi_ST7796_FillRect(48u,y-12u,4u,72u,color);
    Siqi_ST7796_FillRect(268u,y-12u,4u,72u,color);
    /* Combine adjacent lit glyph pixels into a single rectangle. */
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

/* Draw twelve points around (x,y) using the requested RGB565 color. */
static void Firework(uint16_t x,uint16_t y,uint16_t color)
{
    /* Offsets from the firework center in display pixels. */
    static const int8_t offset[12][2]={{0,-16},{8,-14},{14,-8},{16,0},
        {14,8},{8,14},{0,16},{-8,14},{-14,8},{-16,0},{-14,-8},{-8,-14}};
    uint8_t i;  /* Point index. */
    Siqi_ST7796_FillRect(x-2u,y-2u,5u,5u,COLOR_YELLOW);
    for(i=0u;i<12u;++i)
        Siqi_ST7796_FillRect((uint16_t)((int16_t)x+offset[i][0]),
            (uint16_t)((int16_t)y+offset[i][1]),3u,3u,color);
}

/* Center the rotated draw message using each letter's visible width. */
static void peace(void)
{
    /* Glyphs in reading order. The two E positions share one mask. */
    static const uint16_t *const letters[] = {
        Bitmap_P, Bitmap_E, Bitmap_A, Bitmap_C, Bitmap_E
    };
    /* Visible columns only. A's two full-width crossbar rows extend
     * beyond its 12-column legs. Ignore those four trailing bits. */
    static const uint8_t width[] = {13, 11, 12, 13, 11};
    enum { SCALE = 3, GAP = 4, LETTERS = 5 };
    /* Glyph, row, column and word length. */
    unsigned i, r, c, length = (LETTERS-1)*GAP;
    /* Origin of the next rotated glyph. */
    unsigned x = (SIQI_LCD_WIDTH-16u*SCALE)/2u, y;
    for (i=0; i<LETTERS; ++i) length += width[i];
    y = (SIQI_LCD_HEIGHT-length*SCALE)/2u;
    /* Rotate the whole word clockwise about the display center. */
    for (i=0; i<LETTERS; ++i) {
        for (r=0; r<16; ++r)
            for (c=0; c<width[i]; ++c)
                if (letters[i][r] & (0x8000u >> c))
                    fill(x+(15u-r)*SCALE,y+c*SCALE,SCALE,SCALE,COLOR_BLUE);
        y += (width[i]+GAP)*SCALE;
    }
}

/* Keep both the burst and its 35px cleanup box outside the draw banner. */
static unsigned firework_x(unsigned phase)
{
    /* Safe centers for each draw phase. */
    static const uint8_t draw_x[4] = {65, 107, 213, 255};
    return result_mode == RENDERER_DRAW ? draw_x[phase] : 65u+60u*phase;
}

/* Update the fireworks from elapsed result time in milliseconds. */
void Renderer_UpdateResult(uint32_t elapsed_ms)
{
    /* Current animation phase. */
    uint8_t phase = (uint8_t)((elapsed_ms / 180u) % 4u);
    unsigned i, j;  /* Seat and burst indices. */
    if (result_mode < 0 || phase == fire_phase) return;
    for (i=1; i<=2; ++i) {
        if (result_mode && (unsigned)result_mode != i) continue;
        for (j=0; j<2; ++j) {
            /* Burst row. */
            unsigned y = i==1 ? (j ? 430 : 286) : (j ? 190 : 50);
            if (fire_phase < 4)
                Siqi_ST7796_FillRect(firework_x(fire_phase)-16u,y-16,35,35,SKY);
            Firework(firework_x(phase),y,(phase+j)%2 ? COLOR_CYAN : COLOR_ORANGE);
        }
    }
    fire_phase = phase;
}

/* Defer the result until the final effect ends, then clear the playfield. */
void Renderer_ShowResult(RendererResult result)
{
    if (result != RENDERER_DRAW && result != RENDERER_P1_WIN &&
        result != RENDERER_P2_WIN) return;
    if (result_mode >= 0) return;
    {
        unsigned i;  /* Look for an effect that is still visible. */
        for(i=0;i<FX_COUNT;++i) if(current.fx[i].kind) {
            pending=(int)result;
            return;
        }
    }
    pending=-1;
    result_mode = (int)result;
    fire_phase = 255;
    memset(&next,0,sizeof next);
#if CLOUD_COUNT
    /* Retire the cloud layer once, leaving clean sky for the banners. */
    for(unsigned i=0;i<CLOUD_COUNT;++i) next.cloud_x[i]=302;
#endif
    commit_scene();
    if (result == RENDERER_DRAW) peace();
    else {
        ResultBanner(1,result == RENDERER_P1_WIN);
        ResultBanner(2,result == RENDERER_P2_WIN);
    }
    Renderer_UpdateResult(0);
}


/* Return one when the renderer has entered result mode. */
uint8_t Renderer_ResultVisible(void)
{
    return result_mode >= 0;
}
