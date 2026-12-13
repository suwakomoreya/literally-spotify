#pragma once
#include <raylib.h>
#include <cmath>
int screenw = 1280;
int screenh = 720;
bool dragging = false;
Vector2 dragVelocity = {0,0};

Image songImage;
struct playWindow{
    Rectangle bounds;
    Color windowbg = {0,0,255,0};
    Vector2 dragOffset;
    
    Texture2D songImageT;
    Texture2D songArtT;
    Rectangle backdrop;
    Rectangle menuBackdrop;
    Rectangle songArt;
    Rectangle timeBar;
    float progres = .35f;

};
playWindow playWin;

inline void dragObjects(Rectangle& box, bool& dragging, Vector2& offset, Vector2& mouse);

// currently will only carry hardcoded values since spoti sdk isnt implemented but future me take note
void pullSongData(){
    songImage = LoadImage("assets/songalbum.png");
    playWin.songArtT = LoadTextureFromImage(songImage);

    ImageBlurGaussian(&songImage,3);
    playWin.songImageT = LoadTextureFromImage(songImage);
}
//play musicncg area
void initPlay(){
    playWin.bounds = {(static_cast<float>(screenw))/3,(static_cast<float>(screenh))/5,480,435};
    playWin.backdrop = {(static_cast<float>(playWin.bounds.x)+23),(static_cast<float>(playWin.bounds.y)+20),439,332};
    playWin.menuBackdrop = {(static_cast<float>(playWin.backdrop.x-5)),(static_cast<float>(playWin.backdrop.y)),449,66};
    playWin.songArt = {(static_cast<float>(playWin.backdrop.x+20)),(static_cast<float>(playWin.backdrop.y+14)),395,306};
    playWin.timeBar = {(static_cast<float>(playWin.menuBackdrop.x+24)),(static_cast<float>(playWin.menuBackdrop.y+24)),12,405};
}
void updatePlay(bool& dragging, Vector2 mouse ){
    dragObjects(playWin.bounds,dragging,playWin.dragOffset,mouse);
    playWin.backdrop = {(static_cast<float>(playWin.bounds.x)+23),(static_cast<float>(playWin.bounds.y)+20),439,332};
    playWin.menuBackdrop = {(static_cast<float>(playWin.backdrop.x-5)),(static_cast<float>(playWin.backdrop.y + playWin.backdrop.height + 5)),449,66};
    playWin.songArt = {(static_cast<float>(playWin.backdrop.x+20)),(static_cast<float>(playWin.backdrop.y+14)),395,306};
    playWin.timeBar = {(static_cast<float>(playWin.menuBackdrop.x+24)),(static_cast<float>(playWin.menuBackdrop.y+24)),12,405};
}
void drawPlay(){
    DrawRectangleRec(playWin.bounds, playWin.windowbg);
    DrawTexturePro(playWin.songImageT,{0,0,
        static_cast<float>(playWin.songImageT.width),
        static_cast<float>(playWin.songImageT.height)},
        playWin.bounds,{0,0},0.0f,{255,255,255,100});
    DrawRectangleRec(playWin.backdrop, {255,255,255,163});
    DrawRectangleRec(playWin.menuBackdrop, {255,255,255,163});
    DrawTexturePro(playWin.songArtT,{
        0,0,
        static_cast<float>(playWin.songImageT.width),
        static_cast<float>(playWin.songImageT.height)},
        playWin.songArt,{0,0},0.0f,{255,255,255,255}
    );
    DrawRectanglePro(playWin.timeBar,{0,0},270,WHITE);
}

void initSearch(){
    
}
inline void dragObjects(Rectangle& box, bool& dragging, Vector2& offset, Vector2& mouse){
    const float smooth = 20.0f; 
    const float friction = 7.0f;
    float t = 1.0f - expf(-smooth*GetFrameTime());
    

    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        if(CheckCollisionPointRec(mouse,box)){
            dragging = true;
            dragVelocity = {0,0};
            offset.x = mouse.x - box.x;
            offset.y = mouse.y - box.y;
        }
    }
    if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
        dragging = false;
    }
    if(dragging){
        float oldx = box.x;
        float oldy = box.y;

        float targetX = mouse.x - offset.x;
        float targetY = mouse.y - offset.y;
        /*
        box.x = mouse.x - offset.x;
        box.y = mouse.y - offset.y;
        */
        box.x += (targetX - box.x)* t;
        box.y += (targetY - box.y) * t;

        if(GetFrameTime() >0 ){
            dragVelocity.x = ((box.x - oldx) / t)*5;
            dragVelocity.y = ((box.y - oldy) / t)*5;
        }
    }
    else{
        dragVelocity.x *= expf(-friction* GetFrameTime());
        dragVelocity.y *= expf(-friction* GetFrameTime());

        box.x += dragVelocity.x * GetFrameTime();
        box.y += dragVelocity.y * GetFrameTime();
    }
}