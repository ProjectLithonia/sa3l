/* The first-run screen that asks for the ROM and extracts it. Included by src/platform/sdl/sdl2.c. */

#include <pthread.h>
#include <stdatomic.h>

typedef struct {
    BootRomScreen *scr;
    char path[1024];
    _Atomic int done;
    _Atomic int ok;
} AndroidExtractCtx;

static void *AndroidExtractThread(void *arg)
{
    AndroidExtractCtx *ctx = (AndroidExtractCtx *)arg;
    bool32 ok = BootRomScreen_SubmitPath(ctx->scr, ctx->path);
    atomic_store_explicit(&ctx->ok, ok ? 1 : 0, memory_order_release);
    atomic_store_explicit(&ctx->done, 1, memory_order_release);
    return NULL;
}

static void AndroidRenderBootFrame(SDL_Renderer *ren, SDL_Texture *tex, const BootRomScreen *scr, u16 *fb, u32 *rgba)
{
    BootRomScreen_Render(scr, fb, 240, 160);
    for (int p = 0; p < 240 * 160; p++) {
        u16 c = fb[p];
        u32 r = ((u32)(c & 0x1F) * 255U) / 31U;
        u32 g = ((u32)((c >> 5) & 0x1F) * 255U) / 31U;
        u32 b = ((u32)((c >> 10) & 0x1F) * 255U) / 31U;
        rgba[p] = 0xFF000000U | (b << 16) | (g << 8) | r;
    }
    SDL_UpdateTexture(tex, NULL, rgba, 240 * (int)sizeof(u32));
    SDL_RenderClear(ren);
    SDL_RenderCopy(ren, tex, NULL, NULL);
    SDL_RenderPresent(ren);
}

/* false: no ROM was accepted and the game cannot start */
static bool Android_RunBootRomScreen(void)
{
    /* On Android, never auto-check for baserom_sa3.gba beside the binary.
     * Initialize SDL once, reuse the window/renderer for the main game, and
     * use the native Storage Access Framework file picker via Browse. */
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "1");
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) < 0) {
        SDL_Log("Error: SDL_Init failed on Android: %s", SDL_GetError());
        RomLoader_Shutdown();
        return false;
    }
    fullScreenFlags = SDL_WINDOW_FULLSCREEN_DESKTOP;
    sdlWindow = SDL_CreateWindow("Sonic Advance 3", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720,
                                 SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_ALLOW_HIGHDPI);
    sdlRenderer = sdlWindow ? SDL_CreateRenderer(sdlWindow, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (sdlRenderer == NULL && sdlWindow != NULL) {
        sdlRenderer = SDL_CreateRenderer(sdlWindow, -1, 0);
    }
    SDL_Texture *bootTex = sdlRenderer ? SDL_CreateTexture(sdlRenderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, 240, 160) : NULL;
    u16 bootFb[240 * 160];
    u32 bootRgba[240 * 160];
    BootRomScreen bootScr;
    BootRomScreen_Init(&bootScr);
    bool bootRunning = (sdlWindow != NULL && sdlRenderer != NULL && bootTex != NULL);
    bool extracting = false;
    pthread_t extractThread;
    AndroidExtractCtx extractCtx;
    memset(&extractCtx, 0, sizeof(extractCtx));
    if (!bootRunning) {
        SDL_Log("Error: failed to create Android boot window/renderer/texture: %s", SDL_GetError());
    }
    while (bootRunning && (bootScr.state != BOOT_ROM_READY || extracting)) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                if (!extracting) {
                    bootRunning = false;
                }
            } else if (!extracting && ev.type == SDL_FINGERDOWN) {
                int mx = (int)(ev.tfinger.x * 240.0f);
                int my = (int)(ev.tfinger.y * 160.0f);
                if (BootRomScreen_HitTestBrowse(240, 160, mx, my)) {
                    snprintf(bootScr.statusText, sizeof(bootScr.statusText), "Opening file picker...");
                    AndroidRenderBootFrame(sdlRenderer, bootTex, &bootScr, bootFb, bootRgba);

                    char chosen[1024];
                    if (Platform_PickRomFile(chosen, sizeof(chosen))) {
                        /* Launch verification + asset extraction on a background thread
                         * so the UI keeps drawing the animated progress screen even
                         * while Android recreates the SurfaceView after the picker closes. */
                        extractCtx.scr = &bootScr;
                        snprintf(extractCtx.path, sizeof(extractCtx.path), "%s", chosen);
                        atomic_store_explicit(&extractCtx.done, 0, memory_order_relaxed);
                        atomic_store_explicit(&extractCtx.ok, 0, memory_order_relaxed);
                        bootScr.state = BOOT_ROM_EXTRACTING;
                        bootScr.progressPct = 5;
                        snprintf(bootScr.statusText, sizeof(bootScr.statusText), "Extracting assets...");
                        if (pthread_create(&extractThread, NULL, AndroidExtractThread, &extractCtx) == 0) {
                            extracting = true;
                        } else {
                            BootRomScreen_SubmitPath(&bootScr, chosen);
                        }
                    } else {
                        snprintf(bootScr.statusText, sizeof(bootScr.statusText), "Tap Browse to select ROM...");
                    }
                }
            }
        }
        if (extracting) {
            int pct = 0;
            char label[64] = "";
            CExtractor_GetProgress(&pct, label, sizeof(label));
            if (pct > 0) {
                bootScr.progressPct = pct;
            }
            if (label[0] != '\0') {
                snprintf(bootScr.statusText, sizeof(bootScr.statusText), "%s %d%%", label, bootScr.progressPct);
            }
            if (atomic_load_explicit(&extractCtx.done, memory_order_acquire)) {
                pthread_join(extractThread, NULL);
                extracting = false;
                SDL_Log("SA3Android: background extraction finished state=%d status=%s err=%s",
                        (int)bootScr.state, bootScr.statusText, bootScr.errorText);
            }
        }
        AndroidRenderBootFrame(sdlRenderer, bootTex, &bootScr, bootFb, bootRgba);
        SDL_Delay(33);
    }
    if (bootTex) {
        SDL_DestroyTexture(bootTex);
    }
    if (bootScr.state != BOOT_ROM_READY) {
        RomLoader_Shutdown();
        return false;
    }
    return true;
}
