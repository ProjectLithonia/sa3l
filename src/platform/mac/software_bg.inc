/* Software renderer: tile and picture background scanlines. Included by src/platform/sdl/sdl2.c. */

static void RenderPictureBGScanline(int bgNum, uint16_t control, uint16_t hoffs, uint16_t voffs, int lineNum, uint16_t *line,
                                    unsigned int viewWidth, const uint16_t *pal, const BgPicture *pic, u8 frameIdx)
{
    const u8 *frame = (frameIdx < pic->frameCount) ? pic->frames[frameIdx] : pic->frames[0];
    if (frame == NULL || pic->width == 0 || pic->height == 0) {
        return;
    }

    unsigned int mapWidth = bgMapSizes[control >> 14][0];
    unsigned int mapHeight = bgMapSizes[control >> 14][1];
    unsigned int mapPixelWidth = mapWidth * TILE_WIDTH;
    unsigned int mapPixelHeight = mapHeight * TILE_WIDTH;
    bool isUiOverlay = (gInGameplayStage && (gUiOverlayBgMask & (1 << bgNum)) != 0);
    int uiOffX = 0;
    int uiOffY = 0;

    if (control & BGCNT_MOSAIC) {
        lineNum = applyBGVerticalMosaicEffect(lineNum);
    }

    if (isUiOverlay) {
        VideoConfig_GetUiOverlayOffset(&uiOffX, &uiOffY);
        int localY = lineNum - uiOffY;
        if (localY < 0 || localY >= BG_NATIVE_HEIGHT) {
            return;
        }
        lineNum = localY;
    }

    const BgPictureRuntimeOpts *rt = (bgNum >= 0 && bgNum < 4) ? &gBgLayerRuntimeOpts[bgNum] : NULL;
    bool wrapX = (rt != NULL && rt->hasWrapX) ? (rt->wrapX != 0) : (pic->noWrapX == 0);
    bool wrapY = (rt != NULL && rt->hasWrapY) ? (rt->wrapY != 0) : (pic->noWrapY == 0);
    bool clampLeftX = (rt != NULL && rt->clampLeftX);
    u16 cfgWrapW = (rt != NULL && rt->hasWrapWidth) ? rt->wrapWidth : pic->wrapWidth;
    u16 cfgWrapH = (rt != NULL && rt->hasWrapHeight) ? rt->wrapHeight : pic->wrapHeight;
    bool hasCustomScrollX = (rt != NULL && rt->hasScrollX);
    bool hasCustomScrollY = (rt != NULL && rt->hasScrollY);
    f32 scrollScaleX = (rt != NULL && rt->hasScrollScaleX) ? rt->scrollScaleX : (pic->hasScrollScale ? pic->scrollScaleX : 1.0f);
    f32 scrollScaleY = (rt != NULL && rt->hasScrollScaleY) ? rt->scrollScaleY : (pic->hasScrollScale ? pic->scrollScaleY : 1.0f);

    bool hasCrop = (rt != NULL && rt->hasCrop);

    /* Exact vanilla GBA fast path when using vanilla defaults (keeps TOUR 217/217 bit-exact). */
    if (wrapX && wrapY && !clampLeftX && !hasCrop && cfgWrapW == 0 && cfgWrapH == 0 && pic->width <= mapPixelWidth && pic->height <= mapPixelHeight
        && !hasCustomScrollX && !hasCustomScrollY && scrollScaleX == 1.0f && scrollScaleY == 1.0f) {
        hoffs &= 0x1FF;
        voffs &= 0x1FF;

        unsigned int yy = ((unsigned int)lineNum + voffs) & (mapPixelHeight - 1);
        if (yy >= pic->height) {
            return;
        }
        const u8 *row = frame + (size_t)yy * pic->width;

        for (unsigned int x = 0; x < viewWidth; x++) {
            unsigned int xx;

            if (isUiOverlay) {
                int localX = (int)x - uiOffX;
                if (localX < 0 || localX >= BG_NATIVE_WIDTH) {
                    continue;
                }
                if (control & BGCNT_MOSAIC) {
                    xx = applyBGHorizontalMosaicEffect((unsigned int)localX) + hoffs;
                } else {
                    xx = (unsigned int)localX + hoffs;
                }
            } else {
                if (control & BGCNT_MOSAIC) {
                    xx = applyBGHorizontalMosaicEffect(x) + hoffs;
                } else {
                    xx = x + hoffs;
                }
            }

            xx &= (mapPixelWidth - 1);
            if (xx < pic->width) {
                u8 idx = row[xx];
                if (idx != 0) {
                    line[x] = pal[idx] | 0x8000;
                }
            }
        }
        return;
    }

    unsigned int wrapW = (cfgWrapW > 0) ? (unsigned int)cfgWrapW : ((pic->width <= mapPixelWidth) ? mapPixelWidth : (unsigned int)pic->width);
    unsigned int wrapH = (cfgWrapH > 0) ? (unsigned int)cfgWrapH : ((pic->height <= mapPixelHeight) ? mapPixelHeight : (unsigned int)pic->height);

    s64 sx;
    if (hasCustomScrollX) {
        sx = (s64)rt->scrollX;
    } else {
        u32 rawH = (wrapW > 512u) ? (u32)hoffs : (u32)(hoffs & 0x1FFu);
        if (scrollScaleX == 1.0f) {
            sx = (s64)rawH;
        } else {
            double scaled = (double)rawH * (double)scrollScaleX;
            sx = (s64)(scaled >= 0.0 ? (scaled + 0.5) : (scaled - 0.5));
        }
    }

    s64 sy;
    if (hasCustomScrollY) {
        sy = (s64)rt->scrollY;
    } else {
        u32 rawV = (wrapH > 512u) ? (u32)voffs : (u32)(voffs & 0x1FFu);
        if (scrollScaleY == 1.0f) {
            sy = (s64)rawV;
        } else {
            double scaled = (double)rawV * (double)scrollScaleY;
            sy = (s64)(scaled >= 0.0 ? (scaled + 0.5) : (scaled - 0.5));
        }
    }

    s64 srcY = (s64)lineNum + sy;
    if (BgLayerCropsY(rt, srcY)) {
        return;
    }
    unsigned int yy;
    if (!wrapY) {
        if (srcY < 0 || srcY >= (s64)pic->height) {
            return;
        }
        yy = (unsigned int)srcY;
    } else {
        s64 modY = srcY % (s64)wrapH;
        if (modY < 0) {
            modY += (s64)wrapH;
        }
        yy = (unsigned int)modY;
        if (yy >= pic->height) {
            return;
        }
    }

    const u8 *row = frame + (size_t)yy * pic->width;

    for (unsigned int x = 0; x < viewWidth; x++) {
        unsigned int baseX;
        if (isUiOverlay) {
            int localX = (int)x - uiOffX;
            if (localX < 0 || localX >= BG_NATIVE_WIDTH) {
                continue;
            }
            baseX = (control & BGCNT_MOSAIC) ? applyBGHorizontalMosaicEffect((unsigned int)localX) : (unsigned int)localX;
        } else {
            baseX = (control & BGCNT_MOSAIC) ? applyBGHorizontalMosaicEffect(x) : x;
        }

        s64 srcX = (s64)baseX + sx;
        if (BgLayerCropsX(rt, srcX)) {
            continue;
        }
        unsigned int xx;
        if (clampLeftX && srcX < 0) {
            xx = (unsigned int)((int)srcX & 7);
            if (xx >= pic->width) {
                continue;
            }
        } else if (!wrapX) {
            if (srcX < 0 || srcX >= (s64)pic->width) {
                continue;
            }
            xx = (unsigned int)srcX;
        } else {
            s64 modX = srcX % (s64)wrapW;
            if (modX < 0) {
                modX += (s64)wrapW;
            }
            xx = (unsigned int)modX;
            if (xx >= pic->width) {
                continue;
            }
        }

        u8 idx = row[xx];
        if (idx != 0) {
            line[x] = pal[idx] | 0x8000;
        }
    }
}

// NOTE: This is the corrected function.
static void RenderBGScanline(int bgNum, uint16_t control, uint16_t hoffs, uint16_t voffs, int lineNum, uint16_t *line,
                             unsigned int viewWidth, const uint16_t *pal)
{
    if (bgNum >= 0 && bgNum < 4 && gBgPictureLayers[bgNum].pic != NULL) {
        RenderPictureBGScanline(bgNum, control, hoffs, voffs, lineNum, line, viewWidth, pal, gBgPictureLayers[bgNum].pic,
                                gBgPictureLayers[bgNum].frameIdx);
        return;
    }
    unsigned int charBaseBlock = (control >> 2) & 3;
    unsigned int screenBaseBlock = (control & BGCNT_SCREENBASE_MASK) >> 8;
    unsigned int bitsPerPixel = ((control >> 7) & 1) ? 8 : 4;

    // Determine background dimensions from the control register
    unsigned int mapWidth = bgMapSizes[control >> 14][0]; // in tiles
    unsigned int mapHeight = bgMapSizes[control >> 14][1]; // in tiles
    unsigned int mapPixelWidth = mapWidth * TILE_WIDTH;
    unsigned int mapPixelHeight = mapHeight * TILE_WIDTH;

    uint8_t *bgtiles = (uint8_t *)BG_CHAR_ADDR(charBaseBlock);
    uint16_t *bgmap = (uint16_t *)BG_SCREEN_ADDR(screenBaseBlock);
    u16 *extMap = Platform_GetExtendedStageMapByScreenBase(screenBaseBlock);
    const u8 *extMapValid = (extMap != NULL) ? Platform_GetExtendedStageMapValidByScreenBase(screenBaseBlock) : NULL;
    bool isUiOverlay = (gInGameplayStage && extMap == NULL && (gUiOverlayBgMask & (1 << bgNum)) != 0);
    int uiOffX = 0;
    int uiOffY = 0;

    // Apply vertical mosaic effect to the entire scanline if enabled
    if (control & BGCNT_MOSAIC) {
        lineNum = applyBGVerticalMosaicEffect(lineNum);
    }

    if (isUiOverlay) {
        VideoConfig_GetUiOverlayOffset(&uiOffX, &uiOffY);
        int localY = lineNum - uiOffY;
        if (localY < 0 || localY >= BG_NATIVE_HEIGHT) {
            return;
        }
        lineNum = localY;
    }

    const BgPictureRuntimeOpts *tileRt = (extMap == NULL && !isUiOverlay && bgNum >= 0 && bgNum < 4) ? &gBgLayerRuntimeOpts[bgNum] : NULL;
    bool useTileRt = (tileRt != NULL
                      && ((tileRt->hasWrapX && !tileRt->wrapX) || (tileRt->hasWrapY && !tileRt->wrapY)
                          || tileRt->hasScrollX || tileRt->hasScrollY || tileRt->hasCrop));
    s32 tileSx = 0;
    s32 tileSy = 0;

    if (extMap != NULL) {
        bgmap = extMap;
        mapWidth = EXTENDED_BG_MAP_TILES_W;
        mapHeight = EXTENDED_BG_MAP_TILES_H;
        mapPixelWidth = mapWidth * TILE_WIDTH;
        mapPixelHeight = mapHeight * TILE_WIDTH;
        hoffs &= (mapPixelWidth - 1);
        voffs &= (mapPixelHeight - 1);
    } else if (useTileRt) {
        tileSx = tileRt->hasScrollX ? tileRt->scrollX : (s32)(hoffs & 0x1FF);
        tileSy = tileRt->hasScrollY ? tileRt->scrollY : (s32)(voffs & 0x1FF);
        s32 rawY = (s32)lineNum + tileSy;
        if (tileRt->hasWrapY && !tileRt->wrapY && (rawY < 0 || rawY >= (s32)mapPixelHeight)) {
            return;
        }
    } else {
        // GBA hardware masks scroll registers to 9 bits (0-511)
        hoffs &= 0x1FF;
        voffs &= 0x1FF;
    }

    for (unsigned int x = 0; x < viewWidth; x++) {
        unsigned int xx, yy;

        if (isUiOverlay) {
            int localX = (int)x - uiOffX;
            if (localX < 0 || localX >= BG_NATIVE_WIDTH) {
                continue;
            }
            if (control & BGCNT_MOSAIC) {
                xx = applyBGHorizontalMosaicEffect((unsigned int)localX) + hoffs;
            } else {
                xx = (unsigned int)localX + hoffs;
            }
            yy = lineNum + voffs;
            xx &= (mapPixelWidth - 1);
            yy &= (mapPixelHeight - 1);
        } else if (useTileRt) {
            unsigned int baseX = (control & BGCNT_MOSAIC) ? applyBGHorizontalMosaicEffect(x) : x;
            s32 rawX = (s32)baseX + tileSx;
            s32 rawY = (s32)lineNum + tileSy;
            if (tileRt->hasWrapX && !tileRt->wrapX && (rawX < 0 || rawX >= (s32)mapPixelWidth)) {
                continue;
            }
            if (BgLayerCropsX(tileRt, rawX) || BgLayerCropsY(tileRt, rawY)) {
                continue;
            }
            xx = (unsigned int)rawX & (mapPixelWidth - 1);
            yy = (unsigned int)rawY & (mapPixelHeight - 1);
        } else {
            // Calculate the source coordinate in the background map, applying scroll and mosaic
            if (control & BGCNT_MOSAIC) {
                xx = applyBGHorizontalMosaicEffect(x) + hoffs;
            } else {
                xx = x + hoffs;
            }
            yy = lineNum + voffs;
            // Wrap the coordinates based on the background's actual pixel dimensions.
            // This fixes issues with backgrounds that are not 256x256.
            xx &= (mapPixelWidth - 1);
            yy &= (mapPixelHeight - 1);
        }

        // Convert pixel coordinates to tile coordinates
        unsigned int mapX = xx / TILE_WIDTH;
        unsigned int mapY = yy / TILE_WIDTH;

        // Calculate the 1D index into the tilemap. This was the primary source of bugs,
        // as the original code used a hardcoded map width of 32 tiles.
        unsigned int mapIndex = mapY * mapWidth + mapX;

        if (extMapValid != NULL && !extMapValid[mapIndex]) {
            continue;
        }

        uint16_t entry = bgmap[mapIndex];
        unsigned int tileNum = entry & 0x3FF;
        unsigned int paletteNum = (entry >> 12) & 0xF;

        // Get the coordinate within the specific tile
        unsigned int tileX = xx % TILE_WIDTH;
        unsigned int tileY = yy % TILE_WIDTH;

        // Handle horizontal and vertical tile flipping
        if (entry & (1 << 10))
            tileX = (TILE_WIDTH - 1) - tileX; // H-flip
        if (entry & (1 << 11))
            tileY = (TILE_WIDTH - 1) - tileY; // V-flip

        // Calculate address of the pixel data and extract the color
        if (bitsPerPixel == 4) {
            uint32_t tileDataOffset = tileNum * TILE_SIZE_4BPP;
            uint32_t pixelByteOffset = (tileY * TILE_WIDTH + tileX) / 2;
            uint8_t pixelPair = bgtiles[tileDataOffset + pixelByteOffset];

            uint8_t pixel;
            if (tileX & 1) {
                pixel = pixelPair >> 4;
            } else {
                pixel = pixelPair & 0xF;
            }

            if (pixel != 0) {
                line[x] = pal[16 * paletteNum + pixel] | 0x8000;
            }
        } else { // 8 bits per pixel
            uint32_t tileDataOffset = tileNum * TILE_SIZE_8BPP;
            uint32_t pixelByteOffset = tileY * TILE_WIDTH + tileX;
            uint8_t pixel = bgtiles[tileDataOffset + pixelByteOffset];

            if (pixel != 0) {
                // For 8bpp tiles, the palette number in the tile entry is ignored.
                // The pixel value is a direct index into the 256-color palette.
                line[x] = pal[pixel] | 0x8000;
            }
        }
    }
}

static inline uint32_t getBgX(int bgNumber)
{
    if (bgNumber == 2) {
        return REG_BG2X;
    } else if (bgNumber == 3) {
        return REG_BG3X;
    }

    return 0;
}

static inline uint32_t getBgY(int bgNumber)
{
    if (bgNumber == 2) {
        return REG_BG2Y;
    } else if (bgNumber == 3) {
        return REG_BG3Y;
    }

    return 0;
}
