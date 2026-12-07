#include "wl_def.h"

int ChunksInFile;
int PMSpriteStart;
int PMSoundStart;

bool PMSoundInfoPagePadded = false;

// holds the whole VSWAP
uint32_t *PMPageData;
size_t PMPageDataSize;

// ChunksInFile+1 pointers to page starts.
// The last pointer points one byte after the last page.
uint8_t **PMPages;

void PM_Startup()
{
    char *const fname = DataFilePath("vswap.", extension);

    FILE *file = fopen(fname,"rb");
    if(!file)
        CA_CannotOpen(fname);
    free(fname);

    word header[3];
    if (fread(header, sizeof(word), 3, file) != 3)
    {
        fclose(file);
        return;
    }
    ChunksInFile  = SDL_SwapLE16(header[0]);
    PMSpriteStart = SDL_SwapLE16(header[1]);
    PMSoundStart  = SDL_SwapLE16(header[2]);

    uint32_t* pageOffsets = (uint32_t *) malloc((ChunksInFile + 1) * sizeof(int32_t));
    CHECKMALLOCRESULT(pageOffsets);
    if (!fread(pageOffsets, sizeof(uint32_t), ChunksInFile, file))
    {
        free(pageOffsets);
        fclose(file);
        return;
    }

    word *pageLengths = (word *) malloc(ChunksInFile * sizeof(word));
    CHECKMALLOCRESULT(pageLengths);
    if (!fread(pageLengths, sizeof(word), ChunksInFile, file))
    {
        free(pageLengths);
        free(pageOffsets);
        fclose(file);
        return;
    }

    LE32_Array(pageOffsets, ChunksInFile);
    LE16_Array(pageLengths, ChunksInFile);

    fseek(file, 0, SEEK_END);
    long fileSize = ftell(file);
    size_t pageDataSize = fileSize - pageOffsets[0];
    if(pageDataSize > (size_t) -1)
        Quit("The page file \"vswap.%s\" is too large!", extension);

    pageOffsets[ChunksInFile] = fileSize;

    uint32_t dataStart = pageOffsets[0];
    int i;

    // Check that all pageOffsets are valid
    for(i = 0; i < ChunksInFile; i++)
    {
        if(!pageOffsets[i]) continue;   // sparse page
        if(pageOffsets[i] < dataStart || pageOffsets[i] >= (size_t) fileSize)
            Quit("Illegal page offset for page %i: %u (filesize: %u)",
                    i, pageOffsets[i], fileSize);
    }

    // Calculate total amount of padding needed for sprites and sound info page
    int alignPadding = 0;
    for(i = PMSpriteStart; i < PMSoundStart; i++)
    {
        if(!pageOffsets[i]) continue;   // sparse page
        uint32_t offs = pageOffsets[i] - dataStart + alignPadding;
        if(offs & 1)
            alignPadding++;
    }

    if((pageOffsets[ChunksInFile - 1] - dataStart + alignPadding) & 1)
        alignPadding++;

    PMPageDataSize = (size_t) pageDataSize + alignPadding;
    PMPageData = (uint32_t *) malloc(PMPageDataSize);
    CHECKMALLOCRESULT(PMPageData);

    PMPages = (uint8_t **) malloc((ChunksInFile + 1) * sizeof(uint8_t *));
    CHECKMALLOCRESULT(PMPages);

    // Load pages and initialize PMPages pointers
    uint8_t *ptr = (uint8_t *) PMPageData;
    for(i = 0; i < ChunksInFile; i++)
    {
        if((i >= PMSpriteStart && i < PMSoundStart) || i == ChunksInFile - 1)
        {
            size_t offs = ptr - (uint8_t *) PMPageData;

            // pad with zeros to make it 2-byte aligned
            if(offs & 1)
            {
                *ptr++ = 0;
                if(i == ChunksInFile - 1) PMSoundInfoPagePadded = true;
            }
        }

        PMPages[i] = ptr;

        if(!pageOffsets[i])
            continue;               // sparse page

        // Use specified page length, when next page is sparse page.
        // Otherwise, calculate size from the offset difference between this and the next page.
        uint32_t size;
        if(!pageOffsets[i + 1]) size = pageLengths[i];
        else size = pageOffsets[i + 1] - pageOffsets[i];

        fseek(file, pageOffsets[i], SEEK_SET);
        if (!fread(ptr, 1, size, file))
        {
            free(pageLengths);
            free(pageOffsets);
            fclose(file);
            return;
        }
        // sprite header: leftpix, rightpix, dataofs[] (the post data is read bytewise)
        if(i >= PMSpriteStart && i < PMSoundStart && size >= 4)
        {
            word *shape = (word *) (void *) ptr;
            LE16_Array(shape, 2);
            const int columns = shape[1] - shape[0] + 1;
            if(columns > 0 && columns <= 64 && size >= 4u + columns * 2u)
                LE16_Array(shape + 2, columns);
        }
        ptr += size;
    }

    // last page points after page buffer
    PMPages[ChunksInFile] = ptr;

    free(pageLengths);
    free(pageOffsets);
    fclose(file);
}

void PM_Shutdown()
{
    free(PMPages);
    free(PMPageData);
}
