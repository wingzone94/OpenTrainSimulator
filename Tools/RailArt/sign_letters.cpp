// Build-time glyph rasterizer. FreeType and the font never ship in the game.
// Produces grayscale masks on stdout for the selected code points only.
#include <ft2build.h>
#include FT_FREETYPE_H
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

int main(int argc,char** argv) {
    if (argc<3)return 1;
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    FT_Library lib;
    FT_Face face;
    if (FT_Init_FreeType(&lib) || FT_New_Face(lib,argv[1],0,&face) || FT_Set_Pixel_Sizes(face,0,232))return 2;
    for(int j=2;j<argc;++j) {
        const auto code=std::strtoul(argv[j],nullptr,10);
        if(!FT_Get_Char_Index(face,code) || FT_Load_Char(face,code,FT_LOAD_RENDER|FT_LOAD_NO_HINTING)){
            std::fprintf(stderr,"Missing glyph %lu\n",code);
            return 3;
        }
        const FT_GlyphSlot g=face->glyph;
        const auto& b=g->bitmap;
        if (b.pixel_mode!=FT_PIXEL_MODE_GRAY)return 4;
        std::printf("%lu %d %d %d %d %d\n",code,b.width,b.rows,
                    g->bitmap_left,g->bitmap_top,int(g->advance.x));
        for(unsigned y=0;y<b.rows;++y)
            if(std::fwrite(b.buffer+int(y)*b.pitch,1,b.width,stdout)!=b.width)return 5;
    }
    FT_Done_Face(face); FT_Done_FreeType(lib);
    return 0;
}
