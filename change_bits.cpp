#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <array>
#include <math.h>
#include <Windows.h>
//
// 引入調色盤
#include "palettes.h" 


//存檔資料結構
class Bitmap {
public:
    //定義檔案基本資料
    uint32_t width, height; // 影像資料長寬
    uint16_t bitsPerPixel; //bit 大小
    std::vector<uint8_t> pixels; //pixel array
    BITMAPFILEHEADER head; //前14個標頭
    BITMAPINFOHEADER src_info;//中間40個
    std::vector<uint8_t> color_palttee; //調色

    Bitmap() {}
    Bitmap (char * fileName) {
        loadFromFile(fileName);
    }

    void loadFromFile  (char * fileName);
    void saveToFile    (char * fileName);
    void changePalette (uint8_t palette[][3], size_t size);
};


// 讀檔案
void Bitmap::loadFromFile (char * fileName) {
    //2進位置打開
    FILE *fp=fopen(fileName,"rb");//二進位制讀方式開啟指定的影象檔案


    //讀前54個標頭的資訊
    fread(&head, sizeof(BITMAPFILEHEADER), 1,fp); // 獲得head
    fread(&src_info, sizeof(BITMAPINFOHEADER), 1,fp); //獲取影象寬、高、每畫素所佔位數等資訊
    

    uint8_t color_size = head.bfOffBits-54; //調色盤大小
    color_palttee.resize(color_size);
    fread(reinterpret_cast<char*>(color_palttee.data()), 1,color_size,fp); //讀入pixel陣列
    
    

    bitsPerPixel = src_info.biBitCount;
    width        = src_info.biWidth;
    height       = src_info.biHeight;

    
    
    uint32_t size         = ((width * bitsPerPixel + 24) / 32) * 4 * height; //影像陣列大小

    pixels.resize (size);//定義pixels 大小

    fread(reinterpret_cast<char*>(pixels.data()), 1,size,fp); //讀入pixel陣列
    fclose(fp);

}

//存檔案
void Bitmap::saveToFile  (char * fileName) {

    FILE *fp=fopen(fileName,"wb");

    src_info.biBitCount = bitsPerPixel;
    fwrite(&head, sizeof(BITMAPFILEHEADER),1, fp); //寫標頭
    fwrite(&src_info, sizeof(BITMAPINFOHEADER),1, fp); //寫標頭
    fwrite (reinterpret_cast<char*>(color_palttee  .data()), 1,color_palttee.size(),fp);//寫入調色
    fwrite (reinterpret_cast<char*>(pixels  .data()), 1,pixels.size(),fp);//寫入pixel陣列
    fclose(fp);

}

inline double sqr (double x) { return x*x; }
int getColor (uint8_t* color, uint8_t palette[][3], size_t size) { //尋找在調色盤最接近的顏色

    double min_dist = 5000.0; 
    int target = 0;
    
    for (int i = 0; i < size; ++i) {
        //計算該顏色與調色盤中顏色的距離
        auto now_dist   = sqrt(sqr(palette[i][0]-color[0]) +sqr(palette[i][1]-color[1]) +sqr(palette[i][2]-color[2]));

        //使用遞減法 若找到比之前儲存的更適合的顏色就更換
        if (min_dist > now_dist) {
            min_dist = now_dist;
            target = i;
        }
    }

    return target;

}

void Bitmap::changePalette (uint8_t palette[][3], size_t size) {
    std::vector<uint8_t> newPixels;
    //對每個pixel更改找最接近的顏色並做更改
    for (int i = 0; i < pixels.size(); i += 3) {

        int paletteIdx = getColor (&pixels[i], palette, size);
        
        newPixels.push_back (palette[paletteIdx][0]);
        newPixels.push_back (palette[paletteIdx][1]);
        newPixels.push_back (palette[paletteIdx][2]);

    }
    
    pixels = newPixels;

}


int main() {
    //讀檔
    char readPath[]="input2.bmp";

    Bitmap bmp (readPath);
    Bitmap change_1_bits = bmp;
    Bitmap change_4_bits = bmp;
    Bitmap change_8_bits = bmp;

    //更改bits
    change_1_bits.changePalette (RGB1_Palette, 2); // 1 bits
    change_4_bits.changePalette (RGB4_Palette, 16); // 4 bits
    change_8_bits.changePalette (RGB8_Palette, 256); // 8 bits
    //輸出
    char writePath1[] = "output1.bmp";
    char writePath2[] = "output2.bmp";
    char writePath3[] = "output3.bmp";
    change_1_bits.saveToFile(writePath1); 
    change_4_bits.saveToFile(writePath2);
    change_8_bits.saveToFile(writePath3);
    return 0;

}