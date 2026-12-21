#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <curl/curl.h>
#include <raylib.h>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
int screenw = 1280;
int screenh = 720;
bool dragging = false;
Rectangle* activeDragBox = nullptr; 
Vector2* activeDragOffset = nullptr; 
Rectangle* inertiaBox = nullptr; // which window shoudl keep moving 
Vector2 dragVelocity = {0,0};

Image songImage;
inline float hoverstepps(float current, bool on, float speed = 14.0f) // speed is lowkey self explanatory but it changes how fast the hover changes
{   float target = on ? 1.0f : 0.0f;
    float t = 1.0f - expf(-speed * GetFrameTime());
    return current + (target - current) *t;
 //  0-1 with 1 being hovered and 0 being not hovered.
}
// mix colors together so we can fade instead of like straight snappin to colors cuz we want a hover yo. (ai told me itll be cool to us this);
inline Color mixColor(Color a, Color b, float t){
    t = std::clamp(t, 0.0f, 1.0f);
    return {
        (unsigned char)(a.r + (b.r - a.r)*t),
        (unsigned char)(a.g + (b.g - a.g) * t),
        (unsigned char)(a.b + (b.a - a.b) * t),
        (unsigned char)(a.a +(b.a - a.a)*t)
    };

}
// im making it bigger (i gotta write all this down now cause i looked at my ui code and genuinely its understandable but i hate looking through it to understand stuff)
inline Rectangle growRect(Rectangle r, float px){
    return{r.x-px,r.y-px,r.width+px*2,r.height+px*2};


}



struct trackInfo{
    std::string Trackname;
    std::string Artist;
    std::string Album;
    std::string trackId;
    std::string uri;
    std::string albumimageurl;
    Rectangle bounds;
    bool hovered;
    float hoverT =0.0f; //fadeamt
};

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

    //saarch results
    Rectangle viewarea;
    float contentHeight = 1200.0f;
    float scrolly = 0.0f;
    float maxSCroll = contentHeight - viewarea.height;
    float barWidth = 16.0f;
    
    // fo hoveruh
    Vector2 btnCenters[3] ={}; //its my 3 buttons (012 in order)
    float btnHover[3] ={0,0,0};
    Rectangle timebarhit; //its easier to hover over when its taller than the bar  (cause really u want to make it easy to interact w)
    float timebarhover =0.0f;
    float arthover = 0.0f; //thinking abt it its kinda stupid to have the art be hoverable but i guess my ui is kinda jiggly alreayd anyays sp
    Rectangle artistext;
    Rectangle albumtext;
    float artisthover = 0.0f;
    float albumhover = 0.0f;
    float windowhover = 0.0f;

};
struct searchBar{
    Rectangle bounds;
    Color windowbg = {255,255,255,125};
    Vector2 dragOffset;

    Rectangle backdrop;
    Rectangle searchbar;
    //results
    Rectangle resultsArea;
    
    Rectangle scrollTrack;
    Rectangle scrollThumb;

    float scrollOffset = 0.0f;
    float contentheight = 0.0f;
    float rowHeight = 60.0f;
    bool scrollBardragging =false;
    float scrollBardragoffset = 0.0f;

    std::vector<trackInfo> results;
    std::string query;
    bool focused = false;
    Texture2D searchButton;
    // hover stuff for dis 
    float searchbarhover = 0.0f;
    float focusT =0.0f;
    float thumbhover= 0.0f;
    float trackhover = 0.0f;

};
playWindow playWin;
searchBar sbar;
SpotifyTrack currenttrack;
bool hasCurrenttrack = false;
std::string trackIdv = "0";
inline void dragObjects(Rectangle& box, bool& dragging, Vector2& offset, Vector2& mouse);
// Texture2D downloadalbumart(const std::string& url);
void updateScrollBar();
// currently will only carry hardcoded values since spoti sdk isnt implemented but future me take note
void pullSongData(){
    songImage = LoadImage("assets/songalbum.png");
    // songimaget = LoadImage( )
    // playWin.songArtT = LoadTextureFromImage(songImage);
    playWin.songArtT = LoadTextureFromImage(songImage);
    playWin.songImageT = LoadTextureFromImage(songImage);
    // ImageBlurGaussian(&songImage,3);
   //  playWin.songImageT = downloadalbumart(currenttrack.albumImageUrl); // LoadTextureFromImage(songImage);
    // Texture2D songlol = downloadalbumart(currenttrack.albumImageUrl);
    UnloadImage(songImage);
}
/*// pulling image data from memory from the given url (which is the albumurl from spotify and the selected track)
Texture2D downloadalbumart(const std::string& url){
    std::vector<unsigned char> imageData;
    CURL* curl = curl_easy_init();
    if(!curl){
        throw std::runtime_error("failed to init curl");
        return {};
    }
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeImageData);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &imageData);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

    CURLcode result = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    if(result != CURLE_OK || imageData.empty()){
        return{};
    }

    Image image = LoadImageFromMemory(".jpg",imageData.data(),imageData.size());
    if(!IsImageValid(image)){
        return{};
    }
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    return texture;
}*/
//searchbar
void initSearch(){
    sbar.bounds = {(static_cast<float>(screenw)/4),(static_cast<float>(screenh)/5),320,506};
    sbar.searchbar = {(sbar.bounds.x+11),(sbar.bounds.y+11),300,56};
    sbar.resultsArea = {sbar.searchbar.x+2, sbar.bounds.y + 80, 286, 410};
    sbar.scrollTrack = {sbar.resultsArea.x + sbar.resultsArea.width + 4, sbar.resultsArea.y,6,sbar.resultsArea.height};

    sbar.searchButton = LoadTexture("");
}
void updateSearch(Vector2 mouse){
    // dragObjects(sbar.bounds,dragging,sbar.dragOffset,mouse);.
    sbar.searchbar = {(sbar.bounds.x+11),(sbar.bounds.y+11),300,56};
    if(CheckCollisionPointRec(mouse,sbar.searchbar)){
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            sbar.focused = true;
        }
    }
    else if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        sbar.focused = false;
    }

    if(sbar.focused){
        int key = GetCharPressed();
        while(key>0){
            if(key>=32&&key<=125){
                sbar.query += (char)key;
            }
            key = GetCharPressed();
        }
        if(IsKeyPressed(KEY_BACKSPACE)&& !sbar.query.empty()){
            sbar.query.pop_back();
        }
        /*
        if(IsKeyPressed(KEY_ENTER)&& !sbar.query.empty()){
            sbar.focused = false;
        }*/
    }
    // do search above latuh
    sbar.resultsArea = {sbar.searchbar.x+2, sbar.bounds.y + 80, 286, 410};

    sbar.scrollTrack = {sbar.resultsArea.x + sbar.resultsArea.width + 4, sbar.resultsArea.y,
        6,
        sbar.resultsArea.height};
    // 
    updateScrollBar();
    float maxScroll = std::max(0.0f,sbar.contentheight - sbar.resultsArea.height);
    if(CheckCollisionPointRec(mouse,sbar.resultsArea)){
        sbar.scrollOffset -= GetMouseWheelMove() * 30.0f;

    }
    sbar.scrollOffset = std::clamp(sbar.scrollOffset, 0.0f, maxScroll); // lims
    /*
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(mouse, sbar.scrollThumb)){
        sbar.scrollBardragging = true;
        sbar.scrollBardragoffset = mouse.y - sbar.scrollThumb.x;
    }

    if(sbar.scrollBardragging && IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
        float newy = mouse.y - sbar.scrollBardragoffset;
        float trackmovement = sbar.scrollTrack.height - sbar.scrollThumb.height;

        newy =std::clamp(newy, sbar.scrollTrack.y,sbar.scrollTrack.y + trackmovement);
        float percentage = trackmovement> 0 ? (newy - sbar.scrollTrack.y) / trackmovement : 0.0f;
        sbar.scrollOffset = percentage * maxScroll;

    }

    if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
        sbar.scrollBardragging = false;
    }
        */
    Rectangle trackhit = growRect(sbar.scrollTrack,4);
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&& CheckCollisionPointRec(mouse,trackhit)){
        sbar.scrollBardragging = true;
        if(CheckCollisionPointRec(mouse, growRect(sbar.scrollThumb,4))){
            sbar.scrollBardragoffset = mouse.y - sbar.scrollThumb.y; //grabbed thumb

        }
        else{
            sbar.scrollBardragoffset = sbar.scrollThumb.height /2; //click track jump to it
        }
    }
    if(sbar.scrollBardragging && IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
        float newy = mouse.y - sbar.scrollBardragoffset;
        float trackmovement = sbar.scrollTrack.height - sbar.scrollThumb.height;
        newy = std::clamp(newy,sbar.scrollTrack.y,sbar.scrollTrack.y + trackmovement);
        float percentage = trackmovement > 0?  (newy - sbar.scrollTrack.y) / trackmovement : 0.0f;
        sbar.scrollOffset = percentage * maxScroll;
        updateScrollBar();
    }
    if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
        sbar.scrollBardragging = false;
    }
    bool overtrack = CheckCollisionPointRec(mouse, trackhit);
    bool overthumb = CheckCollisionPointRec(mouse, growRect(sbar.scrollThumb,4));
    sbar.searchbarhover = hoverstepps(sbar.searchbarhover, CheckCollisionPointRec(mouse, sbar.searchbar));
    sbar.focusT = hoverstepps(sbar.focusT, sbar.focused);
    sbar.trackhover = hoverstepps(sbar.trackhover, overtrack  || sbar.scrollBardragging);
    sbar.thumbhover = hoverstepps(sbar.thumbhover, overtrack || sbar.scrollBardragging);
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        if(CheckCollisionPointRec(mouse,sbar.resultsArea)){
            for(auto& song: sbar.results){
                if(CheckCollisionPointRec(mouse,song.bounds)){
                    currenttrack.name = song.Trackname;
                    currenttrack.id = song.trackId; // switch w spotify api
                    currenttrack.artist = song.Artist;
                    currenttrack.album = song.Album;
                    currenttrack.id = song.trackId;
                    currenttrack.uri = song.uri;
                    currenttrack.albumImageUrl = song.albumimageurl;
                    hasCurrenttrack = true;
                    TraceLog(LOG_INFO, "track swap");
                    
                    break;
                }
            }
        }
    }
    //making it run everyframe so the ros unhover lowk
    bool inresults = CheckCollisionPointRec(mouse, sbar.resultsArea);
    for(auto& song : sbar.results){
        song.hovered = inresults && CheckCollisionPointRec(mouse, song.bounds);
        song.hoverT = hoverstepps(song.hoverT, song.hovered);
    }
    /*
    if(CheckCollisionPointRec(mouse,sbar.resultsArea)){
        for(auto&song : sbar.results){
            if(CheckCollisionPointRec(mouse,song.bounds)){
                song.hovered = true;
            }
            else{
                song.hovered = false;
            }
        }
    }
*/
}
void drawSearchResults(){ // no more static cast bro that shits ANNOYING
    if(sbar.query.empty() && !sbar.focused){
        DrawText("Search spotify...", sbar.searchbar.x +12,sbar.searchbar.y+12,18,textColor);
    }
    DrawText(sbar.query.c_str(),sbar.searchbar.x+12,sbar.searchbar.y+12,18,textColor);
    BeginScissorMode((int)sbar.resultsArea.x,(int)sbar.resultsArea.y,(int)sbar.resultsArea.width,(int)sbar.resultsArea.height);
    float y = sbar.resultsArea.y - sbar.scrollOffset;
    for(auto& song : sbar.results){
        song.bounds = {sbar.resultsArea.x, y, sbar.resultsArea.width, sbar.rowHeight};
        DrawRectangleRec(song.bounds, mixColor(Color{255,255,255,125},hoverTint, song.hoverT));
        //text slide
        int textX = (int)(sbar.resultsArea.x + 20 + 6 * song.hoverT);
        DrawText(song.Artist.c_str(), textX, (int)y+15, 18 ,textColor);
        DrawText(song.Trackname.c_str(),textX, (int)y+35,18,textColor);
        if(song.hoverT > 0.01f) {
            float cx = sbar.resultsArea.x + sbar.resultsArea.width - 28;
            float cy = y + sbar.rowHeight/2;
            DrawCircleV({cx+1, cy}, 14.0f, Fade(WHITE, 0.9f * song.hoverT));
            DrawTriangle({cx -4, cy-7}, {cx-4, cy+7}, {cx+8 , cy}, Fade(textColor, song.hoverT));
        }
        DrawLine(sbar.resultsArea.x, y+ sbar.rowHeight, sbar.resultsArea.x + sbar.resultsArea.width, y+ sbar.rowHeight, BLACK);
        y+=sbar.rowHeight;
        
    }
    EndScissorMode();
}
void drawScrollBar(){
    DrawRectangleRounded(sbar.resultsArea,0.1f,16,{255,255,255,125});
    DrawRectangleRounded(sbar.scrollTrack,1.0f,8,{50,50,50,150});
    DrawRectangleRounded(sbar.scrollThumb,1.0f,8,{199,255,252,255});
    
}
void drawSearch(){
    
    DrawRectangleRounded(sbar.bounds,.1f,16,sbar.windowbg);
    DrawRectangleRounded(sbar.searchbar,1,16,WHITE);
    drawScrollBar();
    drawSearchResults();
    
}

void updateScrollBar(){
    sbar.contentheight = sbar.results.size() * sbar.rowHeight;
    float maxScroll = std::max(0.0f,sbar.contentheight - sbar.resultsArea.height);

    if(sbar.contentheight <= sbar.resultsArea.height){
        sbar.scrollThumb.height = sbar.scrollTrack.height;
    } // scaling for the litlte thumby hting u scroll with so the more items there are, the smaler it gets
    else{
        sbar.scrollThumb.height= sbar.scrollTrack.height * (sbar.resultsArea.height / sbar.contentheight);
    }
    //valid lim
    sbar.scrollOffset = std::clamp(sbar.scrollOffset,0.0f,maxScroll);
    //trak
    float scrollPercentage = maxScroll> 0 ? sbar.scrollOffset / maxScroll : 0.0f;
    sbar.scrollThumb.x  = sbar.scrollTrack.x;
    sbar.scrollThumb.y = sbar.scrollTrack.y + scrollPercentage * (sbar.scrollTrack.height - sbar.scrollThumb.height);
    sbar.scrollThumb.width = sbar.scrollTrack.width;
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
void updatePlay(Vector2 mouse, const trackInfo& track ){
    // dragObjects(playWin.bounds,dragging,playWin.dragOffset,mouse);
    playWin.backdrop = {(static_cast<float>(playWin.bounds.x)+23),(static_cast<float>(playWin.bounds.y)+20),439,332};
    playWin.menuBackdrop = {(static_cast<float>(playWin.backdrop.x-5)),(static_cast<float>(playWin.backdrop.y + playWin.backdrop.height + 5)),449,66};
    playWin.songArt = {(static_cast<float>(playWin.backdrop.x+20)),(static_cast<float>(playWin.backdrop.y+14)),395,306};
    playWin.timeBar = {(static_cast<float>(playWin.menuBackdrop.x+13)),(static_cast<float>(playWin.menuBackdrop.y+40)),425,12};
    playWin.progressBar = {playWin.timeBar.x,playWin.timeBar.y,(playWin.timeBar.width * playWin.progress),playWin.timeBar.height};
    if(CheckCollisionPointRec)
    //artist song and album updates will be w spotify api
    track.Artist;// = "Wave To Earth";
    track.Album; //= "0.02 Summer Flows";
    track.Trackname;// = "Seasons";
}
void drawPlay(const trackInfo& track){
    DrawRectangleRec(playWin.bounds, playWin.windowbg);
    DrawTexturePro(playWin.songArtT,{0,0,
        static_cast<float>(playWin.songArtT.width),
        static_cast<float>(playWin.songArtT.height)},
        playWin.songArt,{0,0},0.0f,{255,255,255,100});
    DrawRectangleRec(playWin.backdrop, {255,255,255,163});
    DrawRectangleRec(playWin.menuBackdrop, {255,255,255,163});
    DrawTexturePro(playWin.songArtT,{
        0,0,
        static_cast<float>(playWin.songImageT.width),
        static_cast<float>(playWin.songImageT.height)},
        playWin.songArt,{0,0},0.0f,{255,255,255,255}
    );
    DrawRectangleRounded(playWin.timeBar,1.0f,16,{255,255,255,255});
    DrawRectangleRounded(playWin.progressBar,1.0f,16, textColor);

    DrawTextEx(userfont,currenttrack.artist.c_str(),{playWin.timeBar.x, playWin.menuBackdrop.y+10},15,.5f,textColor);
    DrawTextEx(userfont,TextFormat("%s : %s", currenttrack.album.c_str(),
    currenttrack.name.c_str()),{playWin.timeBar.x,playWin.menuBackdrop.y+23},15,.5f,textColor);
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
        // if mouse is clicking a button or something
        // bool oversearchInput = CheckCollisionPointRec(mouse, sbar.searchbar);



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