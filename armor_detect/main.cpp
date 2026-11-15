#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <opencv2/imgproc.hpp>

using namespace cv;
using namespace std;

struct LightBar
{
    RotatedRect rect;
    Point2f center;
    float height;
    float width;
    float angle;
    float area;
    float solidity;

    vector<Point2f> getPoints() const {
        vector<Point2f> pts(4);
        rect.points(pts.data());
        return pts;
    }
};

vector<LightBar> deduplicateLightBar(vector<LightBar> input_bars)
{
    vector<LightBar> res;
    for (auto &bar : input_bars)
    {
        bool duplicate = false;
        for (auto &exist : res)
        {
            float dx = bar.center.x - exist.center.x;
            float dy = bar.center.y - exist.center.y;
            float dist = sqrt(dx*dx + dy*dy);
            if (dist < max(bar.height, exist.height) * 0.7f)
            {
                duplicate = true;
                if (bar.area > exist.area)
                {
                    exist = bar;
                }
                break;
            }
        }
        if (!duplicate)
        {
            res.push_back(bar);
        }
    }
    return res;
}

vector<LightBar> detectLightBar(Mat &src, Mat &binary_out)
{
    vector<LightBar> light_bars;
    Mat hsv;
    cvtColor(src, hsv, COLOR_BGR2HSV);

    Scalar lower_blue = Scalar(90, 80, 80);
    Scalar upper_blue = Scalar(125, 255, 255);
    inRange(hsv, lower_blue, upper_blue, binary_out);

    Mat kernel = getStructuringElement(MORPH_RECT, Size(2, 2));
    morphologyEx(binary_out, binary_out, MORPH_CLOSE, kernel);

    vector<vector<Point>> contours;
    vector<Vec4i> hierarchy;
    findContours(binary_out, contours, hierarchy, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    cout << "\n======== 轮廓总数：" << contours.size() << " ========\n";

    for (size_t i = 0; i < contours.size(); i++)
    {
        double area = contourArea(contours[i]);
        if (area < 4) continue;

        RotatedRect r = minAreaRect(contours[i]);
        float w = r.size.width;
        float h = r.size.height;
        float angle = r.angle;
        float rect_area = w * h;
        float solidity = area / rect_area;

        if (solidity < 0.5f)
        {
            cout << "轮廓" << i << " ❌ 实心度太低，实心度=" << solidity << "\n";
            continue;
        }

        if (r.center.y > src.rows * 0.60)
        {
            cout << "轮廓" << i << " ❌ 位置太靠下\n";
            continue;
        }

        if (w > h)
        {
            swap(w, h);
            angle += 90.0f;
        }
        while (angle > 45) angle -= 90;
        while (angle < -45) angle += 90;

        float ratio = h / w;
        if (ratio < 1.8 || ratio > 8.0)
        {
            cout << "轮廓" << i << " ❌ 长宽比不符合灯条，长宽比=" << ratio << "\n";
            continue;
        }
        if (fabs(angle) > 25.0)
        {
            cout << "轮廓" << i << " ❌ 倾斜角度过大，角度=" << angle << "\n";
            continue;
        }

        LightBar bar;
        bar.rect = r;
        bar.center = r.center;
        bar.height = h;
        bar.width = w;
        bar.angle = angle;
        bar.area = area;
        bar.solidity = solidity;
        light_bars.push_back(bar);

        cout << "轮廓" << i << " | 面积:" << area
             << " | 角度:" << angle
             << " | 长宽比:" << ratio
             << " | 实心度:" << solidity << "\n";
    }
    cout << "==== 初步筛选后灯条数量：" << light_bars.size() << " ====\n";

    light_bars = deduplicateLightBar(light_bars);
    cout << "==== 去重之后灯条数量：" << light_bars.size() << " ====\n";
    return light_bars;
}


vector<pair<LightBar, LightBar>> matchLightBar(vector<LightBar> &bars)
{
    vector<pair<LightBar, LightBar>> armors;
    int n = bars.size();
    cout << "\n===== 开始配对灯条 =====\n";

    vector<LightBar> sorted_bars = bars;
    sort(sorted_bars.begin(), sorted_bars.end(), [](const LightBar &a, const LightBar &b) {
        return a.center.x < b.center.x;
    });
    cout << "灯条已经按照从左到右完成排序\n";

    for (int i = 0; i + 1 < sorted_bars.size(); i += 2)
    {
        LightBar b1 = sorted_bars[i];
        LightBar b2 = sorted_bars[i+1];

        float angle_diff = fabs(b1.angle - b2.angle);
        float h_diff_ratio = fabs(b1.height - b2.height) / max(b1.height, b2.height);
        float y_diff = fabs(b1.center.y - b2.center.y);
        float dx = b1.center.x - b2.center.x;
        float dy = b1.center.y - b2.center.y;
        float dist = sqrt(dx*dx + dy*dy);

        cout << "配对 " << i << " & " << i+1
             << " | 角度差:" << angle_diff
             << " | 高度比例差:" << h_diff_ratio
             << " | Y差值:" << y_diff
             << " | 两点距离:" << dist;

        bool ok = true;

        if (angle_diff > 20.0f)
        {
            ok = false;
            cout << " ❌ 角度差过大\n";
            continue;
        }
        if (h_diff_ratio > 0.4f)
        {
            ok = false;
            cout << " ❌ 高度差过大\n";
            continue;
        }
        if (y_diff > max(b1.height, b2.height) * 0.8f)
        {
            ok = false;
            cout << " ❌ Y方向差距过大\n";
            continue;
        }
        if (fabs(dx) < min(b1.width, b2.width) * 1.5f)
        {
            ok = false;
            cout << " ❌ 水平距离过小，疑似同一侧灯条\n";
            continue;
        }
        if (dist < max(b1.height, b2.height) * 1.5f ||
            dist > max(b1.height, b2.height) * 6.5f)
        {
            ok = false;
            cout << " ❌ 灯条间距不符合装甲范围\n";
            continue;
        }

        if (ok)
        {
            armors.emplace_back(b1, b2);
            cout << " ✅ 配对成功！\n";
        }
    }

    cout << "===== 配对结束，检测到装甲数量：" << armors.size() << " =====\n";
    return armors;
}


void drawResult(Mat &img, vector<LightBar> &bars, vector<pair<LightBar, LightBar>> &armors)
{
    for (auto &bar : bars)
    {
        Point2f p[4];
        bar.rect.points(p);
        for (int i = 0; i < 4; i++)
        {
            line(img, p[i], p[(i+1)%4], Scalar(0,255,255), 2);
        }
    }

    for (auto &armor : armors)
    {
        LightBar l = armor.first;
        LightBar r = armor.second;

        line(img, l.center, r.center, Scalar(0,0,255), 2);

        vector<Point2f> l_pts(4), r_pts(4);
        l.rect.points(l_pts.data());
        r.rect.points(r_pts.data());

        auto sortByY = [](Point2f a, Point2f b) {
            return a.y < b.y;
        };
        sort(l_pts.begin(), l_pts.end(), sortByY);
        sort(r_pts.begin(), r_pts.end(), sortByY);

        vector<Point2f> armor_src;
        armor_src.push_back(l_pts[0]);
        armor_src.push_back(r_pts[0]);
        armor_src.push_back(r_pts[1]);
        armor_src.push_back(l_pts[1]);

        Rect roi_rect = boundingRect(armor_src);
        roi_rect.x = std::max(0, roi_rect.x);
        roi_rect.y = std::max(0, roi_rect.y);
        roi_rect.width = std::min(roi_rect.width, img.cols - roi_rect.x);
        roi_rect.height = std::min(roi_rect.height, img.rows - roi_rect.y);
        Mat roi_img = img(roi_rect);
        imshow("ROI", roi_img);

    }
}


int main()
{
    Mat src = imread("../png/preview_png.png");
    if (src.empty())
    {
        cout << "图片读取失败！";
        return -1;
    }

    Mat binary;
    Mat draw_img = src.clone();
    vector<LightBar> bars = detectLightBar(src, binary);
    auto armors = matchLightBar(bars);
    drawResult(draw_img, bars, armors);

    namedWindow("ROI", WINDOW_AUTOSIZE);
    imshow("binary", binary);
    imshow("result", draw_img);
    waitKey(0);
    destroyAllWindows();
    return 0;
}
