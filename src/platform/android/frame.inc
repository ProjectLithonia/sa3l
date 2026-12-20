/* Frame drawing and presentation. Included by src/platform/sdl/sdl2.c. */

/* The game's frame, as far as the CPU goes: the per-scanline sequencing (VCount / HBlank interrupts, HBlank DMA,
 * the registers the game changes between lines) is stepped and every line's state is recorded for the GPU renderer. */
static void DrawFrame(uint16_t *pixels)
{
    int i;
    u8 activeParallaxMask = ComputeActiveParallaxMask();
    uint16_t plttBeforeWater[256];
    uint16_t plttAfterWater[256];
    int vcountWaterLine = -1;
    sLastVCountWaterLine = -1;
    uint16_t initHofs[4] = { 0 };
    uint16_t initVofs[4] = { 0 };
    BgHdmaSnapshot bgHdma = { 0 };
    (void)pixels;

    sSpriteColorStamp++;
    sHasUiOverlay = false;

    if (REG_DISPCNT & DISPCNT_FORCED_BLANK) {
        sHasSeparateBg = false;
        sBgNativeMode = false;
        sBgWidth = BG_NATIVE_WIDTH;
        sBgHeight = BG_NATIVE_HEIGHT;
        gSpriteUnderwaterNow = FALSE;
        GpuBeginFrame(false, 0);
        sGpuBlank = true;
        OverlayMenu_RenderInEngine(sUiOverlay555, DISPLAY_WIDTH, DISPLAY_HEIGHT);
        return;
    }

    if (gInGameplayStage && gStageData.stageState == STAGE_STATE_PLAYING
        && (REG_DISPCNT & (DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON)) != 0
        && (REG_WININ & 0x3F3Fu) == 0 && (REG_WINOUT & 0x3F3Fu) == 0) {
        REG_DISPCNT &= (u16) ~(DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON);
        gDisplayControl &= (u16) ~(DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON);
    }

    {
        static bool sWasInGameplayStage = false;
        if (!gInGameplayStage) {
            if (sWasInGameplayStage) {
                TilemapStore_ResetBgLayerRuntimeOpts();
                sWasInGameplayStage = false;
            }
        } else {
            sWasInGameplayStage = true;
        }
    }

    sHasSeparateBg = (gInGameplayStage && gParallaxBgMask != 0);
    if (!sHasSeparateBg) {
        sBgNativeMode = false;
        sBgWidth = BG_NATIVE_WIDTH;
        sBgHeight = BG_NATIVE_HEIGHT;
    }

    if (sHasSeparateBg) {
        memcpy(plttBeforeWater, PLTT, sizeof(plttBeforeWater));
        memcpy(plttAfterWater, PLTT, sizeof(plttAfterWater));
        for (int b = 0; b < 4; b++) {
            initHofs[b] = *(uint16_t *)(REG_ADDR_BG0HOFS + b * 4);
            initVofs[b] = *(uint16_t *)(REG_ADDR_BG0VOFS + b * 4);
        }
        if (activeParallaxMask != 0) {
            struct DMATransfer *hdma0 = &DMAList[0];
            bool hdma0Active = (hdma0->control & DMA_ENABLE) && (((hdma0->control & DMA_START_MASK) >> 12) == DMA_HBLANK);
            if (hdma0Active) {
                uintptr_t hdma0Dst = (uintptr_t)hdma0->dst;
                size_t hdma0Bytes = (size_t)hdma0->size * ((hdma0->control & DMA_32BIT) ? 4u : 2u);
                for (int b = 0; b < 4; b++) {
                    if (!(activeParallaxMask & (1 << b)))
                        continue;
                    uintptr_t regStart = (uintptr_t)(REG_ADDR_BG0HOFS + b * 4);
                    uintptr_t regEnd = regStart + 4;
                    if (hdma0Dst < regEnd && (hdma0Dst + hdma0Bytes) > regStart) {
                        bgHdma.active = true;
                        bgHdma.src = (const uint8_t *)hdma0->src;
                        bgHdma.dst = hdma0Dst;
                        bgHdma.size = hdma0->size;
                        bgHdma.control = hdma0->control;
                        hdma0->control &= ~DMA_ENABLE;
                        break;
                    }
                }
            }
        }
    }

    GpuBeginFrame(sHasSeparateBg, activeParallaxMask);
    s32 bg2RefX = SignExtend28(REG_BG2X);
    s32 bg2RefY = SignExtend28(REG_BG2Y);
    s32 bg3RefX = SignExtend28(REG_BG3X);
    s32 bg3RefY = SignExtend28(REG_BG3Y);
    uint32_t lastBg2X = REG_BG2X;
    uint32_t lastBg2Y = REG_BG2Y;
    uint32_t lastBg3X = REG_BG3X;
    uint32_t lastBg3Y = REG_BG3Y;

    for (i = 0; i < DISPLAY_HEIGHT; i++) {
        REG_VCOUNT = i;
        {
            u16 vcountTarget = ((REG_DISPSTAT & DISPSTAT_VCOUNT_INTR) || gVCountCompare != 0) ? gVCountCompare : ((REG_DISPSTAT >> 8) & 0xFF);
            if (vcountTarget == REG_VCOUNT) {
                REG_DISPSTAT |= DISPSTAT_VCOUNT;
                if ((REG_IME & 1) && (REG_IE & INTR_FLAG_VCOUNT) && (REG_DISPSTAT & DISPSTAT_VCOUNT_INTR)) {
                    gIrqVectorTable[INTR_INDEX_VCOUNT]();
                    if (sHasSeparateBg && vcountWaterLine < 0) {
                        vcountWaterLine = i;
                        sLastVCountWaterLine = i;
                        memcpy(plttAfterWater, PLTT, sizeof(plttAfterWater));
                    }
                }
            }
        }

        GpuRecordWorldLine(i, bg2RefX, bg2RefY, bg3RefX, bg3RefY);

        bg2RefX += (s16)REG_BG2PB;
        bg2RefY += (s16)REG_BG2PD;
        bg3RefX += (s16)REG_BG3PB;
        bg3RefY += (s16)REG_BG3PD;

        REG_DISPSTAT |= INTR_FLAG_HBLANK;

        if (i + 1 < DISPLAY_HEIGHT) {
            const struct DMATransfer *hdma0 = &DMAList[0];
            bool hdma0Active = (hdma0->control & DMA_ENABLE) && (((hdma0->control & DMA_START_MASK) >> 12) == DMA_HBLANK);
            uintptr_t hdma0Dst = hdma0Active ? (uintptr_t)hdma0->dst : 0;
            size_t hdma0Bytes = hdma0Active ? ((size_t)hdma0->size * ((hdma0->control & DMA_32BIT) ? 4u : 2u)) : 0;

            RunDMAs(DMA_HBLANK);

            if ((REG_IME & 1) && (REG_IE & INTR_FLAG_HBLANK) && (REG_DISPSTAT & DISPSTAT_HBLANK_INTR))
                gIrqVectorTable[INTR_INDEX_HBLANK]();

            {
                bool bg2XWritten = hdma0Active && hdma0Dst <= (uintptr_t)&REG_BG2X_H && (hdma0Dst + hdma0Bytes) > (uintptr_t)&REG_BG2X;
                bool bg2YWritten = hdma0Active && hdma0Dst <= (uintptr_t)&REG_BG2Y_H && (hdma0Dst + hdma0Bytes) > (uintptr_t)&REG_BG2Y;
                bool bg3XWritten = hdma0Active && hdma0Dst <= (uintptr_t)&REG_BG3X_H && (hdma0Dst + hdma0Bytes) > (uintptr_t)&REG_BG3X;
                bool bg3YWritten = hdma0Active && hdma0Dst <= (uintptr_t)&REG_BG3Y_H && (hdma0Dst + hdma0Bytes) > (uintptr_t)&REG_BG3Y;
                if (bg2XWritten || REG_BG2X != lastBg2X) {
                    bg2RefX = SignExtend28(REG_BG2X);
                    lastBg2X = REG_BG2X;
                }
                if (bg2YWritten || REG_BG2Y != lastBg2Y) {
                    bg2RefY = SignExtend28(REG_BG2Y);
                    lastBg2Y = REG_BG2Y;
                }
                if (bg3XWritten || REG_BG3X != lastBg3X) {
                    bg3RefX = SignExtend28(REG_BG3X);
                    lastBg3X = REG_BG3X;
                }
                if (bg3YWritten || REG_BG3Y != lastBg3Y) {
                    bg3RefY = SignExtend28(REG_BG3Y);
                    lastBg3Y = REG_BG3Y;
                }
            }
        } else {
            if ((REG_IME & 1) && (REG_IE & INTR_FLAG_HBLANK) && (REG_DISPSTAT & DISPSTAT_HBLANK_INTR))
                gIrqVectorTable[INTR_INDEX_HBLANK]();
        }

        REG_DISPSTAT &= ~INTR_FLAG_HBLANK;
        REG_DISPSTAT &= ~INTR_FLAG_VCOUNT;
    }

    if (bgHdma.active) {
        DMAList[0].control = bgHdma.control;
    }
    if (sHasSeparateBg) {
        GpuRecordBgPass(activeParallaxMask, plttBeforeWater, plttAfterWater, vcountWaterLine, initHofs, initVofs, &bgHdma);
    }

    /* the in-engine menu and the box view are drawn by the CPU into one overlay the GPU draws over the world */
    {
        bool menu = OverlayMenu_IsEmbeddedButtonConfig() || OverlayMenu_IsEmbeddedDisplayConfig() || OverlayMenu_IsEmbeddedModsConfig();
        if (menu || gBoxViewOn) {
            memset(sUiOverlay555, 0, (size_t)DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t));
            DrawBoxView(NULL);
            OverlayMenu_RenderInEngine(sUiOverlay555, DISPLAY_WIDTH, DISPLAY_HEIGHT);
            sHasUiOverlay = true;
        } else {
            OverlayMenu_RenderInEngine(sUiOverlay555, DISPLAY_WIDTH, DISPLAY_HEIGHT);
        }
    }
    if (!sInVDraw) {
        sGpuReadback = true;
        GpuRenderFrame();
        sGpuReadback = false;
    }
    gSpriteUnderwaterNow = FALSE;
}

/* SDL_RENDER_DEVICE_RESET: the GL context was lost while the app was in the background (Android does this after a
 * long time with the screen off). SDL has made a new context, but its renderer still belongs to the dead one and
 * every draw through it fails, and all textures are gone. The renderer is made again and everything that lived in
 * the old context is forgotten; the next frame builds it all anew. */
static void Platform_RendererLost(void)
{
    SDL_GLContext stray = SDL_GL_GetCurrentContext(); /* the context SDL made in place of the lost one */
    SDL_Log("[GPU] GL context lost: making the renderer again");
    GpuContextLost();
    TouchControls_RendererLost();
    OverlayMenu_RendererLost();
    /* destroying the renderer destroys its textures */
    sdlHudTexture = NULL;
    sdlBgTexture = NULL;
    sHudTexWidth = sHudTexHeight = 0;
    sBgTexWidth = sBgTexHeight = 0;
    sLogicalW = sLogicalH = 0;
    if (sdlRenderer != NULL) {
        SDL_DestroyRenderer(sdlRenderer);
        sdlRenderer = NULL;
    }
    if (stray != NULL) {
        SDL_GL_DeleteContext(stray);
    }
    sdlRenderer = SDL_CreateRenderer(sdlWindow, -1, gUserSettings.vsync ? SDL_RENDERER_PRESENTVSYNC : 0);
    if (sdlRenderer == NULL) {
        SDL_Log("[GPU] renderer could not be made again: %s", SDL_GetError());
        return;
    }
    SDL_SetRenderDrawColor(sdlRenderer, 0, 0, 0, 255);
    SDL_RenderClear(sdlRenderer);
}

static SDL_Texture *EnsureStreamTexture(SDL_Texture **tex, int *curW, int *curH, int w, int h)
{
    if (*tex == NULL || *curW != w || *curH != h) {
        if (*tex != NULL) {
            SDL_DestroyTexture(*tex);
        }
        *tex = SDL_CreateTexture(sdlRenderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, w, h);
        if (*tex != NULL) {
            SDL_SetTextureBlendMode(*tex, SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(*tex, SDL_ScaleModeNearest);
        }
        *curW = w;
        *curH = h;
    }
    return *tex;
}

void VDraw(void)
{
    sInVDraw = true;
    DrawFrame(gameImage);
    sInVDraw = false;
    GpuRenderFrame();
    if (sHasUiOverlay && EnsureStreamTexture(&sdlUiTexture, &sUiTexW, &sUiTexH, DISPLAY_WIDTH, DISPLAY_HEIGHT) != NULL) {
        size_t n = (size_t)DISPLAY_WIDTH * DISPLAY_HEIGHT;
        for (size_t k = 0; k < n; k++) {
            u16 c = sUiOverlay555[k];
            sUiRgba[k] = (c != 0) ? Bgr555ToAbgr8888(c & 0x7FFFu, 255) : 0;
        }
        SDL_UpdateTexture(sdlUiTexture, NULL, sUiRgba, DISPLAY_WIDTH * sizeof(uint32_t));
    }
    sHasHudCanvas = false;
    if (sdlHudTexture != NULL) {
        sHasHudCanvas = ComposeHudOverlay();
        if (sHasHudCanvas
            && EnsureStreamTexture(&sdlHudCanvasTexture, &sHudCanvasW, &sHudCanvasH, gBaseDisplayWidth, gBaseDisplayHeight) != NULL) {
            size_t hudPixels = (size_t)gBaseDisplayWidth * gBaseDisplayHeight;
            for (size_t i = 0; i < hudPixels; i++) {
                uint16_t c = hudImage[i];
                if (c & 0x8000u) {
                    sHudRgba[i] = (Bgr555ToAbgr8888(c & 0x7FFFu, 255) & 0x00FFFFFFu) | ((uint32_t)hudAlpha[i] << 24);
                } else {
                    sHudRgba[i] = 0;
                }
            }
            SDL_UpdateTexture(sdlHudCanvasTexture, NULL, sHudRgba, gBaseDisplayWidth * sizeof(uint32_t));
        }
    }
    sHasHudOverlay = sGpuHudHasSprites || sHasHudCanvas;
    REG_VCOUNT = DISPLAY_HEIGHT + 1; // prep for being in VBlank period
}
