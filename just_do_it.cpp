#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <array>
#include <math.h>
#include <Windows.h>

//調色盤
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
    void bilinear( double scale);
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

    uint32_t size         = ((width * bitsPerPixel + 24) / 32) * 4 * height; //文件大小

    pixels.resize (size);//定義pixels 大小

    fread(reinterpret_cast<char*>(pixels.data()), 1,size,fp); //讀入pixel陣列
    fclose(fp);

}

//存檔案
void Bitmap::saveToFile  (char * fileName) {

    FILE *fp=fopen(fileName,"wb");

    
    head.bfSize = head.bfOffBits+pixels.size(); //改size
    src_info.biBitCount = bitsPerPixel;

    fwrite(&head, sizeof(BITMAPFILEHEADER),1, fp);
    fwrite(&src_info, sizeof(BITMAPINFOHEADER),1, fp);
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


void Bitmap::bilinear  (double scale){
    
    int jump = bitsPerPixel/8; // bit 個數
    //舊的
    int old_height = height;
    int old_width = width;
    //新的
    height = height * scale;
	width = width * scale;

    //改標頭後存檔

    head.bfSize = head.bfOffBits+height*width*bitsPerPixel/8;
    src_info.biHeight  =  height;
    src_info.biWidth = width;
    
    //改內插
    
    int x,y; //定位點
    double x_diff,y_diff;
    
    // 對應位置
    double x_scale = (double)(old_width-1)/width; 
    double y_scale = (double)(old_height-1)/height; 


    std::vector<uint8_t> New_pixels;//新的pixel array

    for(int i=0;i<height;i++){
        for (int j=0;j<width;j++){
            //定位
            x=j*x_scale;
            y=i*y_scale;
            //這邊如果scaling 小數位數問題 就取到第一位
            // x_diff = round((j*x_scale-x)*10)*0.1; 
            // y_diff = round((i*y_scale-y)*10)*0.1;
            
            x_diff = j*x_scale-x; 
            y_diff = i*y_scale-y;
            //四角的位置 因為存檔格式要用定位找標頭 
            int x_1 = jump*(y*old_width+x);
            int x_2 = x_1+jump;
            int y_1 = x_1+jump*old_width;
            int y_2 = y_1+jump;

            uint8_t * idx_x1 = &pixels[x_1]; //左上
            uint8_t * idx_x2 = &pixels[x_2]; //右上
            uint8_t * idx_y1 = &pixels[y_1]; //左下
            uint8_t * idx_y2 = &pixels[y_2]; //右下

			uint8_t pixel;
            //寫入
			for(int k=0 ;k<jump;k++){
				pixel = idx_x1[k]*(1-x_diff)*(1-y_diff) +idx_x2[k]*x_diff*(1-y_diff)+idx_y1[k]*(1-x_diff)*y_diff +idx_y2[k]*x_diff*y_diff;
				New_pixels.push_back(pixel);
			}

        }
        
    }
    pixels= New_pixels;
}




int main() {
 
    char readPath1[]="input1.bmp";
    Bitmap bmp1 (readPath1);
    Bitmap up1 =bmp1;
    Bitmap down1 =bmp1;
    Bitmap change_1_bits1 = bmp1;
    Bitmap change_4_bits1 = bmp1;
    Bitmap change_8_bits1 = bmp1;

    char writePath1[] = "output1.bmp";
    bmp1.saveToFile(writePath1);

    //resolution
    //更改bits
    change_1_bits1.changePalette (RGB1_Palette, 2); // 1 bits
    change_4_bits1.changePalette (RGB4_Palette, 16); // 4 bits
    change_8_bits1.changePalette (RGB8_Palette, 256); // 8 bits
    //輸出
    char writePath11[] = "output1_1.bmp";
    char writePath12[] = "output1_2.bmp";
    char writePath13[] = "output1_3.bmp";

    change_1_bits1.saveToFile(writePath11); 
    change_4_bits1.saveToFile(writePath12);
    change_8_bits1.saveToFile(writePath13);

    //scale
    down1.bilinear(0.5);
    char writePath1_down[] = "output1_down.bmp";
    down1.saveToFile(writePath1_down);

    up1.bilinear(1.5);
    char writePath1_up[] = "output1_up.bmp";
    up1.saveToFile(writePath1_up);
    //////////////////////////////////////////////////////////////////////////
    char readPath2[]="input2.bmp";
    Bitmap bmp2 (readPath2);
    Bitmap up2 =bmp2;
    Bitmap down2 =bmp2;
    Bitmap change_1_bits2 = bmp2;
    Bitmap change_4_bits2 = bmp2;
    Bitmap change_8_bits2 = bmp2;

    char writePath2[] = "output2.bmp";
    bmp2.saveToFile(writePath2);

    //resolution
    //更改bits
    change_1_bits2.changePalette (RGB1_Palette, 2); // 1 bits
    change_4_bits2.changePalette (RGB4_Palette, 16); // 4 bits
    change_8_bits2.changePalette (RGB8_Palette, 256); // 8 bits
    //輸出
    char writePath21[] = "output2_1.bmp";
    char writePath22[] = "output2_2.bmp";
    char writePath23[] = "output2_3.bmp";

    change_1_bits2.saveToFile(writePath21); 
    change_4_bits2.saveToFile(writePath22);
    change_8_bits2.saveToFile(writePath23);

    //scale
    down2.bilinear(0.5);
    char writePath2_down[] = "output2_down.bmp";
    down2.saveToFile(writePath2_down);

    up2.bilinear(1.5);
    char writePath2_up[] = "output2_up.bmp";
    up2.saveToFile(writePath2_up);

    return 0;

}