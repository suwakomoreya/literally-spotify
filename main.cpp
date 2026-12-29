#include "src/hiddenwebview.h"
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <curl/curl.h>
#include <raylib.h>
#include "src/spotify/api.h"
#include "src/spotify/auth.h"
#include "src/spotify/models.h"
#include "src/spotify/playerserver.h"

// #include <windows.h>
// #include <wrl.h>
// #include <WebView2.h>

// headers
#include "src/raylibs/uservar.h"
#include "src/raylibs/ui.h"
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <memory>
#include <future>
#include <chrono>
#include <optional>
#include <fstream>
size_t writeImageData(char* ptr, size_t size, size_t nmemb, void* userdata){
    size_t totalsize = size*nmemb;
    std::vector<unsigned char>* imageData = static_cast<std::vector<unsigned char>*>(userdata);
    
    imageData->insert(imageData->end(),ptr, ptr+totalsize);
    return totalsize;
}
// conversion 
std::future<std::vector<trackInfo>> searchTask;
bool searchrunning = false;
std::future<void> playTask;
bool playRunning = false;
bool volumechanged = false;
std::future<SpotifyToken> refreshTask;
bool refreshRunning = false;
std::string playingUri; // song we told spotify 2 play
std::string reporteduri; // last song webview updated
std::vector<trackInfo> convertTracks(const std::vector<SpotifyTrack>& spotifyTracks){
    std::vector<trackInfo> results;
    for(const auto& track : spotifyTracks){
        trackInfo uiTrack{};
        uiTrack.Trackname = track.name;
        uiTrack.Artist =track.artist;
        uiTrack.Album = track.album;
        uiTrack.trackId = track.id;
        uiTrack.uri = track.uri;
        uiTrack.shareurl = track.shareURL;

        uiTrack.albumimageurl = track.albumImageUrl;
        uiTrack.bounds = {0,0,0,0};
        uiTrack.hovered = false;
        
        results.push_back(uiTrack);
    }
    return results;
}
/*size_t writeImageData(char* ptr, size_t size, size_t nmemb,void* userdata){
    auto* imagedata = static_cast<std::vector<unsigned char>*>(userdata);
    size_t totalsize = size* nmemb;
    imagedata->insert(imagedata->end(), ptr, ptr + totalsize);

    return totalsize;
}*/
Texture2D downloadalbumart(const std::string& url){
    if(url.empty()) return{};
    std::vector<unsigned char> imagedata;
    CURL* curl = curl_easy_init();
    if(!curl) return{};

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeImageData);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &imagedata);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION,1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
    CURLcode result = curl_easy_perform(curl);
    // test to find out why downloads wont work
    char* contentType = nullptr;
    curl_easy_getinfo(curl,CURLINFO_CONTENT_TYPE,&contentType);
    long statuscode = 0;
    std::cout << "http status: " << statuscode << '\n';
    std::cout << "content type: " << (contentType ? contentType : "unknown") << '\n';
    std::cout << "downloaded bytes: " << imagedata.size() << '\n';
    if(imagedata.size() >= 12){
        std::cout << "first 12 bytes: ";
        for(int i=0;i< 12;i++){
            printf("%02X ", imagedata[i]);
        }
        std::cout << '\n';
    }
    
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &statuscode);
    curl_easy_cleanup(curl);
    if(result != CURLE_OK || statuscode < 200 || statuscode >= 300 || imagedata.empty()){
        return{};
    }
    Image image = LoadImageFromMemory(".jpg", imagedata.data(), static_cast<int>(imagedata.size()));
    if(!IsImageValid(image)){
        std::cout << "image decoding failed \n";
        return {}; 
    }
    ImageBlurGaussian(&image,3);
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    return texture;
}
std::string loadedarturl;
//network only 0 raylib call
std::vector<unsigned char> downloadbytes(const std::string& url){
    std::vector<unsigned char> data;
    CURL* curl = curl_easy_init();
    if(!curl){
        return data;

    }
    curl_easy_setopt(curl, CURLOPT_URL,url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeImageData);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &data);
    curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl,CURLOPT_TIMEOUT, 15L);
    CURLcode result = curl_easy_perform(curl);
    long status =0;
    curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE, &status);
    curl_easy_cleanup(curl);
    if(result!= CURLE_OK || status <200 || status >= 300) {
        data.clear();
    }
    return data;

}
Color startcolor = textColor;
Color targetcolor = textColor;
float colorT = 1.0f;
Color pickcolor(const Image& image){
    Image tiny = ImageCopy(image);
    ImageResize(&tiny,32,32); // 1024 pix
    Color* pixels = LoadImageColors(tiny);
    float r=0, g=0, b=0, total =0;
    for(int i=0; i < 32*32;i++){
        Vector3 hsv = ColorToHSV(pixels[i]);
        float weight = hsv.y * hsv.z + 0.01f; // colorful + bright "weighs" more;
        r += pixels[i].r * weight;
        g += pixels[i].g *weight;
        b += pixels[i].b * weight;
        total +=weight;
    }
    UnloadImageColors(pixels);
    UnloadImage(tiny);

    Color average = {(unsigned char)(r/total),(unsigned char)(g/total), (unsigned char)(b/total),255};
    Vector3 hsv = ColorToHSV(average);
    //boost color, black n whites cover gray
    float saturation = hsv.y < 0.1f ? hsv.y : std::clamp(hsv.y * 1.3f, 0.4f, 0.9f);
    return ColorFromHSV(hsv.x, saturation, 0.55f); // .55 is dark enough to read on whites
}

// run on main thrread + upload to the gpu
Texture2D makearttexture(const std::vector<unsigned char>& data){
    if(data.empty()) {
        return{};
    }
    Image image = LoadImageFromMemory(".jpg",data.data(),(int)data.size());
    if(!IsImageValid(image)){
        std::cout << "image decoding fail";
        return {};
    }
    // ImageBlurGaussian(&image,3);
    Texture2D tex = LoadTextureFromImage(image);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    UnloadImage(image);
    return tex;
}
std::future<std::vector<unsigned char>> arttask;
bool artloading = false;

// show pixels in the circle
const char* circleCode = R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec2 screen;
uniform vec2 center;
uniform float radius;
out vec4 finalColor;
void main(){
    float dist = distance(fragTexCoord * screen, center);
    float inside = 1.0 - smoothstep(radius - 2.0, radius, dist);
    vec4 color = texture(texture0, fragTexCoord) * fragColor;
    finalColor = vec4(color.rgb, color.a * inside);
})";

struct Settings{
    std::string background = "assets/wallpaper.png";
    float volume = 0.5f;
};
Settings settings;
std::string settingsPath = "settings.json";
// a .app starts in / and cant write inside itself, so read assets from Resources and save to Application Support
// ./build.sh run isnt in a bundle so it skips all of this
void useBundlePaths(){
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path resources = fs::path(GetApplicationDirectory()) / ".." / "Resources";
    if(!fs::exists(resources / "assets", ec)) return;
    fs::current_path(resources, ec);

    const char* home = std::getenv("HOME");
    if(!home) return;
    fs::path folder = fs::path(home) / "Library" / "Application Support" / "Literally Spotify";
    fs::create_directories(folder, ec);
    settingsPath = (folder / "settings.json").string();
}
void saveSettings(){
    nlohmann::json data;
    data["background"] = settings.background;
    data["volume"] = settings.volume;
    std::ofstream file(settingsPath);
    file << data.dump(4);

}

void loadSettings(){
    std::ifstream file(settingsPath);
    if(!file){
        return; // first time or doesnt exist
    }
    auto data = nlohmann::json::parse(file, nullptr, false);
    if(!data.is_object()) return; //broken file
    settings.background = data.value("background", settings.background);
    settings.volume = std::clamp(data.value("volume", settings.volume), 0.0f, 1.0f);
    
}
Texture2D makebg(const std::string& path, Color& accent){
    Image img = LoadImage(path.c_str());
    if(!IsImageValid(img)) return{};
    
    float screenaspect = (float)screenw/screenh;
    float w= (float)img.width;
    float h= (float)img.height;
    if( w/h > screenaspect){ // if its too wide, trim side
        float newW = h* screenaspect;
        ImageCrop(&img, {(w -newW)/ 2,0, newW, h});

    }
    else{
        float newH = w/screenaspect;
        ImageCrop(&img, {0, (h-newH)/2,w,newH});

    }
    ImageResize(&img, screenw,screenh);
    ImageBlurGaussian(&img,10);
    accent = pickcolor(img);
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}




int main(){
    useBundlePaths();
    curl_global_init(CURL_GLOBAL_DEFAULT);
    InitWindow(screenw,screenh,"spotioo");
    SetExitKey(KEY_ESCAPE);
    SetTargetFPS(60);
    HideCursor();
    userfont = LoadFont("assets/fonts/SpotifyMix-Bold.ttf");
    Vector2 mouseimg = {-100.0f,-100.0f};

    // ImageBlurGaussian(&backgroundimage,10);
    // Texture2D background = LoadTextureFromImage(backgroundimage);
    loadSettings();
    playWin.volume = settings.volume;
    volumechanged = true;
    Color accent = textColor;
    Texture2D background = makebg(settings.background, accent);
    if(background.id ==0){ // picture removed or deleted
        settings.background = "assets/wallpaper.png";
        background = makebg(settings.background,accent);

    }
    textColor = accent;

    std::cout << std::filesystem::current_path() << std::endl;
    if(background.id == 0){
        TraceLog(LOG_ERROR,"background failed to load");
    }
    
    // user editable variables.
    mousecolor = BLACK;

    initPlay();
    initSearch();
    std::unique_ptr<SpotifyAPI> spotify;
    SpotifyAuth auth ("23bea16e2a8e479fb35233486ce6d8d4"); // clientid
    SpotifyToken token{};
    std::string username;

    std::chrono::system_clock::time_point refreshAt;
    try{
        token = auth.authenticate();
        refreshAt = std::chrono::system_clock::now() + std::chrono::seconds(token.expiresIn- 300);
        spotify = std::make_unique<SpotifyAPI>(token);

        username = spotify->getCurrentUser();
        startPlayerServer(token);
        sbar.results = convertTracks(spotify->searchTracks("Wave to Earth"));
    }
    catch(const std::exception& e){
        std::cerr << "spotify initialization fail: " << e.what() << std::endl;
    }
    
    pullSongData();
    openhiddenwebview(GetWindowHandle(),"http://127.0.0.1:2000/");

    Shader circleshader = LoadShaderFromMemory(0,circleCode);
    int screenloc = GetShaderLocation(circleshader, "screen");
    int centerloc = GetShaderLocation(circleshader, "center");
    int radiusloc = GetShaderLocation(circleshader, "radius");
    Texture2D nextbg{};
    Vector2 circlecenter = {0,0};
    float circleT = 0.0f; // 0 start 1 done

    while(!WindowShouldClose()){
        // color text fade
        if(colorT < 1.0f){
            colorT += GetFrameTime() / 0.8f; // .6 sec
            textColor = mixColor(startcolor,targetcolor,colorT);
        }
        //new bg change
        /*
        if(IsFileDropped()){
            FilePathList files = LoadDroppedFiles();
            if(files.count >0){
                Image img = LoadImage(files.paths[0]);
                if(IsImageValid(img)){
                    //center crp, no stretch
                    float screenaspect = (float)screenw/screenh;
                    float w = (float)img.width;
                    float h = (float)img.height;
                    if(w/h > screenaspect){ // too wide, trim sides
                        float newW = h*screenaspect;
                        ImageCrop(&img, {(w-newW)/2, 0 , newW,h});

                    }
                    else{ // too tall, trim topn bottom
                        float newH = w/ screenaspect;
                        ImageCrop(&img, {0,(h-newH)/2, w, newH});
                    }
                    ImageResize(&img, screenw,screenh);
                    ImageBlurGaussian(&img, 10);

                    Texture2D newbg = LoadTextureFromImage(img);
                    if(newbg.id !=0){
                        if(nextbg.id !=0){ // midanimation drop
                            UnloadTexture(background);
                            background = nextbg;
                        }
                        nextbg = newbg;
                        circlecenter = GetMousePosition(); // from where i dropepd it
                        circleT = 0.0f;
                        startcolor = textColor;
                        targetcolor = pickcolor(img);
                        colorT = 0.0f;
                    }
                    UnloadImage(img);
                }
            }
            UnloadDroppedFiles(files);
        }
*/
        if(IsFileDropped()){
            FilePathList files = LoadDroppedFiles();
            if(files.count>0){
                std::string path = files.paths[0];
                Color newaccent = textColor;
                Texture2D newbg = makebg(path, newaccent);
                if(newbg.id!=0){
                    if(nextbg.id !=0){ //mid anim drop
                        UnloadTexture(background);
                        background = newbg;
                    }
                
                nextbg = newbg;
                circlecenter = GetMousePosition();
                circleT = 0.0f;
                startcolor =textColor;
                targetcolor = newaccent;
                colorT = 0.0f;  

                settings.background = path;
                saveSettings();
            }}
            UnloadDroppedFiles(files);
        }
        auto now = std::chrono::system_clock::now();
        if(spotify && !refreshRunning && now > refreshAt){
            std::string oldRefresh = token.refreshToken;
            refreshTask = std::async(std::launch::async,[&auth, oldRefresh](){
                return auth.refresh(oldRefresh);
            });
            refreshRunning = true;
        }
        if(refreshRunning && refreshTask.wait_for(std::chrono::seconds(0)) == std::future_status::ready){
            refreshRunning = false;
            try{
                token = refreshTask.get();
                spotify->setToken(token);
                setServerToken(token);
                refreshAt = now + std::chrono::seconds(token.expiresIn - 300);
                std::cout << "login refresh" << std::endl;
            }
            catch(const std::exception& e){
                std::cerr << "refresh failed: " << e.what() << std::endl;
                refreshAt = now+std::chrono::seconds(30); // try again
            }
        }


        mouseimg = GetMousePosition();
        playerstate state = getplayerstate();
        isPlaying = !state.paused;
        playWin.progress = state.duration> 0 ? state.position / state.duration : 0.0f;
        playWin.position = state.position;
        playWin.duration = state.duration;
        //spotify moved to another song byitself
        if(state.uri !=reporteduri){
            reporteduri =state.uri;
            int i = queueIndex(reporteduri);
            if(i>=0 && reporteduri!= playingUri && !playRunning){
                playingUri = reporteduri;
                setCurrentTrack(playqueue[i]);
            }
        }
        if(!sbar.results.empty()){
            updatePlay(mouseimg,sbar.results[0]);
        }
        updateSearch(mouseimg);
        updateQueue(mouseimg);
        // has to stay AFTER both updates. the insides of each window end up 1 frame behind the frame when u drag = the jiggle
        dragObjects(mouseimg);
        
        //header inits

        BeginDrawing();
            ClearBackground(BLACK);
            DrawTexturePro(background,{0,0,static_cast<float>(screenw),static_cast<float>(screenh)},{0,0,static_cast<float>(screenw),static_cast<float>(screenh)},{0,0},0.0f,
            {255,255,255,255});

            //bg draw
            if(nextbg.id != 0){
                circleT += std::min(GetFrameTime(), 0.033f)/ 0.8f; // take .8 seconds
                float t = std::clamp(circleT, 0.0f, 1.0f);
                float ease = t*t * (3-2*t); // slow fast slow
                float radius = ease * sqrtf((float)(screenw*screenw+screenh*screenh));
                Vector2 screenSize = {(float)screenw, (float)screenh};

                SetShaderValue(circleshader, screenloc, &screenSize, SHADER_UNIFORM_VEC2);
                SetShaderValue(circleshader,centerloc,&circlecenter, SHADER_UNIFORM_VEC2);
                SetShaderValue(circleshader,radiusloc, &radius, SHADER_UNIFORM_FLOAT);
                BeginShaderMode(circleshader);
                    DrawTexture(nextbg,0,0,WHITE);
                EndShaderMode();

                if(circleT >= 1.0f){ //done, next one is the bg
                    UnloadTexture(background);
                    background = nextbg;
                    nextbg = {};
                }
            }

            
            if(hasCurrenttrack && !currenttrack.albumImageUrl.empty() && currenttrack.albumImageUrl != loadedarturl && !artloading){
                loadedarturl = currenttrack.albumImageUrl;
                std::string url = loadedarturl;
                arttask = std::async(std::launch::async, [url](){return downloadbytes(url);});
                artloading = true;
                /*
                Texture2D newart = downloadalbumart(currenttrack.albumImageUrl);
                std::cout << "album art uRL: " << currenttrack.albumImageUrl << '\n';
                if(newart.id !=0){
                    if(playWin.songArtT.id !=0){
                        UnloadTexture(playWin.songArtT);
                    }  
                    playWin.songArtT = newart;
                    loadedarturl = currenttrack.albumImageUrl;
                    std::cout << "update successfullalbum art \n";

                }
                else{
                    std::cout << "album art download FAIL \n";
                } */

            }
            //results when ready
            if(artloading && arttask.wait_for(std::chrono::seconds(0)) == std::future_status::ready){
                artloading= false;
                Texture2D newart = makearttexture(arttask.get());
                if(newart.id !=0){
                    if(playWin.songArtT.id !=0) {
                        
                        UnloadTexture(playWin.songArtT);
                    }
                        playWin.songArtT = newart;
                    
                }
            }
            //skip n back
            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&& !CheckCollisionPointRec(mouseimg, sbar.bounds)){
                int index = queueIndex(currenttrack.uri);
                bool overback = CheckCollisionPointCircle(mouseimg, playWin.btnCenters[0], 13.0f);
                bool overskip = CheckCollisionPointCircle(mouseimg, playWin.btnCenters[2], 13.0f);
                if(overback && index>0){
                    setCurrentTrack(playqueue[index-1]);
                }
                if(overskip&& index>= 0 && index + 1 < (int)playqueue.size()){
                    setCurrentTrack(playqueue[index+1]);
                }
            }
            if(spotify && hasCurrenttrack && currenttrack.uri != playingUri && !playRunning){
                std::string device = getDeviceId();
                if(!device.empty()){
                    playingUri = currenttrack.uri;
                    std::vector<std::string> uris; //song + everything after
                    for(int i= queueIndex(playingUri); i>= 0 && i < (int)playqueue.size();i++){
                        uris.push_back(playqueue[i].uri);
                    }
                    playTask = std::async(std::launch::async, [&spotify, uris, device](){
                        spotify->playTrack(uris,device);
                    });
                    playRunning=true;
                }
            }
            //pauseplay
            bool overPlay = CheckCollisionPointCircle(mouseimg, playWin.btnCenters[1], 13.0f) && !CheckCollisionPointRec(mouseimg, sbar.bounds);
            if(overPlay && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !playingUri.empty() && !playRunning){
                std::string device = getDeviceId();
                bool shouldpause = isPlaying;
                playTask = std::async(std::launch::async, [&spotify,device, shouldpause](){
                    if(shouldpause){
                        spotify ->pauseTrack(device);
                    }
                    else{
                        spotify-> resumeTrack(device);
                    }  
                });
                playRunning=true;
            }
            bool overbar = CheckCollisionPointRec(mouseimg, playWin.timebarhit) && !CheckCollisionPointRec(mouseimg, sbar.bounds);
            if(overbar && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && state.duration>0 && !playRunning){
                float percent = (mouseimg.x - playWin.timeBar.x) / playWin.timeBar.width;
                percent = std::clamp(percent, 0.0f, 1.0f);
                int positionMs = (int)(percent * state.duration);
                std::string device = getDeviceId();
                playTask = std::async(std::launch::async, [&spotify, positionMs, device](){
                    spotify->seekTrack(positionMs,device);
                });
                playRunning= true;
            }
            //vol slide
            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&& CheckCollisionPointRec(mouseimg, growRect(playWin.Volumebar,6)) && !CheckCollisionPointRec(mouseimg,sbar.bounds)){
                playWin.volumedragging = true;
            }
            if(playWin.volumedragging){
                float fromtop = (mouseimg.y - playWin.Volumebar.y)/ playWin.Volumebar.height;
                playWin.volume = std::clamp(1.0f - fromtop, 0.0f, 1.0f);
                if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
                    playWin.volumedragging = false;
                    volumechanged = true;
                    settings.volume = playWin.volume;
                    saveSettings();
                }
            }
            if(volumechanged && !playingUri.empty() && !playRunning){
                volumechanged = false;
                int percent = (int)(playWin.volume * 100);
                std::string device = getDeviceId();
                playTask = std::async(std::launch::async, [&spotify, percent,device](){
                    spotify->setVolume(percent,device);
                });
                playRunning = true;
            }
            if(playRunning && playTask.wait_for(std::chrono::seconds(0))== std::future_status::ready){
                playRunning = false;
                try{
                    playTask.get();
                }
                catch(const std::exception& e){
                    std::cerr << e.what() << std::endl;
                }
            }
            //searching
            if(sbar.focused && IsKeyPressed(KEY_ENTER)&& !sbar.query.empty()&& spotify && !searchrunning){
                std::string query  = sbar.query;
                searchTask = std::async(std::launch::async, [&, query](){
                    std::vector<SpotifyTrack> tracks = spotify->searchTracks(query);
                    return convertTracks(tracks);
                });
                searchrunning = true;
                sbar.focused = false;
            }
            if(searchrunning&& searchTask.wait_for(std::chrono::seconds(0)) == std::future_status::ready){
              
                try{
                    sbar.results = searchTask.get();
                    
                    sbar.scrollOffset = 0.0f;
                    updateScrollBar();
                    sbar.focused =false;

                }
                catch(const std::exception& e){
                    std::cerr << "search fail" << e.what() << std::endl;
                }
                searchrunning= false;
            }
            
            DrawQueue();
            if(!sbar.results.empty()){
                drawPlay(sbar.results[0]);
            }
            drawSearch();

            if(!IsCursorOnScreen()){
                mousecolor = RED;
            }
            else{
                mousecolor = BLACK;
            }
            drawStatusBar(mouseimg, !username.empty(), !getDeviceId().empty(),username);
            DrawCircleV(mouseimg, 5 , mousecolor);
            
            //test tools;
            /* reset playwin to the middle...
            if(IsKeyPressed(KEY_R)){
                playWin.bounds.x = screenw/3;
                playWin.bounds.y = screenh/5;
            }
            */
            
        EndDrawing();
    }    
    UnloadTexture(background);
    if(nextbg.id!=0){
        UnloadTexture(nextbg);
    }
    UnloadShader(circleshader);
    closehiddenwebview();
    stopPlayerServer();
    return 0;
}

