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
    //hsv分离颜色
    Mat hsv;
    cvtColor(original,hsv,COLOR_BGR2HSV);
    //青色取值范围查询ai
    Scalar lower_green = Scalar(40,10,130);
    Scalar upper_green = Scalar(95, 110, 255);
    Mat mask;
    inRange(hsv, lower_green, upper_green,mask);
    Mat kernel = getStructuringElement(MORPH_RECT, Size(2, 2));
    morphologyEx(mask,mask,MORPH_CLOSE, kernel);
    morphologyEx(mask,mask,MORPH_OPEN, kernel);

    //分存检测到的所有圆
    vector<Vec3f>marbles;        //marble:弹丸
    //霍夫圆检测（嗯，本人是不会也没想到的，看了群里大佬的发言决定尝试一波，通过ai和相关视频，大致了解了其不同参数的含义，大致清除了检测原理）
    HoughCircles(
        mask,
        marbles,
        HOUGH_GRADIENT,
        1.2,
        45,
        70,
        35,
        28,
        80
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
    imshow ("原图",original);
    imshow ("高斯模糊处理图",mask);
    waitKey(0);

    system("pause");

    return 0;
}