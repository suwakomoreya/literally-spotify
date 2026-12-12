#include <raylib.h>
// #include <windows.h>
// #include <wrl.h>
// #include <WebView2.h>

// headers
#include "src/raylibs/uservar.h"
int screenw = 1280;
int screenh = 720;

int main(){
    InitWindow(screenw,screenh,"spotioo");
    SetExitKey(KEY_ESCAPE);
    SetTargetFPS(60);
    Vector2 mouseimg = {-100.0f,-100.0f};
    // user editable variables.
    mousecolor = BLACK;
    while(!WindowShouldClose()){
        mouseimg = GetMousePosition();
        
        BeginDrawing();
            ClearBackground(RAYWHITE);
            if(!IsCursorOnScreen()){
                mousecolor = RED;
            }
            else{
                mousecolor = BLACK;
            }
            DrawCircleV(mouseimg, 40 , mousecolor);

        EndDrawing();
    }    
    return 0;
}

