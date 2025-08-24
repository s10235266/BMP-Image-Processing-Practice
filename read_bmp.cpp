#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <array>
#include <math.h>
#include <Windows.h>
//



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
    void bilinear( float scale);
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

int main() {
    //char* input_file;
    char readPath[]="input1.bmp";

    Bitmap bmp (readPath);
    char writePath[] = "output.bmp";
    bmp.saveToFile(writePath);
    return 0;

}
