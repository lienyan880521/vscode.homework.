#include <iostream>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;
int main()
{
    int i;
    //先加载图片，看能否打开
    Mat original=imread("../jpg./test2.jpg");    //original 代表原图
    if(original.empty())
    {
        cout<<"图片加载失败"<<endl;
        return -1;
    }
    //转灰度图并模糊区噪点，防止勿识别
    Mat gray;
    cvtColor(original,gray,COLOR_BGR2GRAY);
    GaussianBlur(gray,gray,Size(7,7),0,0);
    Mat binary;
    threshold(gray,binary,220,255,THRESH_BINARY_INV);
    //轮廓检测
    vector<vector<Point>>contours;
    findContours(binary,contours,RETR_EXTERNAL,CHAIN_APPROX_SIMPLE);
    Mat mask_good=Mat::zeros(binary.size(), CV_8UC1);
    for(i=0;i<contours.size();i++)
    {
        double area=contourArea(contours[i]);
        double perimeter=arcLength(contours[i],true);
        double circularity;
        if(perimeter<1)
        {
            continue;
        }
        // 圆形度高、面积在珠子大小范围
        if(circularity>0.99 && area>200&&area<300)
        {
            drawContours(mask_good,contours,i,Scalar(255),-1);
        }
    }
    //分存检测到的所有圆
    vector<Vec3f>marbles;        //marble:弹丸
    //霍夫圆检测（嗯，本人是不会也没想到的，看了群里大佬的发言决定尝试一波，通过ai和相关视频，大致了解了其不同参数的含义，大致清除了检测原理）
    HoughCircles(
        gray,
        marbles,
        HOUGH_GRADIENT,
        1.2,  
        40,  
        65,   
        45,   
        30,   
        40    //纳尼！这个霍夫圆检测牛逼，hsv的mask一直调理不好，回来调参果然是明智的，我哭惹
    );
    int num=marbles.size();
    cout<<"识别到的弹丸数量="<<num<<endl;
    for(i=0;i<marbles.size();i++)
    {
        Vec3f marble=marbles[i];
        float x=marble[0];
        float y=marble[1];
        float r=marble[2];
        //此处为ai说的增加的，但是感觉没啥意义。。。
        Rect roi_rect(x - r, y - r, 2*r, 2*r);
        roi_rect.x=std::max(0,roi_rect.x);
        roi_rect.y=std::max(0,roi_rect.y);
        Mat roi=gray(roi_rect);
        Scalar mean_val=mean(roi);
        int avg_gray=mean_val[0];  
        //灰度判断    
        if(avg_gray<130||avg_gray>235)
        {
            continue;
        }
        Point center=Point(x,y);
        circle(original,center,r,Scalar(0,0,255),2);
        circle(original,center,2,Scalar(255,0,0),-1);
        cout<<"显示弹丸"<<endl;
        cout<<"圆心x为"<<x<<endl;
        cout<<"圆心y为"<<y<<endl;
        cout<<"弹丸半径为"<<r<<endl;
    }
    imshow ("原图",original);
    imshow ("高斯模糊处理图",gray);
    waitKey(0);

    system("pause");

    return 0;
}