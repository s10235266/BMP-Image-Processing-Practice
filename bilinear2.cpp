#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <array>
#include <math.h>
#include <Windows.h>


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

void Bitmap::bilinear  (double scale){
    
    int old_height = height;
    int old_width = width;
    height = height * scale;
	width = width * scale;

    //改標頭

    head.bfSize = head.bfOffBits+height*width*bitsPerPixel/8;
    src_info.biHeight  =  height;
    src_info.biWidth = width;
    
        //改內插
    
    int x,y; //定位點
    double x_diff,y_diff;
    
    double x_scale = (double)(old_width-1)/width;
    double y_scale = (double)(old_height-1)/height; 
    

    int z = pixels.size();

    std::vector<uint8_t> New_pixels;
    for(int i=0;i<height;i++){
        for (int j=0;j<width;j++){
            x=j*x_scale;
            y=i*y_scale;
            //這邊如果scaling 小數位數問題 就取到第一位
            // x_diff = round((j*x_scale-x)*10)*0.1; 
            // y_diff = round((i*y_scale-y)*10)*0.1;
            
            x_diff = j*x_scale-x; 
            y_diff = i*y_scale-y;

            int x_1 = 3*(y*old_width+x);
            int x_2 = x_1+3;
            int y_1 = x_1+3*old_width;
            int y_2 = y_1+3;

            uint8_t * idx_x1 = &pixels[x_1]; //左上
            uint8_t * idx_x2 = &pixels[x_2]; //右上
            uint8_t * idx_y1 = &pixels[y_1]; //左下
            uint8_t * idx_y2 = &pixels[y_2]; //右下

            uint8_t red    = idx_x1[0]*(1-x_diff)*(1-y_diff) +idx_x2[0]*x_diff*(1-y_diff)+idx_y1[0]*(1-x_diff)*y_diff +idx_y2[0]*x_diff*y_diff;
            uint8_t green  = idx_x1[1]*(1-x_diff)*(1-y_diff) +idx_x2[1]*x_diff*(1-y_diff)+idx_y1[1]*(1-x_diff)*y_diff +idx_y2[1]*x_diff*y_diff;
            uint8_t blue   = idx_x1[2]*(1-x_diff)*(1-y_diff)+ idx_x2[2]*x_diff*(1-y_diff)+idx_y1[2]*(1-x_diff)*y_diff+ idx_y2[2]*x_diff*y_diff;
            

            New_pixels.push_back( red);
            New_pixels.push_back(green);
            New_pixels.push_back(blue);
        }
        
    }
    pixels= New_pixels;
}

int main() {
 
    char readPath[]="input2.bmp";
    Bitmap bmp (readPath);
    Bitmap up =bmp;
    Bitmap down =bmp;

    down.bilinear(0.5);
    char writePath1[] = "output_down.bmp";
    down.saveToFile(writePath1);

    up.bilinear(1.5);
    char writePath2[] = "output_up.bmp";
    up.saveToFile(writePath2);

    return 0;

}