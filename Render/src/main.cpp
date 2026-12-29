#include<SDL3/SDL.h>
#include<string>
#include<cmath>
#include<numbers>
#include<algorithm>

#define NANO_PER_FRAME 1
#define NANO_PER_SEC 1000000000

#define WINDOW_HEIGHT 701
#define WINDOW_WIDTH 1201
#define F 350

struct Vec2{
    float x;
    float y;
};
struct Vec3{
    float x;
    float y;
    float z;
};
struct Rot3{
    float x;
    float y;
    float z;
};
struct Cube{
    Vec3 cords;
    float side_length;
};

Vec3 vertices[8];
Uint64 lines[12][2];

void create_frame(){
    Uint64 it = 0;
    for(int i = 0; i <= 4; i+=4){
        lines[it][0] = i;
        lines[it++][1] = i + 1;
        
        lines[it][0] = i;
        lines[it++][1] = i + 2;

        lines[it][0] = i + 3;
        lines[it++][1] = i + 2;

        lines[it][0] = i + 3;
        lines[it++][1] = i + 1;
    }
    for(int i = 0; i < 4; i++){
        lines[it][0] = i;
        lines[it++][1] = 4 + i; 
    }
}

void helper_place_pixels(int64_t x, int64_t y, Uint32 color, Uint32* texture_buffer){
    if(x < 0 || x >= WINDOW_WIDTH || y < 0 || y >= WINDOW_HEIGHT){
        SDL_Log("Cant place pixels outside frame buffer x:%ld, y:%ld\n", x, y);
        return;
    }
    texture_buffer[y*WINDOW_WIDTH + x] = color;
}

//Bresenhams line for shallow lines
void helper_draw_shallow_line(Uint32* texture_buffer, Vec2 src, Vec2 dst, Uint32 color){
    if(dst.x < src.x){
        std::swap(src, dst);
    }

    int x0 = static_cast<int>(std::lround(src.x));
    int x1 = static_cast<int>(std::lround(dst.x));
    int y0 = static_cast<int>(std::lround(src.y));
    int y1 = static_cast<int>(std::lround(dst.y));
    int dy = y1 - y0;
    int dx = x1 - x0;

    if(dx == 0){
        helper_place_pixels(x0, y0, color, texture_buffer);
        return;
    }

    int error = 0;
    int steps = dx;
    int runningX = x0;
    int runningY = y0;
    int sy = (dy >= 0) ? 1 : -1;
    for(int i = 0; i <= steps; i++){
        if(2*error > dx){
            runningY += sy;
            error -= dx;
        }
        helper_place_pixels(runningX, runningY, color, texture_buffer);
        runningX++;

        //Update error term
        error += abs(dy);
    }
}

//Bresenhams line for steep lines
void helper_draw_steep_line(Uint32* texture_buffer, Vec2 src, Vec2 dst, Uint32 color){
    if(dst.y < src.y){
        std::swap(src, dst);
    }

    int error = 0;
    int x0 = static_cast<int>(std::lround(src.x));
    int x1 = static_cast<int>(std::lround(dst.x));
    int y0 = static_cast<int>(std::lround(src.y));
    int y1 = static_cast<int>(std::lround(dst.y));
    int dy = y1 - y0;
    int dx = x1 - x0;

    if(dy == 0){
        helper_place_pixels(x0, y0, color, texture_buffer);
        return;
    }

    int steps = dy;
    int runningX = x0;
    int runningY = y0;
    int sx = (dx >= 0) ? 1 : -1;
    for(int i = 0; i <= steps; i++){
        if(2*error > dy){
            runningX += sx;
            error -= dy;
        }
        helper_place_pixels(runningX, runningY, color, texture_buffer);
        runningY++;

        //Update error term
        error += abs(dx);
    }
}

void helper_draw_line(Uint32* texture_buffer, Vec2 src, Vec2 dst, Uint32 color){
    int x0 = static_cast<int>(std::lround(src.x));
    int x1 = static_cast<int>(std::lround(dst.x));
    int y0 = static_cast<int>(std::lround(src.y));
    int y1 = static_cast<int>(std::lround(dst.y));
    int dy = y1 - y0;
    int dx = x1 - x0;

    if(std::abs(dx) >= std::abs(dy)){
        helper_draw_shallow_line(texture_buffer, src, dst, color);
        return;
    } else {
        helper_draw_steep_line(texture_buffer, src, dst, color);
    }
}

//Helper projection function
void helper_make2D(Vec3* vector_3d, Vec2* vector_2d){
    vector_2d->x = F*(vector_3d->x/vector_3d->z) + WINDOW_WIDTH*0.5f;
    vector_2d->y = WINDOW_HEIGHT*0.5f - F*(vector_3d->y/vector_3d->z);
}

//Helper rotation function
void helper_rotate_coord_pairs(float x, float y, float sin, float cos, float* newX, float* newY){
    *newX = x*cos - y*sin;
    *newY = x*sin + y*cos;
}

// Get cube parameters and return 2d coordinates
void helper_make_cube_2d(Cube* cube, Vec2* points_2d, float* sin, float* cos){
    Vec3 points[8];
    Uint64 it = 0;
    for(int k = 1; k >= -1; k-=2){
        for(int j = 1; j >= -1; j-=2){
            for(int i = 1; i >= -1; i-=2){
                Vec3 point{
                    .x = 0.5f*i*cube->side_length,
                    .y = 0.5f*j*cube->side_length,
                    .z = 0.5f*k*cube->side_length
                };
                points[it++] = point;
            }
        }
    }

    // Rotate cube based on new angle values
    for(int i = 0; i < 8; i++){
        helper_rotate_coord_pairs(points[i].y, points[i].z, sin[0], cos[0], &points[i].y, &points[i].z);
    }
    for(int i = 0; i < 8; i++){
        helper_rotate_coord_pairs(points[i].z, points[i].x, sin[1], cos[1], &points[i].z, &points[i].x);
    }
    for(int i = 0; i < 8; i++){
        helper_rotate_coord_pairs(points[i].x, points[i].y, sin[2], cos[2], &points[i].x, &points[i].y);
    }

    for(int i = 0; i < 8; i++){
        points[i].x += cube->cords.x;
        points[i].y += cube->cords.y;
        points[i].z += cube->cords.z;
        helper_make2D(&points[i], &points_2d[i]);
    }
}

void helper_render_cube(Uint32* texture_buffer, Vec2* points_2d, Uint32 color){
    for(int i = 0; i < 12; i++){
        helper_draw_line(texture_buffer, points_2d[lines[i][0]], points_2d[lines[i][1]], color);
    }
}

void input(const bool* keyboard_state, bool* running){
    SDL_Event event;
    while(SDL_PollEvent(&event)){
        if(event.type == SDL_EVENT_QUIT){
            *running = false;
            break;
        }
    }

    // You only wanna check this once per frame  not more than that, Holding key down doesnt register as a new event after the first press
    if(keyboard_state[SDL_SCANCODE_R]){
        SDL_Log("R clicked\n");
    } 
}

void update(Rot3* rot, float* sin, float* cos){
    float pi = std::numbers::pi_v<float>;
    rot->x += 0.02f;
    if(rot->x > 2*pi) rot->x -= 2*pi;
    rot->y += 0.02f;
    if(rot->y > 2*pi) rot->y -= 2*pi;
    rot->z += 0.02f;
    if(rot->z > 2*pi) rot->z -= 2*pi;
    
    sin[0] = std::sin(rot->x);
    cos[0] = std::cos(rot->x);
    sin[1] = std::sin(rot->y);
    cos[1] = std::cos(rot->y);
    sin[2] = std::sin(rot->z);
    cos[2] = std::cos(rot->z);
}

void render(SDL_Renderer* sdl_renderer, SDL_Texture* sdl_texture, Uint32* texture_buffer, float* sin, float* cos){
    // Updating custom buffer
    memset(texture_buffer, 0, WINDOW_HEIGHT*WINDOW_WIDTH*sizeof(Uint32));

    for(int i = 0; i < 100000; i++){
        Vec3 cords = {
            .x = 0,
            .y = 0,
            .z = 300
        };
        Cube cube = {
            .cords = cords,
            .side_length = 50
        };
        Vec2 proj_cords[8];
        helper_make_cube_2d(&cube, proj_cords, sin, cos);
        helper_render_cube(texture_buffer, proj_cords, 0xFFFFFFFF);
    }
    
    SDL_UpdateTexture(sdl_texture, nullptr, texture_buffer, WINDOW_WIDTH*sizeof(Uint32));

    // Displaying texture to window
    SDL_RenderTexture(sdl_renderer, sdl_texture, nullptr, nullptr);
    SDL_RenderPresent(sdl_renderer);
}

int main(){
    create_frame();

    Rot3 rot = {
        .x = 0,
        .y = 0,
        .z = 0
    };
    float sin[3], cos[3];

    if(!SDL_Init(SDL_INIT_VIDEO)){
        SDL_Log("Init failed\n");
        return -1;
    }

    SDL_Window* sdl_window;
    sdl_window = SDL_CreateWindow("Test", WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
    if(!sdl_window){
        SDL_Log("Create Window failed: %s\n", SDL_GetError());
        return -1;
    }

    //Create Renderer for window
    SDL_Renderer* sdl_renderer;
    sdl_renderer = SDL_CreateRenderer(sdl_window, nullptr);
    if(!sdl_renderer){
        SDL_Log("GPU acc renderer creation failed\n");
        return -1;
    }

    //Use texturer for drawing instead of letting renderer draw lines
    SDL_Texture* sdl_texture;
    sdl_texture = SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, WINDOW_WIDTH, WINDOW_HEIGHT);
    if(!sdl_texture){
        SDL_Log("Texture creation failed\n");
        return -1;
    }
    Uint32 texture_buffer[WINDOW_HEIGHT*WINDOW_WIDTH];
    memset(texture_buffer, 0, WINDOW_HEIGHT*WINDOW_WIDTH*sizeof(Uint32));
    if(!SDL_UpdateTexture(sdl_texture, nullptr, texture_buffer, WINDOW_WIDTH*sizeof(Uint32))){
        SDL_Log("Couldn't update texture with custom buffer\n");
        return -1;
    }
    
    // Get global boolean array updated by STL during SDL_PollEvent() Internally
    const bool* keyboard_state = SDL_GetKeyboardState(nullptr);
    bool running = true;
    Uint64 fps = 0;
    Uint64 lastTime = 0;
    while(running){
        // Event handling loop
        Uint64 begin = SDL_GetTicksNS();

        input(keyboard_state, &running);

        update(&rot, sin, cos);

        render(sdl_renderer, sdl_texture, texture_buffer, sin, cos);

        Uint64 end = SDL_GetTicksNS();
        Uint64 elapsed = end - begin;
        if(elapsed < NANO_PER_FRAME){
            SDL_DelayNS(NANO_PER_FRAME - elapsed);
        }
        fps++;

        //Update FPS shown per second
        if(lastTime + NANO_PER_SEC < end){
            lastTime = end;
            std::string out = "FPS: ";
            out += std::to_string(fps);
            SDL_SetWindowTitle(sdl_window, out.c_str());
            fps = 0;
        }
    }

    SDL_DestroyTexture(sdl_texture);
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(sdl_window);
    SDL_Quit();
    return 0;
}