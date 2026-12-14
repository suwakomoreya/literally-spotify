#include <raylib.h>
#include <algorithm>
#include <cstdio>
int main(){
    InitWindow(800,600,"raylib test scissor");
    SetTargetFPS(60);
    Rectangle viewarea = {150,100,480,400};
    float contentHeight = 1200.0f;
    float scrollY = 0.0f;
    float maxScroll = contentHeight-viewarea.height;
    
    float barWidth = 16.0f;
    bool isDragging = false;
    float dragYoffset = 0.0f;
    while(!WindowShouldClose()){
        Vector2 mouse = GetMousePosition();
        if(CheckCollisionPointRec(mouse,viewarea)){
            scrollY -= GetMouseWheelMove() * 30.0f;
        }

        float thumbHeight = (viewarea.height / contentHeight)* viewarea.height;
        float scrollRatio = (maxScroll > 0) ? (scrollY/ maxScroll) : 0.0f;
        float thumbY = viewarea.y + scrollRatio * (viewarea.height - thumbHeight);

        Rectangle thumbrec = {
            viewarea.x + viewarea.width - barWidth,
            thumbY,
            barWidth,
            thumbHeight
        };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, thumbrec)){
            isDragging = true;
            dragYoffset = mouse.y - thumbrec.y;
        }
        if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
            isDragging = false;

        }
        if(isDragging){
            float newThumbY = mouse.y - dragYoffset;
            float trackSpace = viewarea.height - thumbHeight;
            float newRatio =(trackSpace>0) ? ((newThumbY-viewarea.y)/ trackSpace) : 0.0f;
            scrollY = newRatio* maxScroll;
        }

        scrollY = std::clamp(scrollY, 0.0f, maxScroll);
        thumbrec.y = viewarea.y + (scrollY/ maxScroll) * (viewarea.height - thumbHeight);

        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawText("testing scissormode dragging",150,60,20,BLACK);
            DrawRectangleRec(viewarea,LIGHTGRAY);

            BeginScissorMode((int)viewarea.x,(int)viewarea.y,(int)viewarea.width,(int)viewarea.height);
            for(int i =0;i<30;i++){
                float itemY = viewarea.y + (i * 40.0f) - scrollY;

                if(itemY+35< viewarea.y || itemY > viewarea.y + viewarea.height){
                    continue;
                }
                DrawRectangle((int)viewarea.x + 10, (int)itemY + 5, (int)(viewarea.width - barWidth -20),30,SKYBLUE);
                char label[32];
                std::snprintf(label,sizeof(label),"list item #%d", i +1);
                }
            EndScissorMode();
            DrawRectangle((int)(viewarea.x + viewarea.width - barWidth), (int)viewarea.y, (int)barWidth, (int)viewarea.height, GRAY);
            DrawRectangleRec(thumbrec,isDragging? MAROON: DARKGRAY);
            DrawRectangleLinesEx(viewarea,2,BLACK);
            EndDrawing();
    }
    CloseWindow();
}