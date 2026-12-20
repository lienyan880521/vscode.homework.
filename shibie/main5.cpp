#include <iostream>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;
int main()
{
    int i;
    //先加载图片，imread读图看能否打开
    Mat original=imread("../jpg./test5.jpg");
    if(original.empty())
    {
        cout<<"图片加载失败"<<endl;
        return -1;
    }
    //尝试hsv分离小球
    Mat hsv,green_mask;
    cvtColor(original,hsv,COLOR_BGR2HSV);
    Scalar lower_green=Scalar(25,50,50);
    Scalar upper_green=Scalar(60,255,255);
    inRange(hsv,lower_green,upper_green,green_mask);
    //形态学，补洞，去掉噪点
    Mat kernel=getStructuringElement(MORPH_ELLIPSE,Size(7,7));
    morphologyEx(green_mask,green_mask,MORPH_CLOSE,kernel);
    morphologyEx(green_mask,green_mask,MORPH_OPEN,kernel);
    GaussianBlur(green_mask,green_mask,Size(7,7),1.5);
    vector<vector<Point>>contours;
    findContours(green_mask,contours,RETR_EXTERNAL,CHAIN_APPROX_SIMPLE);
    int num=0;
    for(i=0;i<contours.size();i++)
    {
        double area=contourArea(contours[i]);
        if(area<50)
        {
            continue;
        }
        Point2f center;
        float r;
        minEnclosingCircle(contours[i],center,r);
        if(r<15||r>45)
        {
            continue;
        }
        num++;
        circle(original,center,r,Scalar(0,0,255),2);
        circle(original,center,2,Scalar(255,0,0),-1);
        cout<<"显示弹丸"<<endl;
        cout<<"圆心x为"<<center.x<<endl;
        cout<<"圆心y为"<<center.y<<endl;
        cout<<"弹丸半径为"<<r<<endl;
    }
    cout<<"识别到的弹丸数量="<<num<<endl;
    namedWindow("原图",WINDOW_NORMAL);
    resizeWindow("原图",900,600);
    imshow("原图",original);
    namedWindow("绿色mask",WINDOW_NORMAL);
    imshow("绿色mask",green_mask);
    waitKey(0);
    return 0;
}
