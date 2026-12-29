 #ifndef H_TEXTURE
#define H_TEXTURE

#include "core.h"
#include "format.h"

struct Texture : GAPI::Texture {

    #ifdef SPLIT_BY_TILE

        #if defined(_GAPI_SW)
            Tile8 *tiles;

            Texture(Tile8 *tiles, int tilesCount) : GAPI::Texture(256, 256, 1, OPT_PROXY) {
                this->tiles = tiles;
            }
        #elif defined(_GAPI_GU)
            Tile4 *tiles;
            CLUT  *cluts;
		// TODO: PSP depth ??
            Texture(Tile4 *tiles, int tilesCount, CLUT *cluts, int clutsCount) : GAPI::Texture(256, 256, 1, OPT_PROXY) {
                #ifdef EDRAM_TEX
                    this->tiles = (Tile4*)GAPI::allocEDRAM(tilesCount * sizeof(tiles[0]));
                    this->cluts =  (CLUT*)GAPI::allocEDRAM(clutsCount * sizeof(cluts[0]));
                    memcpy(this->cluts, cluts, clutsCount * sizeof(cluts[0]));
                    #ifdef TEX_SWIZZLE
                        for (int i = 0; i < tilesCount; i++)
                            swizzle((uint8*)&this->tiles[i], (uint8*)&tiles[i], width / 2, height);
                    #else
                        memcpy(this->tiles, tiles, tilesCount * sizeof(tiles[0]));
                    #endif
                #else
                    this->tiles = tiles;
                    this->cluts = cluts;
                #endif
            }
        #else
            Texture *tiles[32];

            struct Tile {
                uint32 width;
                uint32 height;
                uint32 *data;
            };

            Texture(Tile *tiles, int tilesCount) : GAPI::Texture(256, 256, 1, OPT_PROXY) {
                memset(this->tiles, 0, sizeof(this->tiles));

                ASSERT(tilesCount < COUNT(this->tiles));
                for (int i = 0; i < tilesCount; i++)
                    this->tiles[i] = new Texture(tiles[i].width, tiles[i].height, 1, FMT_RGBA, OPT_NEAREST, tiles[i].data);
            }
        #endif

        void bindTile(uint16 tile, uint16 clut) {
        #if defined(_GAPI_SW)
            bindTileIndices(tiles + tile);
        #elif defined(_GAPI_GU)
            bindTileCLUT(tiles + tile, cluts + clut);
        #else
            tiles[tile]->bind(0);
        #endif
        }
    #endif

#if defined(_DEBUG) && defined(_OS_WIN) && defined(_GAPI_GL)
    void dump(const char *fileName) {
        bind(0);
        int size = width *height * 4;
        char *data = new char[size];
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        Texture::SaveBMP(fileName, data, width, height);
        delete[] data;
    }
#endif

    Texture(int width, int height, int depth, TexFormat format, uint32 opt = 0, void *data = NULL) : GAPI::Texture(width, height, depth, opt) {
        #ifdef SPLIT_BY_TILE
            #if !defined(_GAPI_SW) && !defined(_GAPI_GU)
                memset(this->tiles, 0, sizeof(tiles));
            #endif
        #endif

        if (!Core::support.texNPOT) {
            this->width  = nextPow2(width);
            this->height = nextPow2(height);
        }

        bool filter   = (opt & OPT_NEAREST) == 0;
        bool mipmaps  = (opt & OPT_MIPMAPS) != 0;
        bool isVolume = (opt & OPT_VOLUME)  != 0;

        if (format == FMT_SHADOW && !Core::support.shadowSampler) {
            format = FMT_DEPTH;
        }

        if (format == FMT_DEPTH) {
            if (!Core::support.depthTexture)
                format = FMT_RGBA;
            filter = false;
        }

        if (format == FMT_RG_HALF) {
            if (Core::support.texHalf)
                filter = filter && Core::support.texHalfLinear;
            else
                format = FMT_RG_FLOAT;
        }

        if (format == FMT_RG_FLOAT) {
            if (Core::support.texFloat)
                filter = filter && Core::support.texFloatLinear;
            else
                format = FMT_RGBA;
        }

        this->fmt = format;
        if (filter)
            this->opt &= ~OPT_NEAREST;
        else
            this->opt |= OPT_NEAREST;

        if (isVolume && !Core::support.tex3D) {
            this->opt &= ~OPT_VOLUME;
        }

        if (this->opt & OPT_PROXY) {
            return;
        }

        init(data);

        if (mipmaps && width > Core::support.texMinSize && height > Core::support.texMinSize)
            generateMipMap();
    }

    virtual ~Texture() {
        #if !defined(_GAPI_SW) && !defined(_GAPI_GU)
            #ifdef SPLIT_BY_TILE
                for (int i = 0; i < COUNT(tiles); i++)
                    delete tiles[i];
            #endif
        #endif

        if (this->opt & OPT_PROXY) {
            return;
        }

        deinit();
    }

    struct Color24 {
        uint8 r, g, b;
    };

    struct Color32 {
        uint8 r, g, b, a;
    };

    static void SaveBMP(const char *name, const char *data32, int width, int height) {
        struct BITMAPFILEHEADER {
            uint32  bfSize;
            uint16  bfReserved1;
            uint16  bfReserved2;
            uint32  bfOffBits;
        } fhdr;

        struct BITMAPINFOHEADER{
            uint32 biSize;
            uint32 biWidth;
            uint32 biHeight;
            uint16 biPlanes;
            uint16 biBitCount;
            uint32 biCompression;
            uint32 biSizeImage;
            uint32 biXPelsPerMeter;
            uint32 biYPelsPerMeter;
            uint32 biClrUsed;
            uint32 biClrImportant;
        } ihdr;

        memset(&fhdr, 0, sizeof(fhdr));
        memset(&ihdr, 0, sizeof(ihdr));

        ihdr.biSize      = sizeof(ihdr);
        ihdr.biWidth     = width;
        ihdr.biHeight    = height;
        ihdr.biPlanes    = 1;
        ihdr.biBitCount  = 32;
        ihdr.biSizeImage = width * height * 4;

        fhdr.bfOffBits   = 2 + sizeof(fhdr) + ihdr.biSize;
        fhdr.bfSize      = fhdr.bfOffBits + ihdr.biSizeImage;

        Color32 *data = new Color32[width * height];

        Color32 *dst = data;
        Color32 *src = (Color32*)data32 + width * (height - 1);
        for (int j = 0; j < height; j++) {
            for (int i = 0; i < width; i++) {
                dst->r = src->b;
                dst->g = src->g;
                dst->b = src->r;
                dst->a = src->a;
                dst++;
                src++;
            }
            src -= width * 2;
        }

        char buf[256];
        strcpy(buf, name);
        strcat(buf, ".bmp");

        FILE *f = fopen(buf, "wb");
        if (f) {
            uint16 type = 'B' + ('M' << 8);
            fwrite(&type, sizeof(type), 1, f);
            fwrite(&fhdr, sizeof(fhdr), 1, f);
            fwrite(&ihdr, sizeof(ihdr), 1, f);
            fwrite(data, ihdr.biSizeImage, 1, f);
            LOG("save %s\n", buf);
            fclose(f);
        } else
            ASSERT(false);

        delete[] data;
    }

    static uint8* LoadPCX(Stream &stream, uint32 &width, uint32 &height) {
        struct PCX {
            uint8  magic;
            uint8  version;
            uint8  compression;
            uint8  bpp;
            uint16 rect[4];
            uint16 width;
            uint16 height;
            uint8  other[48 + 64];
        } pcx;

        stream.raw(&pcx, sizeof(PCX));

        ASSERT(pcx.bpp == 8);
        ASSERT(pcx.compression == 1);

        int i = 0;
        int size = pcx.width * pcx.height;

        uint8 *indices = new uint8[pcx.width * pcx.height];

        while (i < size) {
            uint8 n;
            stream.read(n);
            if ((n & 0xC0) == 0xC0) {
                uint8 count = n & 0x3F;
                stream.read(n);
                memset(&indices[i], n, count);
                i += count;
            } else
                indices[i++] = n;
        }

        uint8 flag;
        stream.read(flag);
        ASSERT(flag == 0x0C);

        Color24 palette[256];
        stream.raw(palette, sizeof(palette));

        Color32 *data = new Color32[pcx.width * pcx.height];
        Color32 *dst = data;
        uint8   *src = indices;

        for (int y = 0; y < pcx.height; y++)
            for (int x = 0; x < pcx.width; x++) {
                Color24 &c = palette[*src++];
                dst->r = c.r;
                dst->g = c.g;
                dst->b = c.b;
                dst->a = 255;
                dst++;
            }
        delete[] indices;

        width  = pcx.width;
        height = pcx.height;
        return (uint8*)data;
    }

    static uint8* LoadBMP(Stream &stream, uint32 &width, uint32 &height) {
        int32  offset, size;
        uint16 bpp;
        stream.seek(10);
        stream.read(offset);
        stream.seek(4);
        stream.read(width);
        stream.read(height);
        stream.seek(2);
        stream.read(bpp);
        stream.seek(8);
        stream.seek(offset - stream.pos);

        size = width * height * bpp >> 3;
        uint8 *data = new uint8[size];
        stream.raw(data, size);

        uint8 *data32 = new uint8[width * height * 4];
        Color32 *dst = (Color32*)data32;

        switch (bpp) {
            case 1  : { // monochrome (alpha)
                for (uint32 y = 0; y < height; y++) {
                    uint8 *src = data + (height - y - 1) * (width / 8);
                    for (uint32 x = 0; x < width / 8; x++) {
                        for (int i = 7; i >= 0; i--) {
                            dst->r = dst->g = dst->b = 255;
                            dst->a = (*src & (1 << i)) != 0 ? 255 : 0;
                            dst++;
                        }
                        src++;
                    }
                }
                break;
            }
            case 24 : { // true color
                for (uint32 y = 0; y < height; y++) {
                    Color24 *src = (Color24*)data + (height - y - 1) * width;
                    for (uint32 x = 0; x < width; x++) {
                        dst->r = src->b;
                        dst->g = src->g;
                        dst->b = src->r;
                        dst->a = 255;
                        src++;
                        dst++;
                    }
                }
                break;
            }
            default : ASSERT(false);
        }
        delete[] data;

        return data32;
    }

#ifdef USE_INFLATE
    static int pngPaeth(int a, int b, int c) {
        int p = a + b - c;
        int pa = abs(p - a);
        int pb = abs(p - b);
        int pc = abs(p - c);
        if (pa <= pb && pa <= pc)
            return a;
        if (pb <= pc)
            return b;
        return c;
    }

    static void pngFilter(int id, int BPP, int BPL, const uint8 *src, uint8 *dst, const uint8 *prev) {
        enum { NONE, SUB, UP, AVRG, PAETH };

        switch (id) {
            case NONE : 
                memcpy(dst, src, BPL); 
                break;
            case SUB  : 
                memcpy(dst, src, BPP);
                for (int i = BPP; i < BPL; i++)
                    dst[i] = src[i] + dst[i - BPP];
                break;
            case UP :
                for (int i = 0; i < BPL; i++)
                    dst[i] = src[i] + prev[i];
                break;
            case AVRG :
                for (int i = 0; i < BPP; i++)
                    dst[i] = src[i] + (prev[i] >> 1);
                for (int i = BPP; i < BPL; i++)
                    dst[i] = src[i] + ((dst[i - BPP] + prev[i]) >> 1);
                break;
            case PAETH :
                for (int i = 0; i < BPP; i++)
                    dst[i] = src[i] + pngPaeth(0, prev[i], 0);
                for (int i = BPP; i < BPL; i++)
                    dst[i] = src[i] + pngPaeth(dst[i - BPP], prev[i], prev[i - BPP]);
                break;
        };
    }

    static uint8* LoadPNG(Stream &stream, uint32 &width, uint32 &height) {
        stream.seek(8);

        uint8 bits, colorType, interlace;
        int BPP = 0, BPL = 0;

        uint8 palette[256 * 3];
        uint8 trans[256];

        uint8 *cdata = NULL;
        int offset = 0;

    // read chunks
        while (stream.pos < stream.size) {
            uint32 chunkSize, chunkName;
            chunkSize = swap32(stream.read(chunkSize));
            stream.read(chunkName);
            if (chunkName == FOURCC("IHDR")) { // Image Header
                width  = swap32(stream.read(width));
                height = swap32(stream.read(height));
                stream.read(bits);
                stream.read(colorType);
                stream.seek(2);
                stream.read(interlace);

                ASSERT(interlace == 0);
                ASSERT(bits <= 8);

                int components;
                switch (colorType) {
                    case 2  : components = 3; break;
                    case 4  : components = 2; break;
                    case 6  : components = 4; break;
                    default : components = 1;
                }

                BPP = (bits + 7) / 8 * components;
                BPL = (width * bits + 7) / 8 * components;

                cdata = new uint8[stream.size];
                memset(trans, 0xFF, sizeof(trans));
            } else if (chunkName == FOURCC("PLTE")) { // Palette
                stream.raw(palette, chunkSize);
            } else if (chunkName == FOURCC("tRNS")) { // Transparency info
                stream.raw(trans, chunkSize);
            } else if (chunkName == FOURCC("IDAT")) { // Compressed image data part
                ASSERT(cdata);
                stream.raw(cdata + offset, chunkSize);
                offset += chunkSize;
            } else if (chunkName == FOURCC("IEND")) {
                break;
            } else
                stream.seek(chunkSize);
            stream.seek(4); // skip chunk CRC
        }

        ASSERT(cdata);

        uint8 *buffer = new uint8[(BPL + 1) * height];

        uint32 cbytes;
        tinf_uncompress(buffer, &cbytes, cdata + 2, 0);
        delete[] cdata;

        ASSERT(cbytes > 0);

    // apply line filters to image
        uint8 *data = new uint8[BPL * height];

        uint8 *prev = new uint8[BPL];
        memset(prev, 0, BPL);
        for (uint32 i = 0; i < height; i++) {
            pngFilter(buffer[(BPL + 1) * i], BPP, BPL, &buffer[(BPL + 1) * i + 1], &data[BPL * i], prev);
            if (i == 0)
                delete[] prev;
            prev = &data[BPL * i];
        }
        delete[] buffer;


    // convert to 32-bit image
        uint8 *data32 = new uint8[width * height * 4];

        uint8 *src = data;
        uint8 *dst = data32;
        uint8 *end = data32 + width * height * 4;

        switch (colorType) {
            case 0 : // grayscale
                while (dst < end) {
                    dst[0] =
                    dst[1] =
                    dst[2] = src[0];
                    dst[3] = trans[0];
                    dst += 4;
                    src++;
                }
                break;
            case 2 : // RGB
                while (dst < end) {
                    dst[0] = src[0];
                    dst[1] = src[1];
                    dst[2] = src[2];
                    dst[3] = trans[0];
                    dst += 4;
                    src += 3;
                }
                break;
            case 3 : // indexed color with alpha
                for (uint32 j = 0, palWord = 0; j < height; j++) {
                    for (uint32 i = 0, curBit = 8; i < width; i++) {
                        if (curBit > 7) {
                            curBit -= 8;
                            palWord = *src++;
                            if (i < width - 1)
                                palWord |= *src << 8;
                        }
                        uint16 palIdx = (palWord >> (8 - bits - curBit)) & ~(0xFFFF << bits);
                        curBit += bits;

                        dst[0] = palette[palIdx * 3 + 0];
                        dst[1] = palette[palIdx * 3 + 1];
                        dst[2] = palette[palIdx * 3 + 2];
                        dst[3] = trans[palIdx];
                        dst += 4;
                    }
                }
                break;
            case 4 : // grayscale with alpha
                while (dst < end) {
                    dst[0] =
                    dst[1] =
                    dst[2] = src[0];
                    dst[3] = src[1];
                    dst += 4;
                    src += 2;
                }
                break;
            case 6 : // RGBA
                memcpy(dst, src, width * height * 4);
                break;
        }
        delete[] data;

        return data32;
    }
#endif

    static void rncGetOffset(BitStream &bs, uint16 &offset) {
        offset = 0;
        if (bs.readBitBE()) {
            offset = bs.readBitBE();

            if (bs.readBitBE()) {
                offset = ((offset << 1) | bs.readBitBE()) | 4;

                if (!bs.readBitBE())
                    offset = (offset << 1) | bs.readBitBE();
            } else if (!offset)
                offset = bs.readBitBE() + 2;
        }
        offset = ((offset << 8) | bs.readByte()) + 1;
    }

    static uint8* LoadRNC(Stream &stream, uint32 &width, uint32 &height) { // https://github.com/lab313ru/rnc_propack_source
        uint32 magic, size, csize;
        stream.read(magic);

        if (magic == FOURCC("RNC\002")) {
            size  = swap32(stream.read(size));
            csize = swap32(stream.read(csize));
            stream.seek(6);
        } else {
            stream.seek(-4);
            size  = 512 * 256 * 2;
            csize = stream.size;
        }

        uint8 *data  = new uint8[size];
        uint8 *cdata = new uint8[csize];

        stream.raw(cdata, csize);

        BitStream bs(cdata, csize);
        uint8 *dst = data;
        uint8 *end = data + size;

        uint32 length = 0;
        uint16 offset = 0;

        bs.readBE(2);
        while (bs.data < bs.end && dst < end) {
            if (!bs.readBitBE()) {
                *dst++ = bs.readByte();
            } else {
                if (bs.readBitBE()) {
                    if (bs.readBitBE()) {
                        if (bs.readBitBE()) {
                            length = bs.readByte() + 8;
                            if (length == 8) {
                                bs.readBitBE();
                                continue;
                            }
                        } else
                            length = 3;

                        rncGetOffset(bs, offset);
                    } else {
                        length = 2;
                        offset = bs.readByte() + 1;
                    }

                    while (length--) {
                        *dst = dst[-offset];
                        dst++;
                    }
                } else {
                    length = bs.readBitBE() + 4;
                    if (bs.readBitBE())
                        length = ((length - 1) << 1) + bs.readBitBE();

                    if (length != 9) {
                        rncGetOffset(bs, offset);

                        while (length--) {
                            *dst = dst[-offset];
                            dst++;
                        }
                    } else {
                        length = (bs.readBE(4) << 2) + 12;
                        while (length--)
                            *dst++ = bs.readByte();
                    }
                }
            }
        }
        delete[] cdata;

        height = 256;
        width  = uint32(dst - data) / height / 2;

        uint32 *data32 = new uint32[width * height];
        {
            uint32 *dst = data32;
            uint16 *src = (uint16*)data;
            uint16 *end = src + width * height;

            while (src < end) {
                uint16 c = *src++;
                *dst++ = ((c & 0x001F) << 3) | ((c & 0x03E0) << 6) | (((c & 0x7C00) << 9)) | 0xFF000000;
            }
        }
        
        delete[] data;

        return (uint8*)data32;
    }

    static uint8* LoadBIN(Stream &stream, uint32 &width, uint32 &height) {
        if (strstr(stream.name, "224.") || stream.size == 157696) {
            height = 224;
        } else {
            height = 256;
        }
        width = stream.size / height / 2;

        uint8 *data = new uint8[stream.size];
        stream.raw(data, stream.size);

        uint32 *data32 = new uint32[width * height];
        uint32 *dst = data32;
        uint16 *src = (uint16*)data;
        uint16 *end = src + width * height;

        while (src < end) {
            uint16 c = swap16(*src++);
            *dst++ = ((c & 0x001F) << 3) | ((c & 0x03E0) << 6) | (((c & 0x7C00) << 9)) | 0xFF000000;
        }

        delete[] data;

        return (uint8*)data32;
    }

    static uint8* LoadDATA(Stream &stream, uint32 &width, uint32 &height) {
        uint32 magic;
        stream.read(magic);
        stream.seek(-4);

        #ifdef USE_INFLATE
            if (magic == 0x474E5089)
                return LoadPNG(stream, width, height);
        #endif

        if (stream.name && strstr(stream.name, ".RAW"))
            return LoadRNC(stream, width, height);

        if (stream.name && strstr(stream.name, ".BIN"))
            return LoadBIN(stream, width, height);

        if ((magic & 0xFFFF) == 0x4D42)
            return LoadBMP(stream, width, height);

        return LoadPCX(stream, width, height);
    }


    static Texture* Load(Stream &stream, bool border = true) {
        uint32 width, height;
        uint8 *data = LoadDATA(stream, width, height);

    // convert to POT size if NPOT isn't supported
        uint32 dw = Core::support.texNPOT ? width  : nextPow2(width);
        uint32 dh = Core::support.texNPOT ? height : nextPow2(height);
        if (dw != width || dh != height) {
            uint32 *dataPOT = new uint32[dw * dh];
            uint32 *dst = (uint32*)dataPOT;
            uint32 *src = (uint32*)data;

            for (uint32 j = 0; j < dh; j++)
                for (uint32 i = 0; i < dw; i++)
                    *dst++ = (i < width && j < height) ? *src++ : 0xFF000000;

            delete[] data;
            data = (uint8*)dataPOT;
        }

        if (border) {
            for (uint32 y = 0; y < height; y++)
                ((uint32*)data)[y * dw] = ((uint32*)data)[y * dw + dw - 1] = 0xFF000000;
        }

        Texture *tex = new Texture(dw, dh, 1, FMT_RGBA, 0, data);
        tex->origWidth  = width;
        tex->origHeight = height;

        delete[] data;

        return tex;
    }
};


struct Atlas {

    struct Tile {
        uint16          id;
        TR::TextureInfo *tex;
        short4          uv;
    } *tiles;

    typedef void (Callback)(Atlas *atlas, int id, int tileX, int tileY, int atalsWidth, int atlasHeight, Tile &tile, void *userData, void *data);

    struct Node {
        Node   *child[2];
        short4 rect;
        int    tileIndex;

        Node() : rect(0, 0, 0, 0), tileIndex(-1) {
            child[0] = child[1] = NULL;
        }

        void init(short l, short t, short r, short b) {
            rect      = short4(l, t, r, b);
            tileIndex = -1;
            child[0]  = child[1] = NULL;
        }

        Node* insert(Atlas *atlas, const short4 &tile, int tileIndex) {
            ASSERT(tile.x != 0x7FFF);

            if (child[0] != NULL && child[1] != NULL) {
                Node *node = child[0]->insert(atlas, tile, tileIndex);
                if (node != NULL) return node;
                return child[1]->insert(atlas, tile, tileIndex);
            } else {
                if (this->tileIndex != -1)
                    return NULL;

                int16 w  = rect.z - rect.x;
                int16 h  = rect.w - rect.y;
                int16 tx = ((tile.z - tile.x) + atlas->border.x + atlas->border.z) * atlas->scale;
                int16 ty = ((tile.w - tile.y) + atlas->border.y + atlas->border.w) * atlas->scale;

                if (w < tx || h < ty)
                    return NULL;

                if (w == tx && h == ty) {
                    this->tileIndex = tileIndex;
                    return this;
                }

                int16 dx = w - tx;
                int16 dy = h - ty;

                if (dx > dy) {
                    child[0] = atlas->allocNode(rect.x, rect.y, rect.x + tx, rect.w);
                    child[1] = atlas->allocNode(rect.x + tx, rect.y, rect.z, rect.w);
                } else {
                    child[0] = atlas->allocNode(rect.x, rect.y, rect.z, rect.y + ty);
                    child[1] = atlas->allocNode(rect.x, rect.y + ty, rect.z, rect.w);
                }

                return child[0]->insert(atlas, tile, tileIndex);
            }
        }
    } *root;

    Node    *nodePool;
    int      nodePoolCount;
    int      nodePoolCap;
    int     *hashTable;
    int      hashMask;

    Node* allocNode(short l, short t, short r, short b) {
        ASSERT(nodePoolCount < nodePoolCap);
        Node *n = &nodePool[nodePoolCount++];
        n->init(l, t, r, b);
        return n;
    }

    static inline uint32 hashTile(const short4 &uv, const TR::TextureInfo *tex) {
        uint32 h = uint32(uint16(uv.x)) | (uint32(uint16(uv.y)) << 16);
        h ^= (uint32(uint16(uv.z)) | (uint32(uint16(uv.w)) << 16)) * 2654435761u;
        h ^= (uint32(tex->tile) | (uint32(tex->clut) << 16) ^ (uint32(tex->type) << 28)) * 2246822519u;
        h ^= h >> 16;
        return h;
    }

    int      tilesCount;
    int      size;
    int      width, height;
    short4   border;
    int      scale;     // the texels of an upscaled texture pack for a texel of the original, its borders too
    int      maxSize;   // the largest texture the GPU takes, 0 for any
    bool     makeNormals;   // a normal map of the atlas too, of the thin dark lines of its texels as grooves
    Texture  *normals;
    void     *userData;
    Callback *callback;

    Atlas(int maxTiles, short4 border, void *userData, Callback *callback, int scale = 1) : root(NULL), nodePool(NULL), nodePoolCount(0), nodePoolCap(maxTiles * 4 + 16), hashTable(NULL), hashMask(0), tilesCount(0), size(0), border(border), scale(scale), maxSize(0), makeNormals(false), normals(NULL), userData(userData), callback(callback) {
        tiles = new Tile[maxTiles];
        nodePool = new Node[nodePoolCap];
        int hashSize = nextPow2(max(16, maxTiles * 2));
        hashMask  = hashSize - 1;
        hashTable = new int[hashSize];
        memset(hashTable, 0xFF, sizeof(int) * hashSize);
    }

    ~Atlas() {
        delete[] nodePool;
        delete[] hashTable;
        delete[] tiles;
    }

    void add(uint16 id, short4 uv, TR::TextureInfo *tex) {
        uint32 slot = hashTile(uv, tex) & hashMask;
        while (hashTable[slot] != -1) {
            int i = hashTable[slot];
            if (tiles[i].uv == uv && tiles[i].tex->type == tex->type && tiles[i].tex->tile == tex->tile && tiles[i].tex->clut == tex->clut) {
                uv.x = 0x7FFF;
                uv.y = tiles[i].id;
                uv.z = uv.w = 0;
                break;
            }
            slot = (slot + 1) & hashMask;
        }

        tiles[tilesCount].id  = id;
        tiles[tilesCount].tex = tex;
        tiles[tilesCount].uv  = uv;
        if (uv.x != 0x7FFF) {
            hashTable[slot] = tilesCount;
            size += (uv.z - uv.x + border.x + border.z) * (uv.w - uv.y + border.y + border.w) * scale * scale;
        }
        tilesCount++;
    }

    bool insertAll(int *indices, int count) {
        for (int i = 0; i < count; i++) {
            int idx = indices[i];
            if (!root->insert(this, tiles[idx].uv, idx))
                return false;
        }
        return true;
    }

    // places the tiles, false for an atlas larger than the GPU takes
    bool layout() {
        width  = max(1, nextPow2(int(sqrtf(float(size)))));
        height = max(1, (width * width / 2 > size) ? (width / 2) : width);

    // stable O(N) descending counting sort by tile width (unique tiles only)
        int maxW = 0;
        int uniqueCount = 0;
        for (int i = 0; i < tilesCount; i++) {
            if (tiles[i].uv.x == 0x7FFF) continue;
            int w = max(0, int(tiles[i].uv.z - tiles[i].uv.x));
            if (w > maxW) maxW = w;
            uniqueCount++;
        }

        int *indices = new int[max(1, uniqueCount)];
        if (uniqueCount > 0) {
            int *counts = new int[maxW + 1];
            memset(counts, 0, sizeof(int) * (maxW + 1));
            for (int i = 0; i < tilesCount; i++) {
                if (tiles[i].uv.x == 0x7FFF) continue;
                int w = max(0, int(tiles[i].uv.z - tiles[i].uv.x));
                counts[w]++;
            }
            // descending prefix offsets
            int offset = 0;
            for (int w = maxW; w >= 0; w--) {
                int c = counts[w];
                counts[w] = offset;
                offset += c;
            }
            for (int i = 0; i < tilesCount; i++) {
                if (tiles[i].uv.x == 0x7FFF) continue;
                int w = max(0, int(tiles[i].uv.z - tiles[i].uv.x));
                indices[counts[w]++] = i;
            }
            delete[] counts;
        }

    // pack using arena node pool (zero per-node heap alloc/free)
        while (1) {
            nodePoolCount = 0;
            root = allocNode(0, 0, width - 1, height - 1);

            if (insertAll(indices, uniqueCount))
                break;

            if (width < height)
                width  *= 2;
            else
                height *= 2;
        }

        delete[] indices;

        return !maxSize || (width <= maxSize && height <= maxSize);
    }

    Texture* pack(uint32 opt) {
        if (!root)
            layout();

        int t0 = Core::getTime();
        AtlasColor *data = new AtlasColor[width * height];
        memset(data, 0, width * height * sizeof(data[0]));
        fill(root, data);
        fillInstances();
        int t1 = Core::getTime();

        Texture *atlas = new Texture(width, height, 1, ATLAS_FORMAT, opt, data);
        int t2 = Core::getTime();

        //Texture::SaveBMP("atlas", (char*)data, width, height);

        if (makeNormals)
            normals = makeNormalMap(data, opt);
        LOG("load:   atlas %dx%d: fill %d ms, upload %d ms, normal map %d ms\n", width, height, t1 - t0, t2 - t1, Core::getTime() - t2);

        delete[] data;
        return atlas;
    };

    // the largest (or the smallest) of the texels up to r away, a square window
    static void spread(uint8 *data, uint8 *tmp, int W, int H, int r, bool largest) {
        parallelFor(H, [&](int y) {
            const uint8 *src = data + y * W;
            uint8 *dst = tmp + y * W;
            memcpy(dst, src, W);
            for (int i = 1; i <= min(r, W - 1); i++) {
                if (largest) {
                    for (int x = 0; x < W - i; x++) dst[x] = max(dst[x], src[x + i]);
                    for (int x = i; x < W; x++)     dst[x] = max(dst[x], src[x - i]);
                } else {
                    for (int x = 0; x < W - i; x++) dst[x] = min(dst[x], src[x + i]);
                    for (int x = i; x < W; x++)     dst[x] = min(dst[x], src[x - i]);
                }
            }
        });
        parallelFor(H, [&](int y) {
            uint8 *dst = data + y * W;
            memcpy(dst, tmp + y * W, W);
            for (int i = max(0, y - r); i <= min(H - 1, y + r); i++) {
                const uint8 *src = tmp + i * W;
                if (largest)
                    for (int x = 0; x < W; x++) dst[x] = max(dst[x], src[x]);
                else
                    for (int x = 0; x < W; x++) dst[x] = min(dst[x], src[x]);
            }
        });
    }

    // the heights of a surface out of its light and dark: only the thin dark lines (joints, cracks) sink in. The dark as
    // a height of its own would carve the outlines and the dark areas of a painting into the wall
    static void makeHeights(uint8 *h, int W, int H, int scale) {
        // r twice and the smoothing stay inside the border of 4 texels around a texture in the atlas
        int r = scale > 2 ? scale * 3 / 2 : scale;
        int b = scale / 2;
        const float LIMIT = 40.0f; // no line gets deeper than that

        uint8 *c   = new uint8[W * H];
        uint8 *tmp = new uint8[W * H];
        memcpy(c, h, W * H);
        spread(c, tmp, W, H, r, true);  // without the dark lines narrower than 2r
        spread(c, tmp, W, H, r, false);

        uint8 depth[256];
        for (int i = 0; i < 256; i++)
            depth[i] = uint8(255.0f - i / (1.0f + i / LIMIT) + 0.5f);

        parallelFor(H, [&](int y) {
            for (int i = y * W; i < (y + 1) * W; i++)
                c[i] = depth[max(0, int(c[i]) - int(h[i]))];
        });

        // smoothed over about a texel of the original
        int n = 2 * b + 1;
        parallelFor(H, [&](int y) {
            const uint8 *src = c + y * W;
            for (int x = 0; x < W; x++) {
                int sum = b;
                for (int i = -b; i <= b; i++) sum += src[clamp(x + i, 0, W - 1)];
                tmp[y * W + x] = uint8(sum / n);
            }
        });
        parallelFor(H, [&](int y) {
            for (int x = 0; x < W; x++) {
                int sum = b;
                for (int i = -b; i <= b; i++) sum += tmp[clamp(y + i, 0, H - 1) * W + x];
                h[y * W + x] = uint8(sum / n);
            }
        });

        delete[] tmp;
        delete[] c;
    }

    // the normals of the slopes of the heights of the textures (makeHeights); the borders around the textures in the atlas
    // go on with their edges, the slopes of one texture don't take the next one in
    Texture* makeNormalMap(const AtlasColor *data, uint32 opt) {
    #ifdef USE_ATLAS_RGBA16
        return NULL;
    #else
        int W = width, H = height;
        uint8 *t = new uint8[W * H];
        parallelFor(H, [&](int y) {
            const AtlasColor *src = data + y * W;
            uint8 *dst = t + y * W;
            for (int x = 0; x < W; x++) {
                const AtlasColor &c = src[x];
                dst[x] = uint8((int(c.r) * 77 + int(c.g) * 150 + int(c.b) * 29) >> 8);
            }
        });

        uint8 *h = new uint8[W * H];
        parallelFor(H, [&](int y) { // smoothed, the noise of the texels makes no bumps (a row on its own)
            const uint8 *r0 = t + max(y - 1, 0) * W;
            const uint8 *r1 = t + y * W;
            const uint8 *r2 = t + min(y + 1, H - 1) * W;
            uint8 *dst = h + y * W;
            if (W > 2) {
                dst[0] = uint8((r0[0] + r0[0] + r0[1] + r1[0] + r1[0] + r1[1] + r2[0] + r2[0] + r2[1] + 4) / 9);
                for (int x = 1; x < W - 1; x++) {
                    int sum = r0[x - 1] + r0[x] + r0[x + 1]
                            + r1[x - 1] + r1[x] + r1[x + 1]
                            + r2[x - 1] + r2[x] + r2[x + 1];
                    dst[x] = uint8((sum + 4) / 9);
                }
                int lx = W - 1;
                dst[lx] = uint8((r0[lx - 1] + r0[lx] + r0[lx] + r1[lx - 1] + r1[lx] + r1[lx] + r2[lx - 1] + r2[lx] + r2[lx] + 4) / 9);
            } else {
                for (int x = 0; x < W; x++) {
                    int x0 = max(x - 1, 0), x1 = min(x + 1, W - 1);
                    int sum = r0[x0] + r0[x] + r0[x1] + r1[x0] + r1[x] + r1[x1] + r2[x0] + r2[x] + r2[x1];
                    dst[x] = uint8((sum + 4) / 9);
                }
            }
        });
        delete[] t;

        makeHeights(h, W, H, scale);

        // the slopes of the texels of the original, a texture pack has scale texels for one
        float k = (0.5f * scale) / 255.0f;

        AtlasColor *n = new AtlasColor[W * H];
        parallelFor(H, [&](int y) {
            const uint8 *r0 = h + max(y - 1, 0) * W;
            const uint8 *r1 = h + y * W;
            const uint8 *r2 = h + min(y + 1, H - 1) * W;
            AtlasColor *dst = n + y * W;
            for (int x = 0; x < W; x++) {
                int x0 = (x > 0) ? (x - 1) : 0;
                int x1 = (x + 1 < W) ? (x + 1) : (W - 1);
                float dx = float((int(r0[x1]) + 2 * int(r1[x1]) + int(r2[x1])) - (int(r0[x0]) + 2 * int(r1[x0]) + int(r2[x0])));
                float dy = float((int(r2[x0]) + 2 * int(r2[x])  + int(r2[x1])) - (int(r0[x0]) + 2 * int(r0[x])  + int(r0[x1])));
                vec3 v = vec3(-dx * k, -dy * k, 1.0f).normal();
                AtlasColor &c = dst[x];
                c.r = uint8(clamp(int(v.x * 127.5f + 128.0f), 0, 255));
                c.g = uint8(clamp(int(v.y * 127.5f + 128.0f), 0, 255));
                c.b = uint8(clamp(int(v.z * 127.5f + 128.0f), 0, 255));
                c.a = 255;
            }
        });
        delete[] h;

        parallelFor(nodePoolCount, [&](int i) {
            if (nodePool[i].tileIndex != -1)
                darkColor(nodePool[i].rect, data, n);
        });

        Texture *tex = new Texture(width, height, 1, ATLAS_FORMAT, opt, n);
        delete[] n;
        return tex;
    #endif
    }

    // the color of the dark quarter of a texture (r is its place with the border), for the stains on it: its red and green parts of the whole go in
    // blue and alpha of the normals (compose.glsl gets z back from x and y)
    void darkColor(const short4 &r, const AtlasColor *data, AtlasColor *n) const {
        int hist[256], count = 0;
        memset(hist, 0, sizeof(hist));

        #define LUM(c) ((int(c.r) * 77 + int(c.g) * 150 + int(c.b) * 29) >> 8)

        for (int y = r.y; y < r.w; y++)
            for (int x = r.x; x < r.z; x++) {
                const AtlasColor &c = data[y * width + x];
                if (c.a < 128) continue;
                hist[LUM(c)]++;
                count++;
            }

        int limit = 0;
        for (int sum = hist[0]; limit < 255 && sum < count / 4; sum += hist[limit])
            limit++;

        float cr = 0.001f, cg = 0.001f, cb = 0.001f; // gray for a black texture
        for (int y = r.y; y < r.w; y++)
            for (int x = r.x; x < r.z; x++) {
                const AtlasColor &c = data[y * width + x];
                if (c.a < 128 || LUM(c) > limit) continue;
                cr += c.r;
                cg += c.g;
                cb += c.b;
            }

        #undef LUM

        float k = 255.0f / (cr + cg + cb);
        uint8 dr = uint8(cr * k + 0.5f);
        uint8 dg = uint8(cg * k + 0.5f);

        for (int y = r.y; y < r.w; y++)
            for (int x = r.x; x < r.z; x++) {
                AtlasColor &c = n[y * width + x];
                c.b = dr;
                c.a = dg;
            }
    }

    void fill(Node *node, void *data) {
        if (!node) return;

        if (node->tileIndex == -1) {
            fill(node->child[0], data);
            fill(node->child[1], data);
        } else
            callback(this, tiles[node->tileIndex].id, node->rect.x, node->rect.y, width, height, tiles[node->tileIndex], userData, data);
    }

    void fillInstances() {
        for (int i = 0; i < tilesCount; i++)
            if (tiles[i].uv.x == 0x7FFF)
                callback(this, tiles[i].id, tiles[i].uv.y, 0, width, height, tiles[i], userData, NULL);
    }
};

#endif
