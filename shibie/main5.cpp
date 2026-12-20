#include <iostream>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;
int main()
{
    int i;
    //先加载图片，imread读图看能否打开
    Mat original=imread("../jpg./test5.jpg");    //original 代表原图
    if(original.empty())
    {
        cout<<"图片加载失败"<<endl;
        return -1;
    }
    //尝试hsv分离
    Mat hsv, green_mask;
    cvtColor(original,hsv, COLOR_BGR2HSV);
    Scalar lower_green=Scalar(30,40,40);
    Scalar upper_green=Scalar(80,255,255);
    inRange(hsv, lower_green, upper_green, green_mask);
    GaussianBlur(green_mask, green_mask, Size(7,7), 1.5);

    //转灰度图并模糊区噪点，防止勿识别，霍夫圆检测需要灰度图
    Mat gray;
    cvtColor(original,gray,COLOR_BGR2GRAY);
    //高斯模糊，防止噪点干扰识别
    GaussianBlur(gray,gray,Size(7,7),0,0);
    //分存检测到的所有圆
    vector<Vec3f>marbles;        //marble:弹丸
    //霍夫圆检测（嗯，本人是不会也没想到的，看了群里大佬的发言决定尝试一波，通过ai和相关视频，大致了解了其不同参数的含义，大致清除了检测原理）
    HoughCircles(
        gray,
        marbles,
        HOUGH_GRADIENT,
        1.3,  //分辨率，一般1～1.5
        15,   //俩圆心间最小距离，防止一个弹丸两个圆
        58,   //控制抓边缘的灵敏度，canny边缘高阈值
        42,   //圆心投票阈值，越小假圆越多，越大add漏检
        21,   //最小半径
        38   //最大半径
    );
    int num=marbles.size();
    cout<<"识别到的弹丸数量="<<num<<endl;
    //循环检测出的圆，读取信息，方便花圈
    for(i=0;i<marbles.size();i++)
    {
        Vec3f marble=marbles[i];
        float x=marble[0];
        float y=marble[1];
        float r=marble[2];
        Point center=Point(x,y);
        circle(original,center,r,Scalar(0,0,255),2);
        circle(original,center,2,Scalar(255,0,0),-1);
        cout<<"显示弹丸"<<endl;
        cout<<"圆心x为"<<x<<endl;
        cout<<"圆心y为"<<y<<endl;
        cout<<"弹丸半径为"<<r<<endl;
    }
    namedWindow("原图",WINDOW_NORMAL);
    resizeWindow("原图",900,600);
    imshow ("原图",original);
    namedWindow("高斯模糊处理图",WINDOW_NORMAL);
    imshow ("高斯模糊处理图",gray);
    namedWindow("绿色mask",WINDOW_NORMAL);
    imshow("绿色mask",green_mask);
    waitKey(0);



    system("pause");

    return 0;
}