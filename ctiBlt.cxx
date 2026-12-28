#include <fstream>
#include <stdio.h>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_WINDOWS_UTF8
#define STBI_NO_LINEAR
#define STBI_ONLY_PNG
#include "ext/stb_image.h"

//
#include <iostream>
#include <string>

#define STBIW_WINDOWS_UTF8
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "ext/stb_image_write.h"

#define DEBUG_W 320
#define DEBUG_H 240

#define EXT fstr.length() - 4
#define MACRO_OVERUSE_AGAIN BGRx(0, 0, 0)
#define BGRx(B, G, R) ret[count] = B; ret[count+1] = G; ret[count+2] = R; count+=3;
#define RGBx(B, G, R) ret[count] = R; ret[count+1] = G; ret[count+2] = B; count+=3;

struct __attribute__ ((packed)) BltHeader {
    int32_t signature;    // CTIB     //
    int16_t version;      // lt       // unused
    uint8_t reserved;     // 0        
    int32_t size_w;       // width    // required
    int32_t size_h;       // height   // required
    uint8_t palette;      // colors   // must be between 0 and 24
  //int32_t packed_count  // comp     // amount of memory to allocate
};

struct BltByte {
    unsigned char f1 :3 ; // first 3bit color
    unsigned char f2 :3 ; // second 3bit color
    char       flags :2 ; // support (flags)
};


// vctx CTI file (or simply: blt-bitmap)

    // HEADER

//  63 74 69 62 6C 74   | 00 - 05 | 6 BYTES | signature
//  00                  | 06      |    BYTE | reserved, must be 0x00
//  .. .. .. ..         | 07 - 0A |   DWORD | image width
//  .. .. .. ..         | 0B - 0E |   DWORD | image height
//  ..                  | 0F      |    BYTE | color palette used in image (7-bit integer, last bit must be 0)

    // BODY (data)

// [0][1][1][1]   - pixels represented as 4bit struc
//  
// first 3 bits is color, last bit is filling mode
// if last bit is 1, next 4 bits will be viewed as 4bit amount of pixels with same color
// if not, next 4 bits will be viewed as another color/pixel

//  [.][.][.][0][.][.][.][0]  ...    -> this will be 2 pixels with 2 diffrient colors
//  [.][.][.][1][x][x][x][x]  ...    -> this will be x pixels with one color

char* bytesToBlt(unsigned char*, BltHeader*, int*, int);
char* bltToBytes(char*, int*, int*, int, bool);

// flag settings

bool ist_inv = false;
bool ist_true = true;
bool ist_ffp = false;

void __gen(int i, char* argv[]) {

    std::string fstr(argv[i]);

    if(fstr == "-h") {
        printf("Converts .png to CTI .blt files / CTI .blt to .png files  ~  ");
        printf("Usage: %s <flags..> <files..>\n", argv[0]);
        printf("-h To display this message\n-r To reverse the image\n-f To add ff prefix to the output's name\n");
        printf("-i To invert the channels ( RGB <-> BGR )\n-o To specify output's name\n-c to specify CTI color pallette\n");
        return;
    }

    if(fstr == "-r") {if(ist_true){ist_true= false;} else ist_true= true;return;}
    if(fstr == "-f") {if(ist_ffp) {ist_ffp = false;} else ist_ffp = true;return;}
    if(fstr == "-i") {if(ist_inv) {ist_inv = false;} else ist_inv = true;return;}

    if(fstr == "-c") {

        return; // not implemented yet
    }

    if(fstr == "-o") {
      
        return; // not implemented yet
    }

    if(fstr[0] == '-') {std::cerr<<"ERR: Invalid flag!" << std::endl;return;}
    if(fstr.length() <= 3){std::cerr<<"ERR: Invalid file name!" << std::endl;return;}
    std::string tmpstr = fstr.substr(EXT);

    if(tmpstr == ".png") {

        stbi_set_flip_vertically_on_load(ist_true);

        int png_w, png_h, png_c, output_siz;
        unsigned char* img = stbi_load(fstr.data(), &png_w, &png_h, &png_c, 3);
        if(img == nullptr) {std::cerr<<"ERR: Couldnt open given file!" << std::endl;return;}

        if(!((png_w & 1) == 0)) {std::cout << "ERR: Width of given image must be multiple of 2!" << std::endl;return;}
        if(!((png_h & 1) == 0)) {std::cout << "ERR: Height of given image must be multiple of 2!" << std::endl;return;}

        BltHeader header = { .signature = 1651078243, .version = 29804, .size_w = png_w, .size_h = png_h };
        char* output = bytesToBlt(img, &header, &output_siz, (png_w * png_h) * png_c);

        std::ofstream file(ist_ffp?(fstr.insert(EXT, ".blt").erase(EXT).insert(0, "ff_")):(fstr.insert(EXT, ".blt").erase(EXT)), std::ios::binary);
        file.write((char*)(&header), sizeof(header)); file.flush();
        file.write(output, output_siz);
        file.close();

        std::cout << "Successfully generated Blt file! (" << fstr << " - " << output_siz << " bytes)" << std::endl;
    }
    else if(tmpstr == ".blt") {

        stbi_flip_vertically_on_write(ist_true);

            std::ifstream getloc; getloc.open(fstr, std::ios::binary);
            if(!getloc.is_open()){std::cerr<<"ERR: Couldnt open given file!" << std::endl;return;}
            getloc.seekg(0, std::ios::end); int temploc = getloc.tellg(); getloc.close();

        std::ifstream file(fstr, std::ios::binary);

        int blt_w, blt_h, filesz = temploc;
        char* blt_data = (char*)malloc(filesz);

        if(file.is_open()) {for(int i = 0; i < filesz; ++i){file.read(&(blt_data[i]), 1);};file.close();}
        else{std::cerr<<"ERR: Couldnt open given file!" << std::endl;return;}

        char* blt_data_t = bltToBytes(blt_data, &blt_w, &blt_h, filesz, false);

        if(ist_ffp){stbi_write_png(fstr.insert(EXT, ".png").erase(EXT).insert(0, "ff_").data(), blt_w, blt_h, 3, blt_data_t, blt_w * 3);
        }else{stbi_write_png(fstr.insert(EXT, ".png").erase(EXT).data(), blt_w, blt_h, 3, blt_data_t, blt_w * 3);}
        std::cout << "Successfully generated PNG file! (" << fstr << " - " << filesz << " bytes)" << std::endl;

    }
    else{std::cerr<<"ERR: Unsupported file extension!" << std::endl;return;}
}

int main(int argc, char* argv[]) {

    if(argc <= 1) {
        std::cerr<<"ERR: No file given!" << std::endl;
        return 1;
    }

    for(int i = 1; i < argc; ++i) __gen(i, argv);
    return 0;
}


#define  COLOR_BLACK  20
#define  COLOR_TRANS  643
#define  COLOR_BLEND  564
#define COLOR_0 134 || tempc == 176 ||                 tempc == 89
#define COLOR_1 266 || tempc == 387 || tempc == 125 || tempc == 199
#define COLOR_2 362 || tempc == 563 || tempc == 219 || tempc == 225
#define COLOR_3 525 || tempc == 721 || tempc == 416 || tempc == 305


char* bytesToBlt(unsigned char* bytes, BltHeader* header, int* sizeOut, int sizeIn) {
    BltByte* ret = (BltByte*)calloc(sizeIn/6, 1); int count, tempc, last_color = 0;
    tempc = (int)bytes[0] + (int)bytes[1] + (int)bytes[2];

        // put pixels

    for(int i = 0; i < sizeIn; i+=6, count+=1) {
        
            // low byte

        tempc = (int)bytes[i] + (int)bytes[i+1] + (int)bytes[i+2];

             if(tempc <= COLOR_BLACK) {ret[count].f1 = 0; last_color = 0;}
        else if(tempc ==     COLOR_0) {ret[count].f1 = 1; last_color = 1;}
        else if(tempc ==     COLOR_1) {ret[count].f1 = 2; last_color = 2;}
        else if(tempc ==     COLOR_2) {ret[count].f1 = 3; last_color = 3;}
        else if(tempc ==     COLOR_3) {ret[count].f1 = 4; last_color = 4;}
        else if(tempc == COLOR_TRANS) {ret[count].f1 = 5; last_color = 5;}
        else if(tempc == COLOR_BLEND) {ret[count].f1 = 6; last_color = 6;}
        else                          {ret[count].f1 = 7; last_color = 7;}

            // high byte

        tempc = (int)bytes[i+3] + (int)bytes[i+4] + (int)bytes[i+5];

             if(tempc <= COLOR_BLACK) {ret[count].f2 = 0;}
        else if(tempc == COLOR_0    ) {ret[count].f2 = 1; last_color = 1;}
        else if(tempc == COLOR_1    ) {ret[count].f2 = 2; last_color = 2;}
        else if(tempc == COLOR_2    ) {ret[count].f2 = 3; last_color = 3;}
        else if(tempc == COLOR_3    ) {ret[count].f2 = 4; last_color = 4;}
        else if(tempc == COLOR_TRANS) {ret[count].f2 = 5; last_color = 5;}
        else if(tempc == COLOR_BLEND) {ret[count].f2 = 6; last_color = 6;}
        else                          {ret[count].f2 = 7; last_color = 7;}

    }

    *sizeOut = count; return (char*)(ret);
}



int CR0 = 41; int CG0 = 39; int CB0 = 54;
int CR1 = 73; int CG1 = 85; int CB1 = 108;
int CR2 = 96; int CG2 = 129; int CB2 = 137;
int CR3 = 190; int CG3 = 176; int CB3 = 159;


char* bltToBytes(char* bytes, int* width, int* height, int size, bool debug_mode) {
    /////////////////////////////////////////////////////////////////
    *width = ((int)(((unsigned char)bytes[10]) << 24)
            | (int)(((unsigned char)bytes[9]) << 16)
            | (int)(((unsigned char)bytes[8]) << 8)
            | (int)(( unsigned char)bytes[7]));
    *height= ((int)(((unsigned char)bytes[14]) << 24)
            | (int)(((unsigned char)bytes[13]) << 16)
            | (int)(((unsigned char)bytes[12]) << 8)
            | (int)(( unsigned char)bytes[11]));
    uint8_t palette =      (uint8_t)bytes[15];
    /////////////////////////////////////////////////////////////////

    switch(palette) {
      case 4: break; // not implemented yet
    }

    if(debug_mode){*width = DEBUG_W; *height = DEBUG_H;}
    BltByte* ptr = (BltByte*)bytes; // so its possible to access 4-bit parts

    
    char* ret = (char*)calloc((*width**height)*4, 1); int tim, count = 0;
    if(!ist_inv) {for(int i = debug_mode? 0 : 16; i < size; ++i) 
    {
        switch(ptr[i].f1) {
            case 0  : MACRO_OVERUSE_AGAIN   break;  // BLACK
            case 1  : BGRx(CR0, CG0, CB0)   break;  // DEFAULT_0
            case 2  : BGRx(CR1, CG1, CB1)   break;  // DEFAULT_1
            case 3  : BGRx(CR2, CG2, CB2)   break;  // DEFAULT_2
            case 4  : BGRx(CR3, CG3, CB3)   break;  // DEFAULT_3
            case 5  : BGRx(255, 141, 247)   break;  // BLEND_0
            case 6  : BGRx(162, 147, 255)   break;  // BLEND_1
            default : BGRx(255, 255, 255)   break;  // BLEND_2 (transparent)
        }
        
        switch(ptr[i].f2) {
            case 0  : MACRO_OVERUSE_AGAIN   break;  // BLACK
            case 1  : BGRx(CR0, CG0, CB0)   break;  // DEFAULT_0
            case 2  : BGRx(CR1, CG1, CB1)   break;  // DEFAULT_1
            case 3  : BGRx(CR2, CG2, CB2)   break;  // DEFAULT_2
            case 4  : BGRx(CR3, CG3, CB3)   break;  // DEFAULT_3
            case 5  : BGRx(255, 141, 247)   break;  // BLEND_0
            case 6  : BGRx(162, 147, 255)   break;  // BLEND_1
            default : BGRx(255, 255, 255)   break;  // BLEND_2 (transparent)
    }}}

    else for(int i = debug_mode? 0 : 16; i < size; ++i) 
    {
        switch(ptr[i].f1) {
            case 0  : MACRO_OVERUSE_AGAIN   break;  // BLACK
            case 1  : RGBx(CR0, CG0, CB0)   break;  // DEFAULT_0
            case 2  : RGBx(CR1, CG1, CB1)   break;  // DEFAULT_1
            case 3  : RGBx(CR2, CG2, CB2)   break;  // DEFAULT_2
            case 4  : RGBx(CR3, CG3, CB3)   break;  // DEFAULT_3
            case 5  : RGBx(255, 141, 247)   break;  // BLEND_0
            case 6  : RGBx(162, 147, 255)   break;  // BLEND_1
            default : RGBx(255, 255, 255)   break;  // BLEND_2 (transparent)
        }
        
        switch(ptr[i].f2) {
            case 0  : MACRO_OVERUSE_AGAIN   break;  // BLACK
            case 1  : RGBx(CR0, CG0, CB0)   break;  // DEFAULT_0
            case 2  : RGBx(CR1, CG1, CB1)   break;  // DEFAULT_1
            case 3  : RGBx(CR2, CG2, CB2)   break;  // DEFAULT_2
            case 4  : RGBx(CR3, CG3, CB3)   break;  // DEFAULT_3
            case 5  : RGBx(255, 141, 247)   break;  // BLEND_0
            case 6  : RGBx(162, 147, 255)   break;  // BLEND_1
            default : RGBx(255, 255, 255)   break;  // BLEND_2 (transparent)
    }}

    return ret;
}







