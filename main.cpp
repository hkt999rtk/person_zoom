#include <opencv2/opencv.hpp>
#include <cstdio>
#include <sstream>
#include <vector>
#include <unistd.h>
#include <sys/types.h>
#include "tensorflow/lite/interpreter.h"
#include "tensorflow/lite/kernels/register.h"
#include "tensorflow/lite/model.h"
#include "tensorflow/lite/tools/gen_op_registration.h"
#include "nms.h"
#include "util.h"
#include "INIReader.h"
#include <boost/algorithm/string.hpp>
#include "inference.h"
#include "smooth_zoom.h"

using namespace std;
using namespace cv;

int main() {
	InferenceManager im("models.ini");
    SmoothZoom sz("ai_zoom.ini");

    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "Cannot open camera\n";
        return 1;
    }

    Mat frame;
    Mat detected;
    namedWindow("live", WINDOW_AUTOSIZE);
    bool reset = false;
    while (true) {
        bool ret = cap.read(frame); // or cap >> frame;
        if (!ret) {
            cout << "Can't receive frame (stream end?). Exiting ...\n";
            break;
        }
        if (!reset) {
            sz.reset(frame.cols, frame.rows);
            cout << "size:" << frame.cols << "," << frame.rows << endl;
            reset = true;
        }
        /*
		string json;
		im.detect(frame, detected, string("default"), json);
		clog << json << endl;
        */

		vector<BoundingBox> vec;
		im.detect(frame, detected, string("default"), vec);

        bool first = true;
        BoundingBox bUnion;
        if (vec.size() > 0) {
            for (int i=0; i<vec.size(); i++) {
                BoundingBox bb = vec[i];
                if (bb.GetClassId() == 0) { // person
                    if (first) {
                        bUnion = bb;
                        first = false;
                    } else {
                        if (bUnion.maxX < bb.maxX) bUnion.maxX = bb.maxX;
                        if (bUnion.maxY < bb.maxY) bUnion.maxY = bb.maxY;
                        if (bUnion.minX > bb.minX) bUnion.minX = bb.minX;
                        if (bUnion.minY > bb.minY)  bUnion.minY = bb.minY;
                    }
                }
            }
        }

        if (!first) { 
            rect_t rectUnion;
            rectUnion.x = bUnion.minX;
            rectUnion.y = bUnion.minY;
            rectUnion.w = bUnion.maxX - bUnion.minX + 1;
            rectUnion.h = bUnion.maxY - bUnion.minY + 1;
            sz.putRect(rectUnion);
        }
        rect_t r = sz.tick();

        if ((r.w > 0) && (r.h > 0)) {
            clog << "x: " << r.x << ", y: " << r.y << ", w: " << r.w << ", h: " << r.h << endl;
            clog << "src_w: " << frame.cols << ", src_h: " << frame.rows << endl;
            Mat showImg;
            cv::Rect crop_region(r.x, r.y, r.w, r.h);
            Mat croppedImg = frame(crop_region);
            clog << "cropped ! " << croppedImg.cols << ", " << croppedImg.rows << endl;
            clog << " resize ! " << frame.cols << ", " << frame.rows << endl;
            resize(croppedImg, showImg, Size(frame.cols, frame.rows), 0, 0, cv::INTER_AREA);

            imshow("live", showImg);
        }

        if (waitKey(1) == 'q') {
            break;
        }
    }
    return 0;
}