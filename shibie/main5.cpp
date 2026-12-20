
#include <iostream>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;
int main()
{
    int i;
    Mat original=imread("../jpg./test5.jpg");
    if(original.empty())
    {
        cout<<"图片加载失败"<<endl;
        return -1;
    }
    Mat hsv,green_mask;
    cvtColor(original,hsv,COLOR_BGR2HSV);
    Scalar lower_green=Scalar(25,35,35);
    Scalar upper_green=Scalar(80,255,255);
    inRange(hsv,lower_green,upper_green,green_mask);
    Mat kernel=getStructuringElement(MORPH_ELLIPSE,Size(5,5));
    morphologyEx(green_mask,green_mask,MORPH_CLOSE,kernel);
    morphologyEx(green_mask,green_mask,MORPH_OPEN,kernel);

    vector<Vec3f>marbles;
    HoughCircles(
        green_mask,
        marbles,
        HOUGH_GRADIENT,
        1.5,
        12,
        50,
        18,
        10,
        50
    );
    int num=marbles.size();
    cout<<"识别到的弹丸数量="<<num<<endl;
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
    namedWindow("绿色mask",WINDOW_NORMAL);
    imshow("绿色mask",green_mask);
    waitKey(0);
    system("pause");
    return 0;
}
