/* Software renderer: affine backgrounds, blending and windows. Included by src/platform/sdl/sdl2.c. */

static void RenderRotScaleBGScanline(int bgNum, uint16_t control, s32 currentX, s32 currentY, int lineNum, uint16_t *line)
{
    vBgCnt *bgcnt = (vBgCnt *)&control;
    unsigned int charBaseBlock = bgcnt->charBaseBlock;
    unsigned int screenBaseBlock = bgcnt->screenBaseBlock;
    unsigned int mapWidth = 1 << (4 + (bgcnt->screenSize)); // number of tiles

    uint8_t *bgtiles = (uint8_t *)(VRAM + charBaseBlock * 0x4000);
    uint8_t *bgmap = (uint8_t *)(VRAM + screenBaseBlock * 0x800);
    uint16_t *pal = (uint16_t *)PLTT;

    if (control & BGCNT_MOSAIC)
        lineNum = applyBGVerticalMosaicEffect(lineNum);

    s16 pa = getBgPA(bgNum);
    s16 pb = getBgPB(bgNum);
    s16 pc = getBgPC(bgNum);
    s16 pd = getBgPD(bgNum);

    int sizeX = 128;
    int sizeY = 128;

    switch (bgcnt->screenSize) {
        case 0:
            break;
        case 1:
            sizeX = sizeY = 256;
            break;
        case 2:
            sizeX = sizeY = 512;
            break;
        case 3:
            sizeX = sizeY = 1024;
            break;
    }

    int maskX = sizeX - 1;
    int maskY = sizeY - 1;

    int yshift = ((control >> 14) & 3) + 4;

    /*int dx = pa & 0x7FFF;
    if (pa & 0x8000)
        dx |= 0xFFFF8000;
    int dmx = pb & 0x7FFF;
    if (pb & 0x8000)
        dmx |= 0xFFFF8000;
    int dy = pc & 0x7FFF;
    if (pc & 0x8000)
        dy |= 0xFFFF8000;
    int dmy = pd & 0x7FFF;
    if (pd & 0x8000)
        dmy |= 0xFFFF8000;*/

    int realX = currentX;
    int realY = currentY;
    if (control & BGCNT_MOSAIC) {
        int deltaY = applyBGVerticalMosaicEffect(lineNum) - lineNum;
        realX += (s32)pb * deltaY;
        realY += (s32)pd * deltaY;
    }

    if (bgcnt->areaOverflowMode) {
        for (int x = 0; x < DISPLAY_WIDTH; x++) {
            int xxx = (realX >> 8) & maskX;
            int yyy = (realY >> 8) & maskY;

            int tile = bgmap[(xxx >> 3) + ((yyy >> 3) << yshift)];

            int tileX = xxx & 7;
            int tileY = yyy & 7;

            uint8_t pixel = bgtiles[(tile << 6) + (tileY << 3) + tileX];

            if (pixel != 0) {
                line[x] = pal[pixel] | 0x8000;
            }

            realX += pa;
            realY += pc;
        }
    } else {
        for (int x = 0; x < DISPLAY_WIDTH; x++) {
            int xxx = (realX >> 8);
            int yyy = (realY >> 8);

            if (xxx < 0 || yyy < 0 || xxx >= sizeX || yyy >= sizeY) {
                // line[x] = 0x80000000;
            } else {
                int tile = bgmap[(xxx >> 3) + ((yyy >> 3) << yshift)];

                int tileX = xxx & 7;
                int tileY = yyy & 7;

                uint8_t pixel = bgtiles[(tile << 6) + (tileY << 3) + tileX];

                if (pixel != 0) {
                    line[x] = pal[pixel] | 0x8000;
                }
            }
            realX += pa;
            realY += pc;
        }
    }
    // the only way i could figure out how to get accurate mosaic on affine bgs
    // luckily i dont think pokemon emerald uses mosaic on affine bgs
    if (control & BGCNT_MOSAIC && mosaicBGEffectX > 0) {
        for (int x = 0; x < DISPLAY_WIDTH; x++) {
            uint16_t color = line[applyBGHorizontalMosaicEffect(x)];
            line[x] = color;
        }
    }
}

const u8 spriteSizes[][2] = {
    { 8, 16 },
    { 8, 32 },
    { 16, 32 },
    { 32, 64 },
};

#define getAlphaBit(x)     ((x >> 15) & 1)
#define getRedChannel(x)   ((x >> 0) & 0x1F)
#define getGreenChannel(x) ((x >> 5) & 0x1F)
#define getBlueChannel(x)  ((x >> 10) & 0x1F)
#define isbgEnabled(x)     ((REG_DISPCNT >> 8) & 0xF) & (1 << x)

static void ReadBldAlphaClamped(uint16_t bldAlpha, unsigned int *outEva, unsigned int *outEvb)
{
    unsigned int eva = bldAlpha & 0x1Fu;
    unsigned int evb = (bldAlpha >> 8) & 0x1Fu;
    if (eva > 16)
        eva = 16;
    if (evb > 16)
        evb = 16;
    *outEva = eva;
    *outEvb = evb;
}

static uint16_t alphaBlendColorWithAlpha(uint16_t targetA, uint16_t targetB, uint16_t bldAlpha)
{
    unsigned int eva, evb;
    ReadBldAlphaClamped(bldAlpha, &eva, &evb);
    // shift right by 4 = division by 16
    unsigned int r = ((getRedChannel(targetA) * eva) + (getRedChannel(targetB) * evb)) >> 4;
    unsigned int g = ((getGreenChannel(targetA) * eva) + (getGreenChannel(targetB) * evb)) >> 4;
    unsigned int b = ((getBlueChannel(targetA) * eva) + (getBlueChannel(targetB) * evb)) >> 4;

    if (r > 31)
        r = 31;
    if (g > 31)
        g = 31;
    if (b > 31)
        b = 31;

    return r | (g << 5) | (b << 10) | (1 << 15);
}

static uint16_t alphaBlendColor(uint16_t targetA, uint16_t targetB)
{
    return alphaBlendColorWithAlpha(targetA, targetB, REG_BLDALPHA);
}

static uint16_t alphaBrightnessIncrease(uint16_t targetA)
{
    unsigned int evy = (REG_BLDY & 0x1F);
    if (evy > 16)
        evy = 16;
    unsigned int r = getRedChannel(targetA) + (31 - getRedChannel(targetA)) * evy / 16;
    unsigned int g = getGreenChannel(targetA) + (31 - getGreenChannel(targetA)) * evy / 16;
    unsigned int b = getBlueChannel(targetA) + (31 - getBlueChannel(targetA)) * evy / 16;

    if (r > 31)
        r = 31;
    if (g > 31)
        g = 31;
    if (b > 31)
        b = 31;

    return r | (g << 5) | (b << 10) | (1 << 15);
}

static uint16_t alphaBrightnessDecrease(uint16_t targetA)
{
    unsigned int evy = (REG_BLDY & 0x1F);
    if (evy > 16)
        evy = 16;
    unsigned int r = getRedChannel(targetA) - getRedChannel(targetA) * evy / 16;
    unsigned int g = getGreenChannel(targetA) - getGreenChannel(targetA) * evy / 16;
    unsigned int b = getBlueChannel(targetA) - getBlueChannel(targetA) * evy / 16;

    if (r > 31)
        r = 31;
    if (g > 31)
        g = 31;
    if (b > 31)
        b = 31;

    return r | (g << 5) | (b << 10) | (1 << 15);
}

static bool IsParallaxBgOrBackdropTargetB(u8 activeParallaxMask)
{
    return (REG_BLDCNT & (((uint16_t)activeParallaxMask << 8) | BLDCNT_TGT2_BD)) != 0;
}

static int AlphaBlendWorldSelectTargetB(struct scanlineData *scanline, uint16_t *colorOutput, char prnum, char prsub, int pixelpos,
                                        bool spriteBlendEnabled, u8 activeParallaxMask, bool separateBg)
{
    for (unsigned int blndprnum = prnum; blndprnum <= 3; blndprnum++) {
        if (spriteBlendEnabled == true && getAlphaBit(scanline->spriteLayers[blndprnum][pixelpos]) == 1) {
            *colorOutput = scanline->spriteLayers[blndprnum][pixelpos];
            return 1;
        }

        for (unsigned int blndprsub = prsub; blndprsub < scanline->prioritySortedBgsCount[blndprnum]; blndprsub++) {
            char currLayer = scanline->prioritySortedBgs[blndprnum][blndprsub];
            if (separateBg && (activeParallaxMask & (1 << currLayer)))
                continue;
            if (getAlphaBit(scanline->layers[currLayer][pixelpos]) == 1 && (REG_BLDCNT & (1 << (8 + currLayer))) && isbgEnabled(currLayer)) {
                *colorOutput = scanline->layers[currLayer][pixelpos];
                return 1;
            }
            if (getAlphaBit(scanline->layers[currLayer][pixelpos]) == 1 && isbgEnabled(currLayer) && (separateBg || prnum != blndprnum)) {
                return -1;
            }
        }
        prsub = 0;
    }
    if (!separateBg) {
        if (REG_BLDCNT & BLDCNT_TGT2_BD) {
            *colorOutput = *(uint16_t *)PLTT;
            return 1;
        }
        return -1;
    }
    return 0;
}

#define WINMASK_BG0    (1 << 0)
#define WINMASK_BG1    (1 << 1)
#define WINMASK_BG2    (1 << 2)
#define WINMASK_BG3    (1 << 3)
#define WINMASK_OBJ    (1 << 4)
#define WINMASK_CLR    (1 << 5)
#define WINMASK_WINOUT (1 << 6)

// checks if window horizontal is in bounds and takes account WIN wraparound
static bool winCheckHorizontalBounds(u16 left, u16 right, u16 xpos)
{
    if (left > right)
        return (xpos >= left || xpos < right);
    else
        return (xpos >= left && xpos < right);
}

extern const u8 kSpriteOamShapeDims[12][2];

enum {
    OAM_PASS_WORLD = 0,
    OAM_PASS_OBJWIN = 1,
    OAM_PASS_HUD = 2,
};

/*
 * The colours one OAM entry draws with on this line: its picture's colour list (or the picture's
 * own colours), its look, the underwater colours below the water line and the colour-setting
 * filter. Kept per entry and recomputed when anything that decides them changes.
 */
