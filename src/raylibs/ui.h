#pragma once
#include <raylib.h>
#include <cmath>
int screenw = 1280;
int screenh = 720;
bool dragging = false;
Vector2 dragVelocity = {0,0};

struct playWindow{
    Rectangle bounds;
    Color windowbg = BLUE;
    Vector2 dragOffset;


};
playWindow playWin;
inline void dragObjects(Rectangle& box, bool& dragging, Vector2& offset, Vector2& mouse);

void initPlay(){
    playWin.bounds = {(static_cast<float>(screenw))/2,(static_cast<float>(screenh))/2,300,200};

}
void updatePlay(bool& dragging, Vector2 mouse ){
    dragObjects(playWin.bounds,dragging,playWin.dragOffset,mouse);
}
void drawPlay(){
    DrawRectangleRec(playWin.bounds, playWin.windowbg);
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