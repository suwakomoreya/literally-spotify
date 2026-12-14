#pragma once
#include <raylib.h>
#include <cmath>
#include <string>
#include <vector>
int screenw = 1280;
int screenh = 720;
bool dragging = false;
Rectangle* activeDragBox = nullptr; 
Vector2* activeDragOffset = nullptr; 
Rectangle* inertiaBox = nullptr; // which window shoudl keep moving 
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
    Rectangle progressBar;
    float progress = .7f;
    std::string Artist;
    
    std::string Album;
    std::string Song;

    //saarch results
    Rectangle viewarea;
    float contentHeight = 1200.0f;
    float scrolly = 0.0f;
    float maxSCroll = contentHeight - viewarea.height;
    float barWidth = 16.0f;


};
struct searchBar{
    Rectangle bounds;
    Color windowbg = {255,255,255,125};
    Vector2 dragOffset;

    Rectangle backdrop;
    Rectangle searchbar;

    float scrollOffset = 0.0f;
    float contentheight = 0.0f;
    std::vector<std::string> results;
    std::string query;
    bool focused = false;
    Texture2D searchButton;

};
playWindow playWin;
searchBar sbar;

inline void dragObjects(Rectangle& box, bool& dragging, Vector2& offset, Vector2& mouse);

// currently will only carry hardcoded values since spoti sdk isnt implemented but future me take note
void pullSongData(){
    songImage = LoadImage("literally-spotify/assets/songalbum.png");
    playWin.songArtT = LoadTextureFromImage(songImage);

    ImageBlurGaussian(&songImage,3);
    playWin.songImageT = LoadTextureFromImage(songImage);

}
//srarch bar

void initSearch(){
    sbar.bounds = {(static_cast<float>(screenw)/4),(static_cast<float>(screenh)/5),320,506};
    sbar.searchbar = {(sbar.bounds.x+11),(sbar.bounds.y+11),300,56};
    sbar.searchButton = LoadTexture("");
}
void updateSearch(Vector2 mouse){
    // dragObjects(sbar.bounds,dragging,sbar.dragOffset,mouse);.
    sbar.searchbar = {(sbar.bounds.x+11),(sbar.bounds.y+11),300,56};
    
    // 

}
void drawSearch(){
    DrawRectangleRounded(sbar.bounds,.1f,16,sbar.windowbg);
    DrawRectangleRounded(sbar.searchbar,1,16,WHITE);
    
}



//play musicncg area
void initPlay(){
    playWin.bounds = {(static_cast<float>(screenw))/3,(static_cast<float>(screenh))/5,480,435};
    playWin.backdrop = {(static_cast<float>(playWin.bounds.x)+23),(static_cast<float>(playWin.bounds.y)+20),439,332};
    playWin.menuBackdrop = {(static_cast<float>(playWin.backdrop.x-5)),(static_cast<float>(playWin.backdrop.y)),449,66};
    playWin.songArt = {(static_cast<float>(playWin.backdrop.x+20)),(static_cast<float>(playWin.backdrop.y+14)),395,306};
    playWin.timeBar = {(static_cast<float>(playWin.menuBackdrop.x+13)),(static_cast<float>(playWin.menuBackdrop.y+40)),425,12};
    playWin.progressBar = {playWin.timeBar.x,playWin.timeBar.y,playWin.timeBar.width,playWin.timeBar.height};

    

}
void updatePlay(Vector2 mouse ){
    // dragObjects(playWin.bounds,dragging,playWin.dragOffset,mouse);
    playWin.backdrop = {(static_cast<float>(playWin.bounds.x)+23),(static_cast<float>(playWin.bounds.y)+20),439,332};
    playWin.menuBackdrop = {(static_cast<float>(playWin.backdrop.x-5)),(static_cast<float>(playWin.backdrop.y + playWin.backdrop.height + 5)),449,66};
    playWin.songArt = {(static_cast<float>(playWin.backdrop.x+20)),(static_cast<float>(playWin.backdrop.y+14)),395,306};
    playWin.timeBar = {(static_cast<float>(playWin.menuBackdrop.x+13)),(static_cast<float>(playWin.menuBackdrop.y+40)),425,12};
    playWin.progressBar = {playWin.timeBar.x,playWin.timeBar.y,(playWin.timeBar.width * playWin.progress),playWin.timeBar.height};

    //artist song and album updates will be w spotify api
    playWin.Artist = "Wave To Earth";
    playWin.Album = "0.02 Summer Flows";
    playWin.Song = "Seasons";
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
    DrawRectangleRounded(playWin.timeBar,1.0f,16,{255,255,255,255});
    DrawRectangleRounded(playWin.progressBar,1.0f,16, {199,255,252,255});

    DrawTextEx(userfont,playWin.Artist.c_str(),{playWin.timeBar.x, playWin.menuBackdrop.y+10},15,.5f,{199,255,252,255});
    DrawTextEx(userfont,TextFormat("%s : %s", playWin.Album.c_str(), playWin.Song.c_str()),{playWin.timeBar.x,playWin.menuBackdrop.y+23},15,.5f,{199,255,252,255});
    //go back
    DrawCircleV({playWin.timeBar.x + playWin.timeBar.width * 0.75f, playWin.timeBar.y - 20},13.0f,WHITE);
    //play (13 r * 2)
    DrawCircleV({playWin.timeBar.x+ playWin.timeBar.width * 0.75f - 26 - 5, playWin.timeBar.y - 20}, 13.0f, WHITE);
    //skip
    DrawCircleV({playWin.timeBar.x+playWin.timeBar.width * .75f - 54 - 10, playWin.timeBar.y - 20}, 13.0f, WHITE);

}

inline void dragObjects(Vector2& mouse){
    const float smooth = 20.0f; 
    const float friction = 7.0f;
    float t = 1.0f - expf(-smooth*GetFrameTime());
    

    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        activeDragBox = nullptr; 
        if(CheckCollisionPointRec(mouse,sbar.bounds)){
            activeDragBox = &sbar.bounds;
            activeDragOffset = &sbar.dragOffset;
        }
        else if (CheckCollisionPointRec(mouse,playWin.bounds)){
            activeDragBox = &playWin.bounds;
            activeDragOffset = &playWin.dragOffset;
        }
        if(activeDragBox!= nullptr){
            inertiaBox = activeDragBox;
            dragVelocity = {0,0};
            activeDragOffset->x = mouse.x - activeDragBox->x;
            activeDragOffset->y = mouse.y - activeDragBox->y;
        }
    }

    if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
        activeDragBox = nullptr;
    }
    if(activeDragBox != nullptr){
        float oldx = activeDragBox->x;
        float oldy = activeDragBox->y;

        float targetX = mouse.x - activeDragOffset->x;
        float targetY = mouse.y - activeDragOffset->y;
        /*
        box.x = mouse.x - offset.x;
        box.y = mouse.y - offset.y;
        
        box.x += (targetX - box.x)* t;
        box.y += (targetY - box.y) * t;
        */
        activeDragBox->x += (targetX - activeDragBox->x) * t;
        activeDragBox->y += (targetY - activeDragBox->y) * t;

        if(GetFrameTime() >0.0f ){
            dragVelocity.x = ((activeDragBox->x - oldx) / t)*5;
            dragVelocity.y = ((activeDragBox->y - oldy) / t)*5;
        }
    }
    else if(inertiaBox != nullptr){
        dragVelocity.x *= expf(-friction* GetFrameTime());
        dragVelocity.y *= expf(-friction* GetFrameTime());

        inertiaBox->x += dragVelocity.x * GetFrameTime();
        inertiaBox->y += dragVelocity.y * GetFrameTime();
    }
}