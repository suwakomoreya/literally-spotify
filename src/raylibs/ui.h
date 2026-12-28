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
inline void openLink(const std::string& url){
    if(url.empty()) return;
    #ifdef _WIN32
        std::string command = "start \"\" \"" + url + "\"";
    #elif __APPLE__
        std::string command = "open \"" + url+ "\"";
    #endif
    std::system(command.c_str());
}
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
        (unsigned char)(a.b + (b.b - a.b) * t),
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
    std::string shareurl;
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
    float position =0; //ms
    float duration =0;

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
    Rectangle Volumebar;
    float volume = 0.5;
    bool volumedragging = false;
    float volumehover = 0.0f;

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
bool isPlaying = true;
std::vector<trackInfo> playqueue;
void setCurrentTrack(const trackInfo& song){
    currenttrack.name = song.Trackname;
    currenttrack.id = song.trackId;
    currenttrack.artist = song.Artist;
    currenttrack.album = song.Album;
    currenttrack.uri = song.uri;
    currenttrack.shareURL = song.shareurl;
    currenttrack.albumImageUrl = song.albumimageurl;
    hasCurrenttrack = true;
}
// song in q, -1 if it isnt
int queueIndex(const std::string& uri){
    for(int i = 0; i < (int)playqueue.size(); i++){
        if(playqueue[i].uri == uri) return i;
    }
    return -1;
}

struct queuewindow{
    Rectangle bounds = {900,140,300,400};
    Vector2 dragoffset;
    float scroll =0;
    float rowhover[7] = {}; //tracks
};
queuewindow queuewin;
const int queuerows=7;
const float queuerowheight = 44.0f;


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
    SetTextureFilter(playWin.songArtT, TEXTURE_FILTER_BILINEAR); // same as the downloaded art, otherwise it shrinks all jagged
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
                    setCurrentTrack(song);
                    playqueue = sbar.results;   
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
    float widen = 2.0f*sbar.trackhover;
    Rectangle track = {sbar.scrollTrack.x - widen, sbar.scrollTrack.y, sbar.scrollTrack.width + widen *2, sbar.scrollTrack.height};
    Rectangle thumb {sbar.scrollThumb.x - widen, sbar.scrollThumb.y, sbar.scrollThumb.width + widen * 2, sbar.scrollThumb.height};
    DrawRectangleRounded(track, 1.0f,8,mixColor({50,50,50,150}, {50,50,50,200},sbar.trackhover));

    Color thumbcolor = mixColor({199,255,252,255}, {230,255,254,255}, sbar.thumbhover);
    if(sbar.scrollBardragging){
        thumbcolor = WHITE;
    }
    DrawRectangleRounded(thumb, 1.0f,8,thumbcolor);
    
}
void drawSearch(){
    
    DrawRectangleRounded(sbar.bounds,.1f,16,sbar.windowbg);
    //tint on hover
    DrawRectangleRounded(sbar.searchbar,1,16,mixColor(WHITE, {228,244,243,255}, sbar.searchbarhover));
    if(sbar.focusT > 0.01f){
        DrawRectangleRoundedLinesEx(growRect(sbar.searchbar,2),1,16,2.0f, Fade(textColor, sbar.focusT));
    }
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
// spotify covers are square so the art box has to be square too, everything else gets sized around it.
// to make the player bigger/smaller just change artSize
const float artSize = 395.0f;
const float artPad = 14.0f; // gap above + below the art
void layoutPlay(){
    Rectangle& win = playWin.bounds;
    win.width = artSize + 85;
    playWin.backdrop = {win.x+23, win.y+20, artSize + 44, artSize + artPad*2};
    playWin.songArt = {playWin.backdrop.x + (playWin.backdrop.width - artSize)/2, playWin.backdrop.y + artPad, artSize, artSize};
    playWin.menuBackdrop = {playWin.backdrop.x-5, playWin.backdrop.y + playWin.backdrop.height + 5, playWin.backdrop.width + 10, 66};
    playWin.timeBar = {playWin.menuBackdrop.x+13, playWin.menuBackdrop.y+40, playWin.menuBackdrop.width - 24, 12};
    playWin.progressBar = {playWin.timeBar.x, playWin.timeBar.y, playWin.timeBar.width * playWin.progress, playWin.timeBar.height};
    playWin.Volumebar = {playWin.songArt.x + artSize + 8, playWin.songArt.y + artSize - 120, 6, 120};    
    // window ends 12px under the menu so the drag area always fits whats inside
    win.height = (playWin.menuBackdrop.y + playWin.menuBackdrop.height + 12) - win.y;
}
void initPlay(){
    playWin.bounds.x = static_cast<float>(screenw)/3;
    playWin.bounds.y = static_cast<float>(screenh)/5;
    layoutPlay();
}
void updatePlay(Vector2 mouse, const trackInfo& track ){
    // dragObjects(playWin.bounds,dragging,playWin.dragOffset,mouse);
    layoutPlay();
    /*
    if(CheckCollisionPointRec)
    //artist song and album updates will be w spotify api
    track.Artist;// = "Wave To Earth";
    track.Album; //= "0.02 Summer Flows";
    track.Trackname;// = "Seasons"; */
    float bx = playWin.timeBar.x + playWin.timeBar.width * 0.75f;
    float by = playWin.timeBar.y - 20;
    playWin.btnCenters[0] = {bx-64,by}; // back
    playWin.btnCenters[1] = {bx-32, by}; //playpause
    playWin.btnCenters[2] = {bx,by}; //skip
    for(int i =0; i <3;i++){
        bool over = CheckCollisionPointCircle(mouse, playWin.btnCenters[i], 13.0f);
        playWin.btnHover[i] = hoverstepps(playWin.btnHover[i],over);
    }
    //timebar (larger hitbox)
    playWin.timebarhit = {playWin.timeBar.x, playWin.timeBar.y -6, playWin.timeBar.width, playWin.timeBar.height + 12};
    playWin.timebarhover = hoverstepps(playWin.timebarhover, CheckCollisionPointRec(mouse, playWin.timebarhit));

    //album art
    playWin.arthover = hoverstepps(playWin.arthover, CheckCollisionPointRec(mouse, playWin.songArt));

    static Vector2 pressedat = {0,0};
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        pressedat = mouse;
    }
    bool barelymoved = fabsf(mouse.x - pressedat.x) < 4 && fabsf(mouse.y - pressedat.y) <4;
    if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && barelymoved && CheckCollisionPointRec(mouse, playWin.songArt) && !CheckCollisionPointRec(mouse,sbar.bounds)){
        openLink(currenttrack.shareURL);
    }
    /*
    if(CheckCollisionPointRec(mouse, playWin.songArt) &&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        openLink(currenttrack.shareURL);
    }*/
    playWin.volumehover = hoverstepps(playWin.volumehover,playWin.volumedragging || CheckCollisionPointRec(mouse, growRect(playWin.Volumebar,6)));
    //artist album text measured so hitboxes matches the #text bro
    Vector2 artistSize = MeasureTextEx(userfont, currenttrack.artist.c_str(), 15,.5f);
    Vector2 albumSize = MeasureTextEx(userfont, TextFormat("%s : %s", currenttrack.album.c_str(),currenttrack.name.c_str()),15,.5f);
    playWin.artistext = {playWin.timeBar.x, playWin.menuBackdrop.y+10,artistSize.x, artistSize.y};
    playWin.albumtext = {playWin.timeBar.x, playWin.menuBackdrop.y +23, albumSize.x, albumSize.y};
    playWin.artisthover = hoverstepps(playWin.artisthover, CheckCollisionPointRec(mouse, playWin.artistext));
    playWin.albumhover = hoverstepps(playWin.albumhover, CheckCollisionPointRec(mouse, playWin.albumtext));

    playWin.windowhover = hoverstepps(playWin.windowhover, CheckCollisionPointRec(mouse, playWin.bounds));
    //artist song will be with the spoti api
    (void)track;
}
std::string formattime(float ms){
    int seconds = (int)(ms/1000);
    return TextFormat("%d:%02d",seconds/60,seconds%60);

}
void drawPlay(const trackInfo& track){
    DrawRectangleRec(playWin.bounds,playWin.windowbg);
    // givin it dat glow
    if(playWin.windowhover > 0.01f){
        DrawRectangleRounded(playWin.bounds, 0.05f,16, Fade(WHITE, 0.08f * playWin.windowhover));
        Rectangle handle = {playWin.bounds.x + playWin.bounds.width / 2 -20, playWin.bounds.y + 7,40,5};
        DrawRectangleRounded(handle, 1.0f,8, Fade(WHITE, 0.07f * playWin.windowhover));
    }
    /*
    DrawTexturePro(playWin.songArtT,{0,0,
        static_cast<float>(playWin.songArtT.width),
        static_cast<float>(playWin.songArtT.height)},
        playWin.songArt,{0,0},0.0f,{255,255,255,100});*/
        /*
    DrawTexturePro(playWin.songArtT,{
        0,0, static_cast<float>(playWin.songArtT.width),static_cast<float>(playWin.songArtT.height)},playWin.songArt,{0,0},0.0f,{255,255,255,255});
    DrawRectangleRec(playWin.backdrop, {255,255,255,163});
    DrawRectangleRec(playWin.menuBackdrop, {255,255,255,163});
    DrawTexturePro(playWin.songArtT,{
        0,0,
        static_cast<float>(playWin.songImageT.width),
        static_cast<float>(playWin.songImageT.height)},
        playWin.songArt,{0,0},0.0f,{255,255,255,255}
    );*/
    //center crop (square covers show in full now, this only trims art that isnt square)
    float tw = (float)playWin.songArtT.width;
    float th = (float)playWin.songArtT.height;
    float boxaspect = playWin.songArt.width / playWin.songArt.height;
    Rectangle src;
    if(tw/th > boxaspect){
        float w = th * boxaspect;
        src = {(tw - w)/ 2,0,w,th};
        
    }
    else{
        float h = tw/ boxaspect;
        src = {0, (tw-h)/2,tw,h};
    }
    DrawTexturePro(playWin.songArtT,src,playWin.songArt,{0,0},0.0f,{255,255,255,100});
    DrawRectangleRec(playWin.backdrop, {255,255,255,163});
    DrawRectangleRec(playWin.menuBackdrop,{255,255,255,163});
    DrawTexturePro(playWin.songArtT,src,playWin.songArt,{0,0},0.0f, WHITE);
    //  darken and outlined
    if(playWin.arthover > 0.01f){
        DrawRectangleRec(playWin.songArt, Fade(BLACK, 0.2f * playWin.arthover));
        DrawRectangleLinesEx(growRect(playWin.songArt,2),0.2f, Fade(textColor, playWin.arthover));
    }
    //vol fills up from bottom
    Rectangle vb = playWin.Volumebar;
    float level = vb.height* playWin.volume;
    DrawRectangleRounded(vb, 1.0f, 8, WHITE);
    DrawRectangleRounded({vb.x, vb.y+ vb.height - level, vb.width,level}, 1.0f, 8, textColor);
    DrawCircleV({vb.x + vb.width/2, vb.y + vb.height - level}, 5.0f + 2.0f * playWin.volumehover, textColor);
    //TIMEBar thickness (2px up, 2px down)
    float(grow) =2.0f * playWin.timebarhover;
    Rectangle tb = {playWin.timeBar.x, playWin.timeBar.y - grow, playWin.timeBar.width, playWin.timeBar.height + grow * 2};
    Rectangle pb = {playWin.progressBar.x,tb.y, playWin.progressBar.width, tb.height};
    DrawRectangleRounded(tb, 1.0f, 16, {255,255,255,255});
    DrawRectangleRounded(pb, 1.0f, 16,textColor);
    //end o progress + #datknob (only while hovered);
    if(playWin.timebarhover > 0.01f){
        Vector2 knob = {pb.x + pb.width, tb.y + tb.height/2};
        DrawCircleV(knob, 8.0f * playWin.timebarhover, WHITE);
        DrawCircleV(knob, 5.0f * playWin.timebarhover, textColor);

    }
    DrawTextEx(userfont,currenttrack.artist.c_str(),{playWin.timeBar.x, playWin.menuBackdrop.y+10},15,.5f,textColor);
    DrawTextEx(userfont, TextFormat("%s : %s", currenttrack.album.c_str(),
    currenttrack.name.c_str()),{playWin.timeBar.x,playWin.menuBackdrop.y+23},15,.5f, textColor);
    if(playWin.artisthover > 0.01f){
        Rectangle r = playWin.artistext;
        DrawLineEx({r.x,r.y + r.height}, {r.x + r.width * playWin.artisthover, r.y + r.height}, 1.5f,textColor);

    }
    if(playWin.albumhover > 0.01f){
        Rectangle r = playWin.albumtext;    
        DrawLineEx({r.x, r.y + r.height}, {r.x + r.width * playWin.albumhover, r.y + r.height}, 1.5f, textColor);
    }

    // 0 = goback, 1 = play, 2= skip
    std::string total = formattime(playWin.duration);
    float totalwidth = MeasureTextEx(userfont, total.c_str(),12, .5f).x;
    float timey = playWin.timeBar.y + playWin.timeBar.height +2;
    DrawTextEx(userfont, formattime(playWin.position).c_str(), {playWin.timeBar.x, timey}, 12, .5f, textColor);
    DrawTextEx(userfont, total.c_str(), {playWin.timeBar.x + playWin.timeBar.width - totalwidth, timey},12, .5f, textColor);
    for(int i=0;i<3;i++){
        float h= playWin.btnHover[i];
        Vector2 c = playWin.btnCenters[i];
        Color icon = mixColor(textColor, WHITE,h);
        DrawCircleV(c, 13.0f + 2.0f*h, mixColor(WHITE,textColor,h));
        if(i==0){//back: line, then traingle pointing left
            DrawRectangleRec({c.x-6, c.y-6,2,12},icon);
            DrawTriangle({c.x+5, c.y-6},{c.x-4, c.y},{c.x+5, c.y+6},icon);    
        }
        else if(i==1){ 
            if(isPlaying){ // two bars, playing
                DrawRectangleRec({c.x - 5, c.y- 6,3,12},icon);
                DrawRectangleRec({c.x+2,c.y-6,3,12},icon);
            }
            else{ //play, triangle
                DrawTriangle({c.x-4, c.y-6},{c.x-4,c.y+6}, {c.x+6,c.y}, icon);
            }
        }
        else{// skip, triangle points right then a line
            DrawTriangle({c.x-4,c.y-6},{c.x-4,c.y+6},{c.x+6,c.y},icon);
            DrawRectangleRec({c.x+4, c.y-6,2,12},icon);
        }
    }
}
//row on scren
Rectangle queuerowrect(int row){
    Rectangle b = queuewin.bounds;
    return {b.x + 10, b.y + 50 + row * queuerowheight, b.width - 20, queuerowheight- 4};

}
void updateQueue(Vector2 mouse){
    int first = queueIndex(currenttrack.uri)+1; //song after
    int total = (int)playqueue.size()-first;
    //windwows are gonna be on top,ignore mouse if covere
    bool over = CheckCollisionPointRec(mouse, queuewin.bounds) && !CheckCollisionPointRec(mouse, sbar.bounds) &&
    !CheckCollisionPointRec(mouse, playWin.bounds);

    if(over){
        queuewin.scroll -= GetMouseWheelMove();
    }
    queuewin.scroll = std::clamp(queuewin.scroll, 0.0f, (float)std::max(0,total - queuerows));
    static Vector2 pressedAT = {0,0};
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        pressedAT = mouse;
    }
    bool barelymoved = fabsf(mouse.x - pressedAT.x) < 4 && fabsf(mouse.y - pressedAT.y) < 4; //copied from other barlymove
    int clicked = -1;
    for(int row=0; row< queuerows; row++){
        int song = first + (int)queuewin.scroll + row;
        bool overrow = over && song < (int)playqueue.size()&& CheckCollisionPointRec(mouse, queuerowrect(row));
        queuewin.rowhover[row] = hoverstepps(queuewin.rowhover[row], overrow);
        if(overrow && barelymoved && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
            clicked = song;
        }
        if(clicked >= 0){
            setCurrentTrack(playqueue[clicked]);
            queuewin.scroll =0;
        }
    }
}
void DrawQueue(){
    Rectangle b = queuewin.bounds;
    DrawRectangleRounded(b, 0.06f, 16, {255,255,255,125});
    DrawTextEx(userfont,"up next", {b.x + 16, b.y + 14}, 22, .5f, textColor);
    int first = queueIndex(currenttrack.uri)+1;
    if(first>= (int)playqueue.size()){
        DrawTextEx(userfont, "nothing yet (choose a song)", {b.x  + 16, b.y + 56}, 16, .5f, textColor);
        return;
    }
    for(int i=0; i < queuerows;i++){ //rows
        int song = first + (int)queuewin.scroll + i;
        if(song>=(int)playqueue.size()){
            break;
        }
        Rectangle r = queuerowrect(i);
        float h = queuewin.rowhover[i];
        DrawRectangleRounded(r, 0.3f, 8, Fade(WHITE, 0.4f * 0.4f * h));
        //scissor mode cut logn name at the edge of rows
        BeginScissorMode((int)r.x, (int)r.y, (int)r.width-8, (int)r.height);
        DrawTextEx(userfont, playqueue[song].Trackname.c_str(), {r.x+ 10 + 5* h, r.y + 4}, 17, 0.5f, textColor);
        DrawTextEx(userfont, playqueue[song].Artist.c_str(), {r.x + 10 +5 * h, r.y +22}, 13,.5f, textColor);
        EndScissorMode();
    }
}

/*
bool mouseovercontol(Vector2 mouse){
    if(CheckCollisionPointRec(mouse, sbar.searchbar)){
        return true;

    }
    if(CheckCollisionPointRec(mouse, growRect(sbar.scrollTrack))
    )
} */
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
        else if (CheckCollisionPointRec(mouse,playWin.bounds) && !CheckCollisionPointRec(mouse,playWin.timebarhit) && !CheckCollisionPointRec(mouse,growRect(playWin.Volumebar,6))){
            activeDragBox = &playWin.bounds;
            activeDragOffset = &playWin.dragOffset;
        }
        else if(CheckCollisionPointRec(mouse,queuewin.bounds) && !CheckCollisionPointRec(mouse, playWin.bounds)){
            activeDragBox = &queuewin.bounds;
            activeDragOffset = &queuewin.dragoffset;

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
//botom bar
float status =0.0f;
void drawStatusBar(Vector2 mouse, bool loggedIn, bool connected, const std::string& username){
    const float barHeight = 36.0f;
    //while hidden i need a area for it to contact
    float hoverArea = status >  0.01f? barHeight : 12.0f;
    bool over =IsCursorOnScreen() && mouse.y > screenh - hoverArea;
    status = hoverstepps(status, over);
    if(status < 0.01f){
        return;
    }

    Color dot = RED;
    std::string text = "not logged in";
    if(loggedIn && connected){
        dot = GREEN;
        text = "connected: " + username;

    }
    else if(loggedIn){
        dot = YELLOW;
        text = "connecting 2 spotify";
    }
    float y = screenh - barHeight*status;
    DrawRectangleRec({0,y, (float)screenw, barHeight}, Fade(BLACK, 0.6f));
    DrawCircleV({20,y + barHeight/2},5,dot);
    DrawTextEx(userfont, text.c_str(), {34,y + 10}, 16, .5f, WHITE);    
}