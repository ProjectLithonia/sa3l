#ifndef INC_BG_TRIANGLES_H
#define INC_BG_TRIANGLES_H

typedef struct {
    u8 leftTopX;
    u8 leftTopY;
    u8 leftBottomX;
    u8 leftBottomY;
    u8 rightTopX;
    u8 rightTopY;
    u8 rightBottomX;
    u8 rightBottomY;
} HBlankFxTriangleEdges;

extern void HBlankFx_FillWindowBetweenEdges(u8 bg, HBlankFxTriangleEdges *param1);
extern void HBlankFx_FillWindowCircle(u8 bg, u8 topY, u8 bottomY, s16 centerX, s16 centerY, u16 radius);
extern void HBlankFx_RepeatBgRow(u8 param0, int_vcount minY, int_vcount maxY, u16 param3, u16 param4);
extern void HBlankFx_FillBgScroll(u8 bg, int_vcount minY, int_vcount maxY, u16 offsetEven, u16 offsetOdd);

#endif
