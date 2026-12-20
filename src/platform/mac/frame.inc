/* Frame drawing and presentation. Included by src/platform/sdl/sdl2.c. */

/* A headless run on the GPU renderer: the frame is drawn now and read back, opaque, into sWorldRgba and pixels. */
static void DrawFrameGpuReadback(uint16_t *pixels)
{
    size_t n = (size_t)DISPLAY_WIDTH * DISPLAY_HEIGHT;
    if (!headless) {
        return;
    }
    GpuRenderFrame();
    if (!GpuReadbackWorld(sWorldRgba, DISPLAY_WIDTH, DISPLAY_HEIGHT)) {
        fprintf(stderr, "[GPU] headless readback failed\n");
        exit(1);
    }
    for (size_t k = 0; k < n; k++) {
        uint32_t c = sWorldRgba[k] | 0xFF000000u;
        if (sHasUiOverlay && GpuUiOverlay()[k] != 0) {
            c = Bgr555ToAbgr8888(GpuUiOverlay()[k] & 0x7FFFu, 255);
        }
        sWorldRgba[k] = c;
        pixels[k] = (uint16_t)(((c >> 3) & 0x1F) | (((c >> 11) & 0x1F) << 5) | (((c >> 19) & 0x1F) << 10));
    }
}

static void DrawFrame(uint16_t *pixels)
{
    int i;
    int j;
    static uint16_t scanlines[MAX_DISPLAY_HEIGHT][MAX_DISPLAY_WIDTH];
    u8 activeParallaxMask = ComputeActiveParallaxMask();
    uint16_t plttBeforeWater[256];
    uint16_t plttAfterWater[256];
    int vcountWaterLine = -1;
    sLastVCountWaterLine = -1;
    uint16_t initHofs[4] = { 0 };
    uint16_t initVofs[4] = { 0 };
    BgHdmaSnapshot bgHdma = { 0 };
    bool hasAdditive = false;

    sSpriteColorStamp++;
    sHasUiOverlay = false;
    if (sWorldTrueAny) {
        memset(sWorldTrue, 0, sizeof(sWorldTrue));
        sWorldTrueAny = false;
    }

    if (REG_DISPCNT & DISPCNT_FORCED_BLANK) {
        sHasSeparateBg = false;
        sBgNativeMode = false;
        sBgWidth = BG_NATIVE_WIDTH;
        sBgHeight = BG_NATIVE_HEIGHT;
        gSpriteUnderwaterNow = FALSE;
        if (GpuMode()) {
            GpuBeginFrame(false, 0);
            GpuSetBlank();
            OverlayMenu_RenderInEngine(GpuUiOverlay(), DISPLAY_WIDTH, DISPLAY_HEIGHT);
            DrawFrameGpuReadback(pixels);
            return;
        }
        for (size_t k = 0; k < (size_t)DISPLAY_WIDTH * DISPLAY_HEIGHT; k++) {
            pixels[k] = 0xFFFFu;
        }
        OverlayMenu_RenderInEngine(pixels, DISPLAY_WIDTH, DISPLAY_HEIGHT);
        return;
    }

    if (gInGameplayStage && gStageData.stageState == STAGE_STATE_PLAYING
        && (REG_DISPCNT & (DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON)) != 0
        && (REG_WININ & 0x3F3Fu) == 0 && (REG_WINOUT & 0x3F3Fu) == 0) {
        if (headless) {
            fprintf(stderr,
                    "[RENDER_INVARIANT] FAIL: window bit(s) enabled (DISPCNT=0x%04x) with WININ=0 WINOUT=0 during active gameplay (would blank viewport to PLTT[0])\n",
                    (unsigned)REG_DISPCNT);
            exit(1);
        }
        REG_DISPCNT &= (u16)~(DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON);
        gDisplayControl &= (u16)~(DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON);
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

    if (GpuMode()) {
        GpuBeginFrame(sHasSeparateBg, activeParallaxMask);
    }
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

        if (GpuMode()) {
            /* normal play: the line's state is recorded for the GPU renderer, nothing is drawn here */
            GpuRecordWorldLine(i, bg2RefX, bg2RefY, bg3RefX, bg3RefY);
        } else {
            if (sHasSeparateBg) {
                sWorldAdditiveBldAlpha[i] = REG_BLDALPHA;
            } else {
                // Render the backdrop color before the each individual scanline.
                // HBlank interrupt code could have changed it inbetween lines.
                memsetu16(scanlines[i], *(uint16_t *)PLTT, DISPLAY_WIDTH);
            }
            DrawScanline(scanlines[i], i, bg2RefX, bg2RefY, bg3RefX, bg3RefY, activeParallaxMask, sHasSeparateBg,
                         &sWorldRgba[i * DISPLAY_WIDTH], &sWorldAdditiveColor[i * DISPLAY_WIDTH], &hasAdditive);
        }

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
                bool bg2XWritten = hdma0Active && hdma0Dst <= (uintptr_t)&REG_BG2X_H
                                   && (hdma0Dst + hdma0Bytes) > (uintptr_t)&REG_BG2X;
                bool bg2YWritten = hdma0Active && hdma0Dst <= (uintptr_t)&REG_BG2Y_H
                                   && (hdma0Dst + hdma0Bytes) > (uintptr_t)&REG_BG2Y;
                bool bg3XWritten = hdma0Active && hdma0Dst <= (uintptr_t)&REG_BG3X_H
                                   && (hdma0Dst + hdma0Bytes) > (uintptr_t)&REG_BG3X;
                bool bg3YWritten = hdma0Active && hdma0Dst <= (uintptr_t)&REG_BG3Y_H
                                   && (hdma0Dst + hdma0Bytes) > (uintptr_t)&REG_BG3Y;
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

    if (GpuMode()) {
        if (sHasSeparateBg) {
            GpuRecordBgPass(activeParallaxMask, plttBeforeWater, plttAfterWater, vcountWaterLine, initHofs, initVofs, &bgHdma);
        }
        /* the in-engine menu and the box view are drawn by the CPU into one overlay the GPU draws over the world */
        bool menu = OverlayMenu_IsEmbeddedButtonConfig() || OverlayMenu_IsEmbeddedDisplayConfig() || OverlayMenu_IsEmbeddedModsConfig();
        if (menu || gBoxViewOn) {
            memset(GpuUiOverlay(), 0, (size_t)DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t));
            DrawBoxView(NULL);
            OverlayMenu_RenderInEngine(GpuUiOverlay(), DISPLAY_WIDTH, DISPLAY_HEIGHT);
            sHasUiOverlay = true;
        } else {
            OverlayMenu_RenderInEngine(GpuUiOverlay(), DISPLAY_WIDTH, DISPLAY_HEIGHT);
        }
        gSpriteUnderwaterNow = FALSE;
        DrawFrameGpuReadback(pixels);
        return;
    }

    if (sHasSeparateBg) {
        DrawBackgroundFrame(activeParallaxMask, plttBeforeWater, plttAfterWater, vcountWaterLine, initHofs, initVofs, &bgHdma);
        if (hasAdditive) {
            int bx, by, bw, bh;
            if (sBgNativeMode) {
                bx = 0;
                by = 0;
                bw = sBgWidth;
                bh = sBgHeight;
            } else {
                VideoConfig_GetBgSrcRect(gBaseDisplayWidth, gBaseDisplayHeight, &bx, &by, &bw, &bh);
            }
            for (i = 0; i < DISPLAY_HEIGHT; i++) {
                int bgY = sBgNativeMode ? i : (by + (int)(((long long)i * bh) / DISPLAY_HEIGHT));
                if (bgY < 0)
                    bgY = 0;
                if (bgY >= sBgHeight)
                    bgY = sBgHeight - 1;
                uint16_t bldAlpha = sWorldAdditiveBldAlpha[i];
                for (j = 0; j < DISPLAY_WIDTH; j++) {
                    size_t idx = (size_t)i * DISPLAY_WIDTH + (size_t)j;
                    uint16_t targetA = sWorldAdditiveColor[idx];
                    if (targetA & 0x8000u) {
                        int bgX = sBgNativeMode ? j : (bx + (int)(((long long)j * bw) / DISPLAY_WIDTH));
                        if (bgX < 0)
                            bgX = 0;
                        if (bgX >= sBgWidth)
                            bgX = sBgWidth - 1;
                        uint16_t targetB = bgImage[bgY * sBgWidth + bgX];
                        uint16_t blended = alphaBlendColorWithAlpha(targetA, targetB, bldAlpha);
                        sWorldRgba[idx] = Bgr555ToAbgr8888(blended, 255);
                    }
                }
            }
        }
    } else {
        // Copy to screen
        for (i = 0; i < DISPLAY_HEIGHT; i++) {
            uint16_t *src = scanlines[i];
            for (j = 0; j < DISPLAY_WIDTH; j++) {
                pixels[i * DISPLAY_WIDTH + j] = src[j];
            }
        }
    }
    DrawBoxView(pixels);
    if (!sHasSeparateBg) {
        OverlayMenu_RenderInEngine(pixels, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    }
    gSpriteUnderwaterNow = FALSE;
}

static bool DrawHudOverlay(uint16_t *pixels, u16 hudW, u16 hudH)
{
    bool hasAnyHud = false;
    struct scanlineData hudScanline;
    unsigned int blendMode = EffectiveBlendMode();
    bool fadeHudObj = ((blendMode == 2 || blendMode == 3) && (REG_BLDCNT & BLDCNT_TGT1_OBJ));

    if ((REG_DISPCNT & DISPCNT_FORCED_BLANK) || !(REG_DISPCNT & DISPCNT_OBJ_ON)) {
        return false;
    }

    for (int i = 0; i < OAM_ENTRY_COUNT; i++) {
        if (gOamHwExtFlags[i] & OAM_EXT_FLAG_IS_HUD) {
            hasAnyHud = true;
            break;
        }
    }
    if (!hasAnyHud) {
        return false;
    }

    memset(pixels, 0, (size_t)hudW * hudH * sizeof(uint16_t));
    memset(hudScanline.winMask, 0, hudW * sizeof(uint16_t));

    for (u16 y = 0; y < hudH; y++) {
        hudScanline.spriteRgbaAny = false;
        for (int l = 0; l < 4; l++) {
            memset(hudScanline.spriteLayers[l], 0, hudW * sizeof(uint16_t));
        }
        DrawOamSprites(&hudScanline, y, false, OAM_PASS_HUD, hudW, hudH, 0, false);
        uint16_t *dst = &pixels[y * hudW];
        for (int pr = 3; pr >= 0; pr--) {
            uint16_t *src = hudScanline.spriteLayers[pr];
            for (u16 x = 0; x < hudW; x++) {
                uint16_t c = src[x];
                if (getAlphaBit(c)) {
                    if (fadeHudObj) {
                        c = (blendMode == 2) ? alphaBrightnessIncrease(c) : alphaBrightnessDecrease(c);
                    }
                    dst[x] = c;
                }
            }
        }
    }

    return true;
}

/* Normal play: the frame is recorded by DrawFrame and drawn by the GPU; the CPU only draws the menu and HUD canvases. */
static void VDrawGpu(void)
{
    DrawFrame(gameImage);
    GpuRenderFrame();
    if (sHasUiOverlay) {
        if (sdlUiTexture == NULL || sUiTexW != DISPLAY_WIDTH || sUiTexH != DISPLAY_HEIGHT) {
            if (sdlUiTexture != NULL) {
                SDL_DestroyTexture(sdlUiTexture);
            }
            sdlUiTexture = SDL_CreateTexture(sdlRenderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, DISPLAY_WIDTH, DISPLAY_HEIGHT);
            if (sdlUiTexture != NULL) {
                SDL_SetTextureBlendMode(sdlUiTexture, SDL_BLENDMODE_BLEND);
                SDL_SetTextureScaleMode(sdlUiTexture, SDL_ScaleModeNearest);
            }
            sUiTexW = DISPLAY_WIDTH;
            sUiTexH = DISPLAY_HEIGHT;
        }
        if (sdlUiTexture != NULL) {
            const uint16_t *ui = GpuUiOverlay();
            size_t n = (size_t)DISPLAY_WIDTH * DISPLAY_HEIGHT;
            for (size_t k = 0; k < n; k++) {
                sUiRgba[k] = (ui[k] != 0) ? Bgr555ToAbgr8888(ui[k] & 0x7FFFu, 255) : 0;
            }
            SDL_UpdateTexture(sdlUiTexture, NULL, sUiRgba, DISPLAY_WIDTH * sizeof(uint32_t));
        }
    }
    sHasHudOverlay = false;
    if (sdlHudTexture != NULL) {
        sHasHudOverlay = ComposeHudOverlay();
        if (sHasHudOverlay) {
            size_t hudPixels = (size_t)gBaseDisplayWidth * gBaseDisplayHeight;
            for (size_t i = 0; i < hudPixels; i++) {
                uint16_t c = hudImage[i];
                sHudRgba[i] = (c & 0x8000u) ? ((Bgr555ToAbgr8888(c & 0x7FFFu, 255) & 0x00FFFFFFu) | ((uint32_t)hudAlpha[i] << 24)) : 0;
            }
            SDL_UpdateTexture(sdlHudTexture, NULL, sHudRgba, gBaseDisplayWidth * sizeof(uint32_t));
        }
    }
    REG_VCOUNT = DISPLAY_HEIGHT + 1; // prep for being in VBlank period
}

void VDraw(SDL_Texture *texture)
{
    if (!headless) {
        VDrawGpu();
        return;
    }
    size_t worldPixels = (size_t)DISPLAY_WIDTH * DISPLAY_HEIGHT;
    memset(gameImage, 0, worldPixels * sizeof(uint16_t));
    DrawFrame(gameImage);
    if (sHasSeparateBg) {
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
        SDL_UpdateTexture(texture, NULL, sWorldRgba, DISPLAY_WIDTH * sizeof(uint32_t));
        SyncBgTextureSize();
        if (sdlBgTexture != NULL) {
            SDL_UpdateTexture(sdlBgTexture, NULL, sBgRgba, sBgWidth * sizeof(uint32_t));
        }
    } else {
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE);
        for (size_t i = 0; i < worldPixels; i++) {
            sWorldRgba[i] = (sWorldTrueAny && sWorldTrue[i] != 0) ? sWorldTrue[i] : Bgr555ToAbgr8888(gameImage[i], 255);
        }
        SDL_UpdateTexture(texture, NULL, sWorldRgba, DISPLAY_WIDTH * sizeof(uint32_t));
    }
    if (sdlHudTexture != NULL) {
        sHasHudOverlay = ComposeHudOverlay();
        if (sHasHudOverlay) {
            size_t hudPixels = (size_t)gBaseDisplayWidth * gBaseDisplayHeight;
            for (size_t i = 0; i < hudPixels; i++) {
                uint16_t c = hudImage[i];
                if (c & 0x8000u) {
                    uint32_t r5 = c & 0x1Fu;
                    uint32_t g5 = (c >> 5) & 0x1Fu;
                    uint32_t b5 = (c >> 10) & 0x1Fu;
                    uint32_t r8 = (r5 << 3) | (r5 >> 2);
                    uint32_t g8 = (g5 << 3) | (g5 >> 2);
                    uint32_t b8 = (b5 << 3) | (b5 >> 2);
                    sHudRgba[i] = ((uint32_t)hudAlpha[i] << 24) | (b8 << 16) | (g8 << 8) | r8;
                } else {
                    sHudRgba[i] = 0;
                }
            }
            SDL_UpdateTexture(sdlHudTexture, NULL, sHudRgba, gBaseDisplayWidth * sizeof(uint32_t));
        }
    } else {
        sHasHudOverlay = false;
    }
    REG_VCOUNT = DISPLAY_HEIGHT + 1; // prep for being in VBlank period
}
