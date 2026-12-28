#include<SDL3/SDL.h>
#include<string>
#include<cmath>
#include<numbers>

#define NANO_PER_FRAME 16666666
#define NANO_PER_SEC 1000000000

#define WINDOW_HEIGHT 700
#define WINDOW_WIDTH 1200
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

//Helper projection function
void helper_make2D(Vec3* vector_3d, Vec2* vector_2d){
    vector_2d->x = F*(vector_3d->x/vector_3d->z) + WINDOW_WIDTH*0.5f;
    vector_2d->y = WINDOW_HEIGHT*0.5f - F*(vector_3d->y/vector_3d->z);
}

//Helper rotation function
void helper_rotate_coord_pairs(float x, float y, float angle, float* newX, float* newY){
    float sin = std::sin(angle);
    float cos = std::cos(angle);
    *newX = x*cos - y*sin;
    *newY = x*sin + y*cos;
}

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

// Get cube parameters and return 2d coordinates
void helper_make_cube_2d(Cube* cube, Vec2* points_2d, Rot3* rot){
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
        helper_rotate_coord_pairs(points[i].y, points[i].z, rot->x, &points[i].y, &points[i].z);
    }
    for(int i = 0; i < 8; i++){
        helper_rotate_coord_pairs(points[i].z, points[i].x, rot->y, &points[i].z, &points[i].x);
    }
    for(int i = 0; i < 8; i++){
        helper_rotate_coord_pairs(points[i].x, points[i].y, rot->z, &points[i].x, &points[i].y);
    }

    for(int i = 0; i < 8; i++){
        points[i].x += cube->cords.x;
        points[i].y += cube->cords.y;
        points[i].z += cube->cords.z;
        helper_make2D(&points[i], &points_2d[i]);
    }
}

void helper_render_cube(SDL_Renderer* sdl_renderer, Vec2* points_2d){
    for(int i = 0; i < 12; i++){
        SDL_RenderLine(sdl_renderer, points_2d[lines[i][0]].x, points_2d[lines[i][0]].y,
                         points_2d[lines[i][1]].x, points_2d[lines[i][1]].y);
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

void update(Rot3* rot){
    float pi = std::numbers::pi_v<float>;
    rot->x += 0.02f;
    if(rot->x > 2*pi) rot->x -= 2*pi;
    rot->y += 0.02f;
    if(rot->y > 2*pi) rot->y -= 2*pi;
    rot->z += 0.02f;
    if(rot->z > 2*pi) rot->z -= 2*pi;
}

void render(SDL_Renderer* sdl_renderer, Rot3* rot){
    SDL_SetRenderDrawColor(sdl_renderer, 0x00, 0x00, 0x00, 0x00);
    SDL_RenderClear(sdl_renderer);

    SDL_SetRenderDrawColor(sdl_renderer, 0xFF, 0xFF, 0xFF, 0x00);
    Vec3 cube_coords = {
        .x = 50.0f,
        .y = 50.0f,
        .z = 300.0f
    };
    Cube cube = {
        .cords = cube_coords,
        .side_length = 50
    };
    
    Vec2 projected_coords[8];
    helper_make_cube_2d(&cube, projected_coords, rot);
    helper_render_cube(sdl_renderer, projected_coords);

    SDL_RenderPresent(sdl_renderer);
}

int main(){
    create_frame();
    Rot3 rot = {
        .x = 0.0f,
        .y = 0.0f,
        .z = 0.0f
    }; 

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
    
    // Get global boolean array updated by STL during SDL_PollEvent() Internally
    const bool* keyboard_state = SDL_GetKeyboardState(nullptr);
    bool running = true;
    Uint64 fps = 0;
    Uint64 lastTime = 0;
    while(running){
        // Event handling loop
        Uint64 begin = SDL_GetTicksNS();

        input(keyboard_state, &running);

        update(&rot);

        render(sdl_renderer, &rot);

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

    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(sdl_window);
    SDL_Quit();
    return 0;
}