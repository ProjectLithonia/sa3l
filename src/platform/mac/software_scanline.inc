/* Software renderer: sprites and the scanline compositor. Included by src/platform/sdl/sdl2.c. */

// Draws each OAM entry's picture (LUA_MOD_PLAN.md Section 3.2, the renderer contract). Parts of
// this code heavily borrowed from NanoboyAdvance.
static void DrawOamSprites(struct scanlineData *scanline, uint16_t vcount, bool windowsEnabled, int pass, u16 viewWidth,
                           u16 viewHeight, u8 activeParallaxMask, bool separateBg)
{
    int i;
    unsigned int blendMode = EffectiveBlendMode();
    bool winShouldBlendPixel = true;
    bool separateHud = VideoConfig_IsHudOverlayActive();

    int16_t matrix[2][2] = {};
    (void)viewHeight;

    for (i = OAM_ENTRY_COUNT - 1; i >= 0; i--) {
        OamData *oam = &((OamData *)OAM)[i];
        bool isHudEntry = (gOamHwExtFlags[i] & OAM_EXT_FLAG_IS_HUD) != 0;
        if (pass == OAM_PASS_HUD) {
            if (!isHudEntry) {
                continue;
            }
        } else if (separateHud && isHudEntry) {
            continue;
        }
        if (!(gOamHwExtFlags[i] & OAM_EXT_FLAG_PICTURE)) {
            continue;
        }
        const Picture *pic = Picture_Get(gOamHwExtPic[i].picture);
        if (pic == NULL || pic->width == 0 || pic->height == 0) {
            continue;
        }

        bool isAffine = oam->split.affineMode & 1;
        bool doubleSizeOrDisabled = (oam->split.affineMode >> 1) & 1;
        bool isSemiTransparent = (oam->split.objMode == 1);
        bool isObjWin = (oam->split.objMode == 2);

        if (pass == OAM_PASS_OBJWIN) {
            if (!isObjWin) {
                continue;
            }
        } else if (isObjWin) {
            continue;
        }

        if (!(isAffine) && doubleSizeOrDisabled) // disable for non-affine
        {
            continue;
        }

        int width = pic->width;
        int height = pic->height;
        int rect_width = width;
        int rect_height = height;

        uint16_t *pixels = scanline->spriteLayers[oam->split.priority];

        int32_t x;
        int32_t y;
        if (gOamHwExtFlags[i] & OAM_EXT_FLAG_HAS_XY) {
            x = gOamHwExtX[i];
            y = gOamHwExtY[i];
        } else {
            x = oam->split.x;
            y = oam->split.y;
            if (x >= 256)
                x -= 512;
            if (y >= 160)
                y -= 256;
        }

        if (isAffine) {
            u8 matrixNum = oam->split.matrixNum * 4;

            OamData *oam1 = &((OamData *)OAM)[matrixNum];
            OamData *oam2 = &((OamData *)OAM)[matrixNum + 1];
            OamData *oam3 = &((OamData *)OAM)[matrixNum + 2];
            OamData *oam4 = &((OamData *)OAM)[matrixNum + 3];

            matrix[0][0] = oam1->all.affineParam;
            matrix[0][1] = oam2->all.affineParam;
            matrix[1][0] = oam3->all.affineParam;
            matrix[1][1] = oam4->all.affineParam;

            if (doubleSizeOrDisabled) // double size for affine
            {
                rect_width *= 2;
                rect_height *= 2;
            }
        } else {
            matrix[0][0] = 0x100;
            matrix[0][1] = 0;
            matrix[1][0] = 0;
            matrix[1][1] = 0x100;
        }

        int half_width = rect_width / 2;
        int half_height = rect_height / 2;
        x += half_width;
        y += half_height;

        // Does this sprite actually draw on this scanline?
        if (!((int)vcount >= (y - half_height) && (int)vcount < (y - half_height + rect_height))) {
            continue;
        }
        int32_t clipX0 = 0;
        int32_t clipX1 = (int32_t)viewWidth;
        if (gOamHwExtFlags[i] & OAM_EXT_FLAG_CLIP_RECT) {
            const OamClipRect *cl = &gOamHwExtClip[i];
            if ((int)vcount < cl->y0 || (int)vcount >= cl->y1) {
                continue;
            }
            if (cl->x0 > clipX0) {
                clipX0 = cl->x0;
            }
            if (cl->x1 < clipX1) {
                clipX1 = cl->x1;
            }
            if (clipX0 >= clipX1) {
                continue;
            }
        }
        int local_y = (oam->split.mosaic == 1) ? applySpriteVerticalMosaicEffect(vcount) - y : vcount - y;
        bool flipX = !isAffine && ((oam->split.matrixNum >> 3) & 1);
        bool flipY = !isAffine && ((oam->split.matrixNum >> 4) & 1);
        bool allowWater = (pass != OAM_PASS_HUD && !isHudEntry);
        const SpriteColors *sc = SpriteColorsFor(i, pic, allowWater);
        u16 fullLooks[3] = { gOamHwExtPic[i].look, sc->stateLook, LOOK_NONE };
        if (pic->fullColor && allowWater && gSpriteUnderwaterNow) {
            u16 unusedList;
            SpriteWaterChoice(gOamHwExtPic[i].underwaterColors, gOamHwExtPic[i].underwaterLook, COLORS_NONE, &unusedList, &fullLooks[2]);
        }

        bool occludeSolid = (pass == OAM_PASS_WORLD)
                            && ((gOamHwExtFlags[i] & (OAM_EXT_FLAG_WATER_SURFACE | OAM_EXT_FLAG_OCCLUDE_SOLID)) != 0);
        int32_t worldYForSurface = (int32_t)gCameraState.y + (int32_t)vcount;

        for (int local_x = -half_width; local_x < rect_width - half_width; local_x++) {
            int local_mosaicX;
            int tex_x;
            int tex_y;

            int global_x = local_x + x;

            if (global_x < clipX0 || global_x >= clipX1)
                continue;

            if (occludeSolid && gInGameplayStage && gTerrainActiveCollision != NULL) {
                /* Do not draw pixels through solid terrain walls/floors on FG0/FG1,
                 * while keeping the sprite in front of non-solid background/foreground decorations. */
                s32 wx = gCameraState.x + (s32)global_x;
                if (CharBoxes_SolidIn(wx, worldYForSurface, 0) || CharBoxes_SolidIn(wx, worldYForSurface, 1)) {
                    continue;
                }
            }

            if (oam->split.mosaic == 1) {
                // mosaic effect has to be applied to global coordinates otherwise
                // the mosaic will scroll
                local_mosaicX = applySpriteHorizontalMosaicEffect(global_x) - x;
                tex_x = ((matrix[0][0] * local_mosaicX + matrix[0][1] * local_y) >> 8) + (width / 2);
                tex_y = ((matrix[1][0] * local_mosaicX + matrix[1][1] * local_y) >> 8) + (height / 2);
            } else {
                tex_x = ((matrix[0][0] * local_x + matrix[0][1] * local_y) >> 8) + (width / 2);
                tex_y = ((matrix[1][0] * local_x + matrix[1][1] * local_y) >> 8) + (height / 2);
            }

            if (tex_x >= width || tex_y >= height || tex_x < 0 || tex_y < 0)
                continue;

            if (flipX)
                tex_x = width - tex_x - 1;
            if (flipY)
                tex_y = height - tex_y - 1;

            uint16_t color;
            uint32_t trueRgba = 0;
            if (pic->fullColor) {
                uint32_t src = pic->rgba[tex_y * width + tex_x];
                if ((src >> 24) == 0)
                    continue;
                u16 c555 = Rgba_To555(src);
                bool exact = (Rgba_From555(c555) & 0x00FFFFFFu) == (src & 0x00FFFFFFu);
                uint32_t outRgba;
                if (SpriteColorThrough(src, c555, exact, fullLooks, (gCoreFlags & FLAGS_PALETTE_FILTER_OBJ) != 0, &color, &outRgba)) {
                    if ((outRgba >> 24) == 0)
                        continue;
                    trueRgba = outRgba;
                }
            } else {
                uint8_t index = pic->pixels[tex_y * width + tex_x];
                if (index == 0)
                    continue;
                if (sc->isTrue[index]) {
                    if ((sc->rgba[index] >> 24) == 0)
                        continue;
                    trueRgba = sc->rgba[index];
                }
                color = sc->c555[index];
            }

            // if sprite mode is 2 then write to the window mask instead
            if (pass == OAM_PASS_OBJWIN) {
                if (scanline->winMask[global_x] & WINMASK_WINOUT)
                    scanline->winMask[global_x] = (REG_WINOUT >> 8) & 0x3F;
                continue;
            }
            if (pass == OAM_PASS_HUD && trueRgba != 0 && (trueRgba >> 24) < 128) {
                /* the HUD layer is 15-bit: half-clear pixels stay clear */
                continue;
            }

            // check if its enabled in the window (if window is enabled)
            winShouldBlendPixel = (windowsEnabled == false || scanline->winMask[global_x] & WINMASK_CLR);

            // has to be separated from the blend mode switch statement
            // because of OBJ semi transparancy feature
            uint8_t sprAlpha = 0;
            bool objAlphaBlended = false;
            bool allowSemiTransparent = isSemiTransparent
                && !(blendMode == 0u && ((REG_BLDALPHA & 0x1Fu) >= 16u) && (((REG_BLDALPHA >> 8) & 0x1Fu) == 0u));
            if (pass != OAM_PASS_HUD && winShouldBlendPixel
                && ((blendMode == 1 && (REG_BLDCNT & BLDCNT_TGT1_OBJ)) || allowSemiTransparent)) {
                uint16_t targetA = color;
                uint16_t targetB = 0;
                int hit = AlphaBlendWorldSelectTargetB(scanline, &targetB, oam->split.priority, 0, global_x, false,
                                                       activeParallaxMask, separateBg);
                if (hit == 1) {
                    color = alphaBlendColor(targetA, targetB);
                    objAlphaBlended = true;
                } else if (hit == 0 && separateBg) {
                    bool bgMaskedByWin = windowsEnabled && ((scanline->winMask[global_x] & activeParallaxMask) == 0);
                    if (bgMaskedByWin) {
                        if (REG_BLDCNT & BLDCNT_TGT2_BD) {
                            color = alphaBlendColor(targetA, *(uint16_t *)PLTT);
                            objAlphaBlended = true;
                        }
                    } else if (IsParallaxBgOrBackdropTargetB(activeParallaxMask)) {
                        unsigned int eva, evb;
                        ReadBldAlphaClamped(REG_BLDALPHA, &eva, &evb);
                        if (evb == 0) {
                            color = alphaBlendColor(targetA, 0);
                        } else if (eva + evb <= 16) {
                            uint8_t a = (uint8_t)((eva * 255u + 8u) / 16u);
                            if (a == 0) {
                                continue;
                            }
                            if (a == 255) {
                                a = 254;
                            }
                            sprAlpha = a;
                        } else {
                            sprAlpha = 255;
                        }
                        objAlphaBlended = true;
                    }
                }
            }
            if (pass != OAM_PASS_HUD && !objAlphaBlended && (REG_BLDCNT & BLDCNT_TGT1_OBJ) && winShouldBlendPixel) {
                switch (blendMode) {
                    case 2:
                        color = alphaBrightnessIncrease(color);
                        trueRgba = 0;
                        break;
                    case 3:
                        color = alphaBrightnessDecrease(color);
                        trueRgba = 0;
                        break;
                }
            }
            if (objAlphaBlended && sprAlpha == 0) {
                trueRgba = 0; /* mixed with what lies below in 15 bits, as the game's blending is */
            }

            // write pixel to pixel framebuffer
            pixels[global_x] = color | (1 << 15);
            if (pass != OAM_PASS_HUD) {
                scanline->spriteRgba[oam->split.priority][global_x] = trueRgba;
                scanline->spriteRgbaAny |= (trueRgba != 0);
            }
            if (separateBg) {
                scanline->spriteAlpha[oam->split.priority][global_x] = sprAlpha;
            }
        }
    }
}

static void DrawScanline(uint16_t *pixels, uint16_t vcount, s32 bg2RefX, s32 bg2RefY, s32 bg3RefX, s32 bg3RefY,
                         u8 activeParallaxMask, bool separateBg, uint32_t *worldRowRgba, uint16_t *additiveRow, bool *outHasAdditive)
{
    unsigned int mode = REG_DISPCNT & 3;
    int bgStart = (mode == 2) ? 2 : 0;
    int bgEnd = (mode == 1) ? 3 : 4;
    int bgnum, prnum;
    struct scanlineData scanline;
    unsigned int blendMode = EffectiveBlendMode();
    unsigned int xpos;

    // initialize all priority bookkeeping data
    for (int l = 0; l < 4; l++) {
        memset(scanline.layers[l], 0, DISPLAY_WIDTH * sizeof(uint16_t));
        memset(scanline.spriteLayers[l], 0, DISPLAY_WIDTH * sizeof(uint16_t));
        memset(scanline.spriteRgba[l], 0, DISPLAY_WIDTH * sizeof(uint32_t));
        if (separateBg) {
            memset(scanline.spriteAlpha[l], 0, DISPLAY_WIDTH * sizeof(uint8_t));
        }
    }
    scanline.spriteRgbaAny = false;
    uint32_t *trueRow = &sWorldTrue[vcount * DISPLAY_WIDTH];
    uint16_t trueRow15[MAX_DISPLAY_WIDTH];
    bool trueRowAny = false;
    memset(scanline.winMask, 0, DISPLAY_WIDTH * sizeof(uint16_t));
    memset(scanline.prioritySortedBgsCount, 0, sizeof(scanline.prioritySortedBgsCount));
    if (separateBg) {
        memset(worldRowRgba, 0, DISPLAY_WIDTH * sizeof(uint32_t));
        memset(additiveRow, 0, DISPLAY_WIDTH * sizeof(uint16_t));
    }

    for (bgnum = bgStart; bgnum < bgEnd; bgnum++) {
        uint16_t bgcnt = *(uint16_t *)(REG_ADDR_BG0CNT + bgnum * 2);
        uint16_t priority;
        scanline.bgcnts[bgnum] = bgcnt;
        scanline.bgtoprio[bgnum] = priority = (bgcnt & 3);

        char priorityCount = scanline.prioritySortedBgsCount[priority];
        scanline.prioritySortedBgs[priority][priorityCount] = bgnum;
        scanline.prioritySortedBgsCount[priority]++;
    }

    switch (mode) {
        case 0:
            // All backgrounds are text mode
            for (bgnum = 3; bgnum >= 0; bgnum--) {
                if (isbgEnabled(bgnum) && !(separateBg && (activeParallaxMask & (1 << bgnum)))) {
                    uint16_t bghoffs = *(uint16_t *)(REG_ADDR_BG0HOFS + bgnum * 4);
                    uint16_t bgvoffs = *(uint16_t *)(REG_ADDR_BG0VOFS + bgnum * 4);

                    RenderBGScanline(bgnum, scanline.bgcnts[bgnum], bghoffs, bgvoffs, vcount, scanline.layers[bgnum], DISPLAY_WIDTH,
                                     (const uint16_t *)PLTT);
                }
            }

            break;
        case 1:
            // BG2 is affine
            bgnum = 2;
            if (isbgEnabled(bgnum)) {
                RenderRotScaleBGScanline(bgnum, scanline.bgcnts[bgnum], bg2RefX, bg2RefY, vcount, scanline.layers[bgnum]);
            }
            // BG0 and BG1 are text mode
            for (bgnum = 1; bgnum >= 0; bgnum--) {
                if (isbgEnabled(bgnum) && !(separateBg && (activeParallaxMask & (1 << bgnum)))) {
                    uint16_t bghoffs = *(uint16_t *)(REG_ADDR_BG0HOFS + bgnum * 4);
                    uint16_t bgvoffs = *(uint16_t *)(REG_ADDR_BG0VOFS + bgnum * 4);

                    RenderBGScanline(bgnum, scanline.bgcnts[bgnum], bghoffs, bgvoffs, vcount, scanline.layers[bgnum], DISPLAY_WIDTH,
                                     (const uint16_t *)PLTT);
                }
            }
            break;
        case 2:
            // BG2 and BG3 are affine
            for (bgnum = 3; bgnum >= 2; bgnum--) {
                if (isbgEnabled(bgnum)) {
                    s32 refX = (bgnum == 2) ? bg2RefX : bg3RefX;
                    s32 refY = (bgnum == 2) ? bg2RefY : bg3RefY;
                    RenderRotScaleBGScanline(bgnum, scanline.bgcnts[bgnum], refX, refY, vcount, scanline.layers[bgnum]);
                }
            }
            break;
        default:
            printf("Video mode %u is unsupported.\n", mode);
            break;
    }

    bool windowsEnabled = false;
    u16 WIN0bottom, WIN0top, WIN0right, WIN0left;
    u16 WIN1bottom, WIN1top, WIN1right, WIN1left;
    bool WIN0enable, WIN1enable;
    WIN0enable = false;
    WIN1enable = false;

    // figure out if WIN0 masks on this scanline
    if (REG_DISPCNT & DISPCNT_WIN0_ON) {
        // acquire the window coordinates

        WIN0bottom = WIN_GET_HIGHER(REG_WIN0V); // y2;
        WIN0top = WIN_GET_LOWER(REG_WIN0V); // y1;
        WIN0right = WIN_GET_HIGHER(REG_WIN0H); // x2
        WIN0left = WIN_GET_LOWER(REG_WIN0H); // x1

        // printf("%d, %d, %d, %d\n", WIN0bottom, WIN0top, WIN0right, WIN0left);
        // figure out WIN Y wraparound and check bounds accordingly
        if (WIN0top > WIN0bottom) {
            if (vcount >= WIN0top || vcount < WIN0bottom)
                WIN0enable = true;
        } else {
            if (vcount >= WIN0top && vcount < WIN0bottom)
                WIN0enable = true;
        }

        windowsEnabled = true;
    }
    // figure out if WIN1 masks on this scanline
    if (REG_DISPCNT & DISPCNT_WIN1_ON) {
        WIN1bottom = WIN_GET_HIGHER(REG_WIN1V); // y2;
        WIN1top = WIN_GET_LOWER(REG_WIN1V); // y1;
        WIN1right = WIN_GET_HIGHER(REG_WIN1H); // x2
        WIN1left = WIN_GET_LOWER(REG_WIN1H); // x1

        if (WIN1top > WIN1bottom) {
            if (vcount >= WIN1top || vcount < WIN1bottom)
                WIN1enable = true;
        } else {
            if (vcount >= WIN1top && vcount < WIN1bottom)
                WIN1enable = true;
        }

        windowsEnabled = true;
    }
    // enable windows if OBJwin is enabled
    if (REG_DISPCNT & DISPCNT_OBJWIN_ON) {
        windowsEnabled = true;
    }

    // draw to pixel mask
    if (windowsEnabled) {
        for (xpos = 0; xpos < DISPLAY_WIDTH; xpos++) {
            // win0 checks
            if (WIN0enable && winCheckHorizontalBounds(WIN0left, WIN0right, xpos))
                scanline.winMask[xpos] = REG_WININ & 0x3F;
            // win1 checks
            else if (WIN1enable && winCheckHorizontalBounds(WIN1left, WIN1right, xpos))
                scanline.winMask[xpos] = (REG_WININ >> 8) & 0x3F;
            else
                scanline.winMask[xpos] = (REG_WINOUT & 0x3F) | WINMASK_WINOUT;
        }
        if (REG_DISPCNT & DISPCNT_OBJWIN_ON) {
            DrawOamSprites(&scanline, vcount, windowsEnabled, OAM_PASS_OBJWIN, DISPLAY_WIDTH, DISPLAY_HEIGHT, activeParallaxMask,
                           separateBg);
        }
    }

    if (!separateBg && (blendMode == 2 || blendMode == 3) && (REG_BLDCNT & BLDCNT_TGT1_BD)) {
        for (xpos = 0; xpos < DISPLAY_WIDTH; xpos++) {
            if (!windowsEnabled || (scanline.winMask[xpos] & WINMASK_CLR)) {
                pixels[xpos] = (blendMode == 2) ? alphaBrightnessIncrease(pixels[xpos]) : alphaBrightnessDecrease(pixels[xpos]);
            }
        }
    }

    if (REG_DISPCNT & DISPCNT_OBJ_ON)
        DrawOamSprites(&scanline, vcount, windowsEnabled, OAM_PASS_WORLD, DISPLAY_WIDTH, DISPLAY_HEIGHT, activeParallaxMask, separateBg);

    // iterate trough every priority in order
    for (prnum = 3; prnum >= 0; prnum--) {
        for (char prsub = scanline.prioritySortedBgsCount[prnum] - 1; prsub >= 0; prsub--) {
            char bgnum = scanline.prioritySortedBgs[prnum][prsub];
            if (separateBg && (activeParallaxMask & (1 << bgnum))) {
                continue;
            }
            // if background is enabled then draw it
            if (isbgEnabled(bgnum)) {
                uint16_t *src = scanline.layers[bgnum];
                // copy all pixels to framebuffer
                for (xpos = 0; xpos < DISPLAY_WIDTH; xpos++) {
                    uint16_t color = src[xpos];
                    bool winEffectEnable = true;

                    if (!getAlphaBit(color))
                        continue; // do nothing if alpha bit is not set

                    if (windowsEnabled) {
                        winEffectEnable = ((scanline.winMask[xpos] & WINMASK_CLR) >> 5);
                        // if bg is disabled inside the window then do not draw the pixel
                        if (!(scanline.winMask[xpos] & 1 << bgnum))
                            continue;
                    }

                    uint8_t bgAlpha = 255;
                    bool isAdditive = false;

                    // blending code
                    if (blendMode != 0 && REG_BLDCNT & (1 << bgnum) && winEffectEnable) {
                        uint16_t targetA = color;
                        uint16_t targetB = 0;

                        switch (blendMode) {
                            case 1: {
                                char isSpriteBlendingEnabled = REG_BLDCNT & BLDCNT_TGT2_OBJ ? 1 : 0;
                                int hit = AlphaBlendWorldSelectTargetB(&scanline, &targetB, prnum, prsub + 1, xpos, isSpriteBlendingEnabled,
                                                                       activeParallaxMask, separateBg);
                                if (hit == 1) {
                                    color = alphaBlendColor(targetA, targetB);
                                } else if (hit == 0 && separateBg) {
                                    bool bgMaskedByWin = windowsEnabled && ((scanline.winMask[xpos] & activeParallaxMask) == 0);
                                    if (bgMaskedByWin) {
                                        if (REG_BLDCNT & BLDCNT_TGT2_BD) {
                                            color = alphaBlendColor(targetA, *(uint16_t *)PLTT);
                                        }
                                    } else if (IsParallaxBgOrBackdropTargetB(activeParallaxMask)) {
                                        unsigned int eva, evb;
                                        ReadBldAlphaClamped(REG_BLDALPHA, &eva, &evb);
                                        if (evb == 0) {
                                            color = alphaBlendColor(targetA, 0);
                                        } else if (eva + evb <= 16) {
                                            uint8_t a = (uint8_t)((eva * 255u + 8u) / 16u);
                                            if (a == 0) {
                                                bgAlpha = 0;
                                            } else {
                                                bgAlpha = a;
                                            }
                                        } else {
                                            isAdditive = true;
                                        }
                                    }
                                }
                            } break;
                            case 2:
                                color = alphaBrightnessIncrease(targetA);
                                break;
                            case 3:
                                color = alphaBrightnessDecrease(targetA);
                                break;
                        }
                    }
                    // write the pixel to scanline buffer output
                    if (separateBg) {
                        if (bgAlpha == 0) {
                            continue;
                        }
                        worldRowRgba[xpos] = Bgr555ToAbgr8888(color, bgAlpha);
                        if (isAdditive) {
                            additiveRow[xpos] = color | 0x8000u;
                            *outHasAdditive = true;
                        } else {
                            additiveRow[xpos] = 0;
                        }
                    } else {
                        pixels[xpos] = color;
                    }
                }
            }
        }
        // draw sprites on current priority
        uint16_t *src = scanline.spriteLayers[prnum];
        for (xpos = 0; xpos < DISPLAY_WIDTH; xpos++) {
            if (getAlphaBit(src[xpos])) {
                // check if sprite pixel draws inside window
                if (windowsEnabled && !(scanline.winMask[xpos] & WINMASK_OBJ))
                    continue;
                // draw the pixel
                uint32_t own = scanline.spriteRgbaAny ? scanline.spriteRgba[prnum][xpos] : 0;
                if (separateBg) {
                    uint8_t sa = scanline.spriteAlpha[prnum][xpos];
                    if (own != 0) {
                        /* 8 bits a channel and soft edges, over what lies below */
                        if (sa != 0 && sa != 255) {
                            own = (own & 0x00FFFFFFu) | ((((own >> 24) * sa + 127) / 255) << 24);
                        }
                        worldRowRgba[xpos] = RgbaOverAbgr(own, worldRowRgba[xpos]);
                        additiveRow[xpos] = 0;
                    } else if (sa == 0) {
                        worldRowRgba[xpos] = Bgr555ToAbgr8888(src[xpos], 255);
                        additiveRow[xpos] = 0;
                    } else if (sa == 255) {
                        worldRowRgba[xpos] = Bgr555ToAbgr8888(src[xpos], 255);
                        additiveRow[xpos] = src[xpos] | 0x8000u;
                        *outHasAdditive = true;
                    } else {
                        worldRowRgba[xpos] = Bgr555ToAbgr8888(src[xpos], sa);
                        additiveRow[xpos] = 0;
                    }
                } else {
                    if (own != 0) {
                        trueRow[xpos] = RgbaOverAbgr(own, Bgr555ToAbgr8888(pixels[xpos], 255));
                        trueRow15[xpos] = src[xpos] & 0x7FFF;
                        trueRowAny = true;
                    } else if (trueRowAny) {
                        trueRow[xpos] = 0;
                    }
                    pixels[xpos] = src[xpos];
                }
            }
        }
    }

    if (!separateBg) {
        if (trueRowAny) {
            /* a layer drawn over the sprite later takes the pixel back */
            for (xpos = 0; xpos < DISPLAY_WIDTH; xpos++) {
                if (trueRow[xpos] != 0 && (pixels[xpos] & 0x7FFF) != trueRow15[xpos]) {
                    trueRow[xpos] = 0;
                }
            }
            sWorldTrueAny = true;
        }
    }

    if (separateBg && windowsEnabled) {
        unsigned int evy = REG_BLDY & 0x1Fu;
        if (evy > 16)
            evy = 16;
        uint8_t fadeAlpha = (uint8_t)((evy * 255u + 8u) / 16u);
        for (xpos = 0; xpos < DISPLAY_WIDTH; xpos++) {
            if (worldRowRgba[xpos] != 0)
                continue;
            if ((scanline.winMask[xpos] & activeParallaxMask) == 0) {
                uint16_t bd = *(uint16_t *)PLTT;
                if ((blendMode == 2 || blendMode == 3) && (REG_BLDCNT & BLDCNT_TGT1_BD) && (scanline.winMask[xpos] & WINMASK_CLR)) {
                    bd = (blendMode == 2) ? alphaBrightnessIncrease(bd) : alphaBrightnessDecrease(bd);
                }
                worldRowRgba[xpos] = Bgr555ToAbgr8888(bd, 255);
            } else if ((blendMode == 2 || blendMode == 3) && fadeAlpha > 0 && (scanline.winMask[xpos] & WINMASK_CLR)
                       && (REG_BLDCNT & (activeParallaxMask | BLDCNT_TGT1_BD))) {
                uint16_t fadeColor = (blendMode == 2) ? 0x7FFFu : 0x0000u;
                worldRowRgba[xpos] = Bgr555ToAbgr8888(fadeColor, fadeAlpha);
            }
        }
    }
}
