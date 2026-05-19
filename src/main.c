#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

#include <SDL3/SDL.h>

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Event e;
static float mouse_x, mouse_y;

#define RUNNING 0
uint8_t app_flags = 1;

// -- cell related --
#define GRID_X 64
#define GRID_Y 32

#define CELL_SIZE 8

// 2 -> dead cell
// 1 -> active cell
// 3 -> activate in next iteration
// 4 -> kill in next iteratoin
static uint8_t cells[GRID_X][GRID_Y] = { 2 };
static uint8_t next_cells[GRID_X][GRID_Y] = { 2 };

static void draw_cells(void);

static void draw_grid(void);

static void clear_grid(void);

// simulation related
static uint8_t sim_running;
static SDL_FRect sim_run_rect;

static void run_simulation(void);

// all directions checking (8 dirs)
// x and y comprise of nested loop indices
static inline uint8_t check_right(uint8_t x, uint8_t y);
static inline uint8_t check_left(uint8_t x, uint8_t y);
static inline uint8_t check_top(uint8_t x, uint8_t y);
static inline uint8_t check_bottom(uint8_t x, uint8_t y);

static inline uint8_t check_top_right(uint8_t x, uint8_t y);
static inline uint8_t check_top_left(uint8_t x, uint8_t y);
static inline uint8_t check_bottom_right(uint8_t x, uint8_t y);
static inline uint8_t check_bottom_left(uint8_t x, uint8_t y);

int main(int argc, char** agrv){
    if(!SDL_Init(SDL_INIT_VIDEO)){
        perror("FAIELD::SDL_INIT\n");
        return 0;
    }

    window = SDL_CreateWindow("Window", 600, 600, SDL_WINDOW_RESIZABLE);
    renderer = SDL_CreateRenderer(window, NULL);

    sim_run_rect = (SDL_FRect){590, 0, 10, 10};

    while(app_flags & ( 1 << RUNNING)){
        while(SDL_PollEvent(&e)){
            if(e.type == SDL_EVENT_QUIT) app_flags &= ~(1 << RUNNING);
            if(e.type == SDL_EVENT_KEY_DOWN){
                if(e.key.scancode == SDL_SCANCODE_ESCAPE) app_flags &= ~(1 << RUNNING);
                if(e.key.scancode == SDL_SCANCODE_SPACE) sim_running = !sim_running;
                if(e.key.scancode == SDL_SCANCODE_C) clear_grid();
            }
            if(e.type = SDL_EVENT_MOUSE_BUTTON_DOWN){
                if(e.button.button == SDL_BUTTON_LEFT) {
                    SDL_GetMouseState(&mouse_x, &mouse_y);
                    uint8_t x_coord = (uint8_t)floor((mouse_x)/CELL_SIZE);
                    uint8_t y_coord = (uint8_t)floor((mouse_y)/CELL_SIZE);

                    if(x_coord <= GRID_X && y_coord <= GRID_Y)
                        cells[x_coord][y_coord] = 1;
                }
            }
        }
        
        run_simulation();
        
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        if(sim_running) SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        else SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
        SDL_RenderFillRect(renderer, &sim_run_rect);

        draw_grid();
        draw_cells();
        
        SDL_RenderPresent(renderer);
    }
    return 0;
}

static void draw_cells(void){
    SDL_FRect rect;
    rect.w = CELL_SIZE;
    rect.h = CELL_SIZE;
    for(uint8_t i=0;i<GRID_X;i++)
        for(uint8_t j=0;j<GRID_Y;j++){
            rect.x = CELL_SIZE * i;
            rect.y = CELL_SIZE * j;
            if(cells[i][j] == 1){
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                SDL_RenderFillRect(renderer, &rect);
            } else if(cells[i][j] == 3){
                SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
                SDL_RenderFillRect(renderer, &rect);
            } 
        }
}

static void draw_grid(void){
    SDL_FRect rect;
    rect.w = CELL_SIZE - 1;
    rect.h = CELL_SIZE - 1;

    for(uint8_t i = 0; i < GRID_X; i++)
        for(uint8_t j = 0; j < GRID_Y; j++){
            rect.x = CELL_SIZE * i;
            rect.y = CELL_SIZE * j;

            SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
            SDL_RenderFillRect(renderer, &rect);
        }
}

static void clear_grid(void){
    for(uint8_t i = 0; i< GRID_X; i++)
        for(uint8_t j = 0; j < GRID_Y; j++)
            cells[i][j] = 2;
}

static void run_simulation(void){
    memcpy(next_cells, cells, sizeof(cells));

    if(!sim_running) return;
    uint8_t n; // neighbours
    for(uint8_t i = 0; i < GRID_X; i++)
        for(uint8_t j = 0; j < GRID_Y; j++){
            n = 0;
            if(cells[i][j] == 1 || cells[i][j] == 2){
                n += check_top(i, j);
                n += check_bottom(i, j);
                n += check_right(i, j);
                n += check_left(i, j);

                n += check_top_right(i, j);
                n += check_top_left(i, j);
                n += check_bottom_right(i, j);
                n += check_bottom_left(i, j);

                if(cells[i][j] == 1){
                    if(n < 2) next_cells[i][j] = 4;
                    else if(n == 2 || n == 3) next_cells[i][j] = 1;
                    else if(n > 3) next_cells[i][j] = 4;
                } else if(cells[i][j] == 2){
                    if(n == 3) next_cells[i][j] = 3;
                }
            }
        }

    for(uint8_t i = 0; i < GRID_X; i++)
        for(uint8_t j = 0; j < GRID_Y; j++){
            if(next_cells[i][j] == 3) next_cells[i][j] = 1;
            else if(next_cells[i][j] == 4) next_cells[i][j] = 2;
        }
    
    memcpy(cells, next_cells, sizeof(next_cells));
}

static inline uint8_t check_left(uint8_t x, uint8_t y){
    // cell is located leftmost on grid (no need to check)
    if(!x) return 0;
    // perform check
    return (cells[x-1][y] == 1);
}

static inline uint8_t check_right(uint8_t x, uint8_t y){
    // cell is located righmost on grid (no need to check)
    if(x == GRID_X-1) return 0;
    // perform check
    return (cells[x+1][y] == 1);
}

static inline uint8_t check_top(uint8_t x, uint8_t y){
    // cell is topmost
    if(!y) return 0;
    return (cells[x][y-1] == 1);
}

static inline uint8_t check_bottom(uint8_t x, uint8_t y){
    // cell is bottom moss
    if(y == GRID_Y - 1) return 0;
    return (cells[x][y+1] == 1);
}

static inline uint8_t check_top_left(uint8_t x, uint8_t y){
    // cell is top left one
    if(!x && !y) return 0;
    return (cells[x-1][y-1] == 1);
}

static inline uint8_t check_top_right(uint8_t x, uint8_t y){
    // cell is top right
    if((x == CELL_SIZE-1) && (y == CELL_SIZE-1)) return 0;
    return (cells[x+1][y-1] == 1);
}

static inline uint8_t check_bottom_left(uint8_t x, uint8_t y){
    if(!x && (y == CELL_SIZE-1)) return 0;
    return (cells[x-1][y+1] == 1);
}

static inline uint8_t check_bottom_right(uint8_t x, uint8_t y){
    if((x == CELL_SIZE-1) && (y == CELL_SIZE-1)) return 0;
    return (cells[x+1][y+1] == 1);
}