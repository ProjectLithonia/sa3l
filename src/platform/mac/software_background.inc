/* Software renderer: the separate background frame. Included by src/platform/sdl/sdl2.c. */

static void DrawBackgroundFrame(u8 activeParallaxMask, const uint16_t *plttBeforeWater, const uint16_t *plttAfterWater,
                                int vcountWaterLine, const uint16_t initHofs[4], const uint16_t initVofs[4],
                                const BgHdmaSnapshot *bgHdma)
{
    uint16_t curHofs[4];
    uint16_t curVofs[4];
    uint16_t bgcnts[4];
    char prioSorted[4][4];
    char prioCount[4] = { 0 };
    const uint8_t *bgHdmaSrc = bgHdma->src;
    unsigned int blendMode = EffectiveBlendMode();
    bool deferWindowFade = (REG_DISPCNT & (DISPCNT_WIN0_ON | DISPCNT_WIN1_ON | DISPCNT_OBJWIN_ON)) != 0;

    memcpy(curHofs, initHofs, sizeof(curHofs));
    memcpy(curVofs, initVofs, sizeof(curVofs));

    sBgNativeMode = false;
    for (int b = 0; b < 4; b++) {
        bgcnts[b] = *(uint16_t *)(REG_ADDR_BG0CNT + b * 2);
        if (activeParallaxMask & (1 << b)) {
            int pr = bgcnts[b] & 3;
            prioSorted[pr][(int)prioCount[pr]] = (char)b;
            prioCount[pr]++;
            if (isbgEnabled(b)) {
                u8 sm = BG_SCALE_GBA_STRETCH;
                if (gBgLayerRuntimeOpts[b].hasScaleMode) {
                    sm = gBgLayerRuntimeOpts[b].scaleMode;
                } else if (gBgPictureLayers[b].pic != NULL) {
                    sm = gBgPictureLayers[b].pic->scaleMode;
                }
                if (sm == BG_SCALE_NATIVE) {
                    sBgNativeMode = true;
                }
            }
        }
    }

    int bgW = sBgNativeMode ? (int)DISPLAY_WIDTH : BG_NATIVE_WIDTH;
    int bgH = sBgNativeMode ? (int)DISPLAY_HEIGHT : BG_NATIVE_HEIGHT;
    if (bgW < 1)
        bgW = 1;
    if (bgW > MAX_DISPLAY_WIDTH)
        bgW = MAX_DISPLAY_WIDTH;
    if (bgH < 1)
        bgH = 1;
    if (bgH > MAX_DISPLAY_HEIGHT)
        bgH = MAX_DISPLAY_HEIGHT;
    sBgWidth = bgW;
    sBgHeight = bgH;

    int bgWaterY = (vcountWaterLine >= 0) ? (sBgNativeMode ? vcountWaterLine : VideoConfig_WorldYToBgY(vcountWaterLine)) : -1;

    for (int bgY = 0; bgY < bgH; bgY++) {
        const uint16_t *linePal = (bgWaterY >= 0 && bgY >= bgWaterY) ? plttAfterWater : plttBeforeWater;
        uint16_t *dstLine = &bgImage[bgY * bgW];
        uint16_t layers[4][MAX_DISPLAY_WIDTH];

        uint16_t bdColor = linePal[0];
        if (!deferWindowFade && (blendMode == 2 || blendMode == 3) && (REG_BLDCNT & BLDCNT_TGT1_BD)) {
            bdColor = (blendMode == 2) ? alphaBrightnessIncrease(bdColor) : alphaBrightnessDecrease(bdColor);
        }
        for (int x = 0; x < bgW; x++) {
            dstLine[x] = bdColor;
        }

        for (int b = 0; b < 4; b++) {
            if ((activeParallaxMask & (1 << b)) && isbgEnabled(b)) {
                memset(layers[b], 0, (size_t)bgW * sizeof(uint16_t));
                RenderBGScanline(b, bgcnts[b], curHofs[b], curVofs[b], bgY, layers[b], (unsigned int)bgW, linePal);
            }
        }

        for (int pr = 3; pr >= 0; pr--) {
            for (int prsub = prioCount[pr] - 1; prsub >= 0; prsub--) {
                int b = prioSorted[pr][prsub];
                if (!(isbgEnabled(b)))
                    continue;
                uint16_t *src = layers[b];
                for (int x = 0; x < bgW; x++) {
                    uint16_t color = src[x];
                    if (!getAlphaBit(color))
                        continue;
                    if (blendMode == 1 && (REG_BLDCNT & (1 << b))) {
                        uint16_t targetB = 0;
                        bool found = false;
                        for (int bpr = pr; bpr <= 3 && !found; bpr++) {
                            int startSub = (bpr == pr) ? (prsub + 1) : 0;
                            for (int bsub = startSub; bsub < prioCount[bpr]; bsub++) {
                                int lower = prioSorted[bpr][bsub];
                                if (getAlphaBit(layers[lower][x]) && isbgEnabled(lower)) {
                                    if (REG_BLDCNT & (1 << (8 + lower))) {
                                        targetB = layers[lower][x];
                                        found = true;
                                    }
                                    goto done_bg_target;
                                }
                            }
                        }
                        if (REG_BLDCNT & BLDCNT_TGT2_BD) {
                            targetB = linePal[0];
                            found = true;
                        }
                    done_bg_target:
                        if (found) {
                            color = alphaBlendColor(color, targetB);
                        }
                    } else if (!deferWindowFade && (blendMode == 2 || blendMode == 3) && (REG_BLDCNT & (1 << b))) {
                        color = (blendMode == 2) ? alphaBrightnessIncrease(color) : alphaBrightnessDecrease(color);
                    }
                    dstLine[x] = color;
                }
            }
        }

        if (bgHdma->active && bgY + 1 < bgH) {
            StepBgHdmaLine(bgHdma, &bgHdmaSrc, curHofs, curVofs);
        }
    }

    ModStageFx_OnDrawBg(bgImage, bgW, bgH);

    for (size_t i = 0; i < (size_t)bgW * (size_t)bgH; i++) {
        sBgRgba[i] = Bgr555ToAbgr8888(bgImage[i], 255);
    }
}
