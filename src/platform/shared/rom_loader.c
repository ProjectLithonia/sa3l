#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "platform/shared/rom_loader.h"

#define SA3_HEADER_TITLE_OFFSET 0xA0
#define SA3_HEADER_TITLE_LEN    12
#define SA3_HEADER_CODE_OFFSET  0xAC
#define SA3_HEADER_CODE_LEN     4

static u8 *sRomData = NULL;
static size_t sRomSize = 0;

static const char *ResolveRomPath(int argc, char **argv, bool32 *outBadCliArg)
{
    int i;
    const char *envPath;

    *outBadCliArg = FALSE;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--rom") == 0) {
            if ((i + 1) >= argc || argv[i + 1][0] == '\0') {
                fprintf(stderr, "Error: '--rom' requires a non-empty file path.\n");
                *outBadCliArg = TRUE;
                return NULL;
            }
            return argv[i + 1];
        }
        if (strncmp(argv[i], "--rom=", 6) == 0) {
            if (argv[i][6] == '\0') {
                fprintf(stderr, "Error: '--rom=' requires a non-empty file path.\n");
                *outBadCliArg = TRUE;
                return NULL;
            }
            return argv[i] + 6;
        }
    }

    envPath = getenv("SA3_ROM_PATH");
    if (envPath != NULL && envPath[0] != '\0') {
        return envPath;
    }

    return "baserom_sa3.gba";
}

bool32 RomLoader_Init(int argc, char **argv)
{
    bool32 badCliArg = FALSE;
    const char *romPath;
    FILE *fp;
    long fileSizeLong;
    size_t bytesRead;
    u8 *buf;

    RomLoader_Shutdown();

    romPath = ResolveRomPath(argc, argv, &badCliArg);
    if (badCliArg) {
        return FALSE;
    }

    fp = fopen(romPath, "rb");
    if (fp == NULL) {
        fprintf(stderr,
                "Error: Could not open Sonic Advance 3 ROM at '%s' (%s).\n"
                "Please place a legally dumped Sonic Advance 3 (Europe) ROM matching sa3.sha1\n"
                "at 'baserom_sa3.gba' in the working directory, or pass '--rom <path>' /\n"
                "set 'SA3_ROM_PATH'.\n",
                romPath, strerror(errno));
        return FALSE;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fprintf(stderr, "Error: Failed to seek ROM file '%s'.\n", romPath);
        fclose(fp);
        return FALSE;
    }

    fileSizeLong = ftell(fp);
    if (fileSizeLong < 0 || fseek(fp, 0, SEEK_SET) != 0) {
        fprintf(stderr, "Error: Failed to determine size of ROM file '%s'.\n", romPath);
        fclose(fp);
        return FALSE;
    }

    if ((size_t)fileSizeLong != SA3_ROM_SIZE_BYTES) {
        fprintf(stderr,
                "Error: Invalid ROM size for '%s': expected %u bytes (16 MiB matching sa3.sha1), got %ld bytes.\n",
                romPath, (unsigned)SA3_ROM_SIZE_BYTES, fileSizeLong);
        fclose(fp);
        return FALSE;
    }

    buf = (u8 *)malloc(SA3_ROM_SIZE_BYTES);
    if (buf == NULL) {
        fprintf(stderr, "Error: Out of memory allocating %u bytes for ROM '%s'.\n",
                (unsigned)SA3_ROM_SIZE_BYTES, romPath);
        fclose(fp);
        return FALSE;
    }

    bytesRead = fread(buf, 1, SA3_ROM_SIZE_BYTES, fp);
    fclose(fp);
    if (bytesRead != SA3_ROM_SIZE_BYTES) {
        fprintf(stderr, "Error: Short read on ROM file '%s' (%zu of %u bytes read).\n",
                romPath, bytesRead, (unsigned)SA3_ROM_SIZE_BYTES);
        free(buf);
        return FALSE;
    }

    if (memcmp(buf + SA3_HEADER_TITLE_OFFSET, "CHARACTER_SONIC ADVANC", SA3_HEADER_TITLE_LEN) != 0
        || memcmp(buf + SA3_HEADER_CODE_OFFSET, "B3SP", SA3_HEADER_CODE_LEN) != 0) {
        fprintf(stderr,
                "Error: ROM header mismatch in '%s'.\n"
                "Expected GBA title 'CHARACTER_SONIC ADVANC' and game code 'B3SP' (Sonic Advance 3 Europe, sa3.sha1).\n",
                romPath);
        free(buf);
        return FALSE;
    }

    sRomData = buf;
    sRomSize = SA3_ROM_SIZE_BYTES;
    return TRUE;
}

void RomLoader_Shutdown(void)
{
    free(sRomData);
    sRomData = NULL;
    sRomSize = 0;
}

const u8 *RomLoader_GetData(void)
{
    return sRomData;
}

size_t RomLoader_GetSize(void)
{
    return sRomSize;
}

const void *RomLoader_OffsetToPtr(u32 gbaAddrOrOffset)
{
    u32 offset;

    if (sRomData == NULL) {
        return NULL;
    }

    if (gbaAddrOrOffset >= SA3_GBA_ROM_BASE) {
        offset = gbaAddrOrOffset - SA3_GBA_ROM_BASE;
    } else {
        offset = gbaAddrOrOffset;
    }

    if (offset >= sRomSize) {
        return NULL;
    }

    return sRomData + offset;
}
