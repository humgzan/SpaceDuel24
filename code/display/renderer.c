#include <stdint.h>
#include "renderer.h"
#include "siqi_st7796.h"
#include "graphics_assets.h"

#define HUD_ENERGY_X 6u
#define HUD_ENERGY_W 8u
#define HUD_ENERGY_H 190u
#define HUD_P2_BAR_Y 25u
#define HUD_P1_BAR_Y 265u
#define HUD_HEART_X 302u
#define HUD_HEART_STEP 60u
#define HUD_P2_HEART_Y 44u
#define HUD_P1_HEART_Y 284u
#define COLOR_DEAD_HEART COLOR_LIGHTGRAY

static uint8_t hearts_prev[2]={255u,255u};
static uint8_t energy_prev[2]={255u,255u};
static uint8_t seconds_prev=255u;
static const uint8_t hearts_bitmap[8]={0x66u,0xFFu,0xFFu,0x7Eu,0x3Cu,0x18u,0x00u,0x00u};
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
static uint8_t reverse8(uint8_t value)
{
    uint8_t i,r=0u;
    for(i=0;i<8u;++i) {r=(uint8_t)(r<<1);r|=(uint8_t)(value&1u);value>>=1;}
    return r;
}
static void draw_heart(uint16_t x,uint16_t y,uint16_t color,uint8_t rot180)
{
    uint8_t r,c,mask,first,ink;
    for(r=0;r<8u;++r) {
        mask=hearts_bitmap[rot180 ? (uint8_t)(7u-r) : r];
        if(rot180) mask=reverse8(mask);
        c=0u;
        while(c<8u) {
            ink=(uint8_t)((mask>>(7u-c))&1u);first=c;
            while(c<8u && (((mask>>(7u-c))&1u)==ink)) ++c;
            Siqi_ST7796_FillRect((uint16_t)(x+2u*first),(uint16_t)(y+2u*r),
                                  (uint16_t)(2u*(c-first)),2u,
                                  ink ? color : COLOR_WHITE);
        }
    }
}
static void draw_digit(uint16_t x,uint16_t y,uint8_t digit,uint8_t rot180)
{
    uint8_t r,c,rr,cc,bits;
    if(digit>9u) return;
    for(r=0;r<7u;++r){
        bits=digit_bitmap[digit][rot180 ? (uint8_t)(6u-r):r];
        for(c=0;c<6u;++c){
            cc=rot180 ? (uint8_t)(5u-c):c;
            rr=(uint8_t)((bits>>(5u-cc))&1u);
            Siqi_ST7796_FillRect((uint16_t)(x+2u*c),(uint16_t)(y+2u*r),
                                  2u,2u,rr ? COLOR_BLACK : COLOR_WHITE);
        }
    }
}
void Renderer_Init(void)
{
    hearts_prev[0]=hearts_prev[1]=255u;
    energy_prev[0]=energy_prev[1]=255u;
    seconds_prev=255u;
    Siqi_ST7796_FillScreen(COLOR_WHITE);
    Renderer_SetEnergy(1u,100u);Renderer_SetEnergy(2u,100u);
    Renderer_SetHearts(1u,3u);Renderer_SetHearts(2u,3u);
    Renderer_SetTimer(30u);
}
void Renderer_SetHearts(uint8_t player,uint8_t remaining)
{
    uint8_t i,idx,old;
    uint16_t top;
    if(player!=1u && player!=2u) return;
    if(remaining>3u) remaining=3u;
    idx=(uint8_t)(player-1u);old=hearts_prev[idx];
    if(old==remaining)return;
    top=(player==2u)?HUD_P2_HEART_Y:HUD_P1_HEART_Y;
    for(i=0;i<3u;++i){
        if(old==255u || ((i<old)!=(i<remaining)))
            draw_heart(HUD_HEART_X,(uint16_t)(top+HUD_HEART_STEP*i),
                       (i<remaining)?COLOR_RED:COLOR_DEAD_HEART,
                       (uint8_t)(player==2u));
    }
    hearts_prev[idx]=remaining;
}
void Renderer_SetEnergy(uint8_t player,uint8_t energy)
{
    uint16_t top,full,empty;
    uint8_t idx;
    if(player!=1u && player!=2u)return;
    if(energy>100u)energy=100u;
    idx=(uint8_t)(player-1u);
    if(energy_prev[idx]==energy)return;
    full=(uint16_t)((uint32_t)HUD_ENERGY_H*energy/100u);
    empty=(uint16_t)(HUD_ENERGY_H-full);
    top=(player==2u)?HUD_P2_BAR_Y:HUD_P1_BAR_Y;
    if(player==2u){
        Siqi_ST7796_FillRect(HUD_ENERGY_X,top,HUD_ENERGY_W,full,COLOR_BLUE);
        Siqi_ST7796_FillRect(HUD_ENERGY_X,(uint16_t)(top+full),HUD_ENERGY_W,empty,COLOR_LIGHTGRAY);
    }else{
        Siqi_ST7796_FillRect(HUD_ENERGY_X,top,HUD_ENERGY_W,empty,COLOR_LIGHTGRAY);
        Siqi_ST7796_FillRect(HUD_ENERGY_X,(uint16_t)(top+empty),HUD_ENERGY_W,full,COLOR_BLUE);
    }
    energy_prev[idx]=energy;
}
void Renderer_SetTimer(uint8_t seconds)
{
    uint8_t tens,ones;
    if(seconds>99u)seconds=99u;
    if(seconds_prev==seconds)return;
    tens=(uint8_t)(seconds/10u);ones=(uint8_t)(seconds%10u);
    /* For the opposite player the entire two-digit string rotates. */
    draw_digit(161u,6u,tens,1u);draw_digit(146u,6u,ones,1u);
    draw_digit(146u,460u,tens,0u);draw_digit(161u,460u,ones,0u);
    seconds_prev=seconds;
}
void Renderer_DrawShip(uint8_t player,uint16_t x,uint16_t y)
{
    if(player==1u) Siqi_ST7796_DrawSprite16(x,y,Sprite_P1_Up,3u);
    else if(player==2u) Siqi_ST7796_DrawSprite16(x,y,Sprite_P2_Down,3u);
}
void Renderer_DrawBullet(uint8_t player,uint16_t x,uint16_t y)
{
    if(player==1u) Siqi_ST7796_FillRect(x,y,8u,8u,COLOR_CYAN);
    else if(player==2u) Siqi_ST7796_FillRect(x,y,8u,8u,COLOR_RED);
}
void Renderer_ClearBullet(uint16_t x,uint16_t y)
{
    Siqi_ST7796_FillRect(x,y,8u,8u,COLOR_WHITE);
}
