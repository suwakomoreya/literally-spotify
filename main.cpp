#include <raylib.h>
#include <curl/curl.h>
// #include <windows.h>
// #include <wrl.h>
// #include <WebView2.h>

// headers
#include "src/raylibs/uservar.h"
#include "src/raylibs/ui.h"
#include <filesystem>
#include <iostream>

int main(){
    InitWindow(screenw,screenh,"spotioo");
    SetExitKey(KEY_ESCAPE);
    SetTargetFPS(60);
    HideCursor();
    userfont = LoadFont("assets/fonts/SpotifyMix-Bold.ttf");
    Vector2 mouseimg = {-100.0f,-100.0f};
    ImageBlurGaussian(&backgroundimage,10);
    Texture2D background = LoadTextureFromImage(backgroundimage);
    std::cout << std::filesystem::current_path() << std::endl;
    if(background.id == 0){
        TraceLog(LOG_ERROR,"background failed to load");
    }
    
    // user editable variables.
    mousecolor = BLACK;

    initPlay();
    initSearch();
    for(int i =0; i<30;i++){
        sbar.results.push_back({"Seasons","Wave to Earth", "0.02 Summer Flows", 4});
    }
    pullSongData();
    while(!WindowShouldClose()){
        mouseimg = GetMousePosition();
        dragObjects(mouseimg);
        updatePlay(mouseimg, sbar.results[0]);
        //header inits

        BeginDrawing();
            ClearBackground(BLACK);
            DrawTexturePro(background,{0,0,static_cast<float>(screenw),static_cast<float>(screenh)},{0,0,static_cast<float>(screenw),static_cast<float>(screenh)},{0,0},0.0f,{255,255,255,255});
            
            updateSearch(mouseimg);
            drawPlay(sbar.results[0]);
            drawSearch();

            if(!IsCursorOnScreen()){
                mousecolor = RED;
            }
            else{
                mousecolor = BLACK;
            }
            DrawCircleV(mouseimg, 5 , mousecolor);
            
            //test tools;
            if(IsKeyPressed(KEY_R)){
                playWin.bounds.x = screenw/3;
                playWin.bounds.y = screenh/5;
            }
            
        EndDrawing();
    }    
    UnloadTexture(background);
    return 0;
}

