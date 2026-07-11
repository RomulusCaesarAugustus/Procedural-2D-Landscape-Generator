#include <datastructs/matrices.h>
#include <stdlib.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>
#include <SDL3_image/SDL_image.h>
#include <time.h>

typedef struct
{
    float x;
    float y;
} fv2;

typedef struct
{
    float value;
    int r;
    int g;
    int b;
}colormap;

typedef struct {
    int r;
    int g;
    int b;
}rgb;

colormap cmaps[12] =
{
    {0.00,   5,  20,  60},
    {0.10,  15,  55, 120},
    {0.18,  40, 110, 180},
    {0.25, 140, 205, 225},
    {0.27, 228, 215, 175},

    {0.33, 110, 160,  70},
    {0.45,  70, 125,  60},
    {0.58,  95, 120,  70},
    {0.72, 135, 120, 100},
    {0.80, 175, 170, 160},
    {0.94, 220, 220, 220},
    {1.00, 250, 250, 250}
};

rgb LerpCol(float v) {
    
    float rmin = 0;
    float rmax = 0;
    rgb minval = {};
    rgb maxval = {};

    for (size_t i = 0; i < 12; i++)
    {
        if (v > cmaps[i].value) {
            rmin = cmaps[i].value;
            rmax = cmaps[i+1].value;
            
            minval.r = cmaps[i].r;
            minval.g = cmaps[i].g;
            minval.b = cmaps[i].b;
            
            maxval.r = cmaps[i+1].r;
            maxval.g = cmaps[i+1].g;
            maxval.b = cmaps[i+1].b;
        }
    }
    
    int rlerped = (float)minval.r + (v-rmin)/(rmax-rmin) * (maxval.r-minval.r);
    int glerped = (float)minval.g + (v-rmin)/(rmax-rmin) * (maxval.g-minval.g);
    int blerped = (float)minval.b + (v-rmin)/(rmax-rmin) * (maxval.b-minval.b);
    
    rgb lerpedrgb = {
        .r = rlerped,
        .g = glerped,
        .b = blerped
    };

    return lerpedrgb;
    
}
int getMinfromSet(matrix *m){
    
    int value = 0;
    
    for (size_t i = 0; i < m->c; i++)
    {
        for (size_t j = 0; j < m->r; j++)
        {
            if (accessdata(m, j, i) < value) {
                value = accessdata(m, j, i);
            }
        }
        
    }
    return value;
}
int getMaxfromSet(matrix *m){
    int value = 0;
    
    for (size_t i = 0; i < m->c; i++)
    {
        for (size_t j = 0; j < m->r; j++)
        {
            if (accessdata(m, j, i) > value) {
                value = accessdata(m, j, i);
            }
        }
        
    }
    return value;
}
float normalizeValue(int v, int min, int max){
    return ((float)v-(float)min)/((float)max-(float)min);
}

void squareStep(matrix *grid, int step, float roughness)
{

    int midpoint = 0;
    float randomOffset = 0;

    for (size_t y = 0; y < grid->c - step; y += step)
    {
        for (size_t x = 0; x < grid->r - step; x += step)
        {
            randomOffset = ((rand() % 2001) - 1000) / 1000.0f * roughness;
            midpoint = ((accessdata(grid, x, y) + accessdata(grid, x + step, y) +
                         accessdata(grid, x, y + step) + accessdata(grid, x + step, y + step)) /
                        4) +
                       randomOffset;
            setData(grid, x + (step / 2), y + (step / 2), midpoint);
        }
    }
}

void diamondStep(matrix *grid, int step, float roughness)
{

    int sum = 0;
    int count = 0;
    int value = 0;
    float randomOffset;

    for (size_t y = 0; y < grid->c; y += step / 2)
    {

        int startX = ((y / (step/2)) % 2 == 0) ? (step/2) : 0;

        for (size_t x = startX; x < grid->r - step; x += step)
        {
            sum = 0;
            count = 0;
            randomOffset = ((rand() % 2001) - 1000) / 1000.0f * roughness;
            if (y >= step / 2)
            {
                sum += accessdata(grid, x, y - step / 2);
                count++;
            }

            if (y + step / 2 < grid->r)
            {
                sum += accessdata(grid, x, y + step / 2);
                count++;
            }

            if (x >= step / 2)
            {
                sum += accessdata(grid, x - step / 2, y);
                count++;
            }

            if (x + step / 2 < grid->c)
            {
                sum += accessdata(grid, x + step / 2, y);
                count++;
            }
            value = (sum / count) + randomOffset;
            setData(grid, x, y, value);
        }
    }
}

void generateTexture()
{
    FILE *hmap = fopen("assets/heightmap.ppm", "wb");
    FILE *cmap = fopen("assets/colourmap.ppm", "wb");

    int width = 1025;
    int height = 1025;
    int chunkSize = width - 1;
    float roughness = 55;


    fprintf(hmap, "P6\n%d %d\n255\n", width, height);    
    fprintf(cmap, "P6\n%d %d\n255\n", width, height);


    matrix grid = createMatrix(width, height);

    setData(&grid, 0, 0, rand() % 100);
    setData(&grid, 0, 0 + chunkSize, rand() % 100);
    setData(&grid, 0 + chunkSize, 0, rand() % 100);
    setData(&grid, 0 + chunkSize, 0 + chunkSize, rand() % 100);
    /* 
    printf("%d\n", accessdata(&grid, 0, 0));
    printf("%d\n", accessdata(&grid, 0, 0 + chunkSize));
    printf("%d\n", accessdata(&grid, 0 + chunkSize, 0));
    printf("%d\n", accessdata(&grid, 0 + chunkSize, 0 + chunkSize));
     */
    while (chunkSize > 1)
    {
        squareStep(&grid, chunkSize, roughness);
        diamondStep(&grid, chunkSize, roughness);
        chunkSize /= 2;
        roughness *= 0.7;
    }

    int col_bw;
    int minset = getMinfromSet(&grid);
    int maxset = getMaxfromSet(&grid);

    rgb col_rgb = {};

    for (size_t i = 0; i < 1025; i++)
    {
        for (size_t j = 0; j < 1025; j++)
        {
            col_bw = normalizeValue(accessdata(&grid, j, i), minset, maxset) * 255;

            fputc(col_bw, hmap);
            fputc(col_bw, hmap);
            fputc(col_bw, hmap);
        }
        
    }

    for (size_t i = 0; i < 1025; i++)
    {
        for (size_t j = 0; j < 1025; j++)
        {
            
            col_rgb = LerpCol(normalizeValue(accessdata(&grid, j, i), minset, maxset));

            fputc(col_rgb.r, cmap);
            fputc(col_rgb.g, cmap);
            fputc(col_rgb.b, cmap);
        }
        
    }
    
    fclose(hmap);
    fclose(cmap);
}

int main()
{

    SDL_Init(0);

    srand(time(0));

    generateTexture();

    SDL_Window *appWindow = SDL_CreateWindow("TerrainGen", 1920, 1080, SDL_WINDOW_FULLSCREEN);
    SDL_Renderer *gameRenderer = SDL_CreateRenderer(appWindow, NULL);
    SDL_Event gameevent;

    SDL_Texture *heightmapTexture = IMG_LoadTexture(gameRenderer, "assets/heightmap.ppm");
    SDL_Texture *colourmapTexture = IMG_LoadTexture(gameRenderer, "assets/colourmap.ppm");

    SDL_Texture *texturemaps[2] = {
        heightmapTexture, colourmapTexture
    };

    if (!heightmapTexture)
    {
        printf("Failed to load texture: %s\n", SDL_GetError());
    }
    if (!colourmapTexture)
    {
        printf("Failed to load texture: %s\n", SDL_GetError());
    }

    SDL_Rect viewport = {
        .h = 1024,
        .w = 1024,
        .x = 1920 / 4,
        .y = 30
    };

    SDL_SetRenderViewport(gameRenderer, &viewport);
    SDL_FRect MapShape = {
        .h = 1024,
        .w = 1024,
        .x = 0,
        .y = 0};

    int appRunning = 1;
    int texturenum = 0;

    while (appRunning == 1)
    {
        while (SDL_PollEvent(&gameevent))
        {
            switch (gameevent.type)
            {
            case SDL_EVENT_QUIT:
                appRunning = 0;
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                texturenum = (texturenum + 1) % 2;
            }
            
        }
        SDL_SetRenderDrawColor(gameRenderer, 0, 0, 0, 0);
        SDL_RenderClear(gameRenderer);

        SDL_RenderTexture(gameRenderer, texturemaps[texturenum], NULL, &MapShape);

        SDL_RenderPresent(gameRenderer);
    }

    SDL_DestroyWindow(appWindow);
    SDL_Quit();

    return 0;
}