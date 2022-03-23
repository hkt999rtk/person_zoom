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

#define SINGLE_FRAME

int main() {
	InferenceManager im("models.ini");
    SmoothZoom sz("ai_zoom.ini");

    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "Cannot open camera\n";
        return 1;
    }

    Mat src, frame, detected, show;

    namedWindow("live", WINDOW_AUTOSIZE);

    // read the first frame and reset the moving window
    while (1) {
    bool ret = cap.read(src);
        if (!ret) {
            cout << "Can't receive frame. something wrong ...\n";
            exit(1);
        }
        if (src.cols > 0 && src.rows > 0) {
            cout << "size:" << src.cols << "," << src.rows << endl;
            break;
        }
    }
    sz.reset(src.cols, src.rows);

    while (true) {
        bool ret = cap.read(src); // or cap >> frame;
        if (!ret) {
            cout << "Can't receive frame (stream end?). Exiting ...\n";
            break;
        }
        src.copyTo(frame);

		vector<BoundingBox> vec;
#ifdef SINGLE_FRAME
        // crop frame from source
        rect_t szr = sz.getZoomRect();
        cv::Rect crop_region(szr.x, szr.y, szr.w, szr.h);
        Mat croppedImg = frame(crop_region);
        resize(croppedImg, show, Size(frame.cols, frame.rows), 0, 0, cv::INTER_AREA);
		im.detect(croppedImg, detected, string("default"), vec);
#else
		im.detect(frame, detected, string("default"), vec);
#endif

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
#ifdef SINGLE_FRAME
            rect_t zr = sz.getZoomRect();
            rectUnion.x += zr.x;
            rectUnion.y += zr.y;
            sz.putRect(rectUnion);
#else
            sz.putRect(rectUnion);
#endif
        }

        rect_t r = sz.getZoomRect();
        if ((r.w > 0) && (r.h > 0)) {
            cv::Rect crop_region(r.x, r.y, r.w, r.h);
            Mat croppedImg = src(crop_region);
#ifdef SINGLE_FRAME
#else
		    rectangle(detected, crop_region, Scalar(70, 255, 70), 2); // RGB
#endif
            resize(croppedImg, show, Size(frame.cols, frame.rows), 0, 0, cv::INTER_AREA);

            #if 0
            clog << "x: " << r.x << ", y: " << r.y << ", w: " << r.w << ", h: " << r.h << endl;
            clog << "src_w: " << frame.cols << ", src_h: " << frame.rows << endl;
            clog << "cropped ! " << croppedImg.cols << ", " << croppedImg.rows << endl;
            clog << " resize ! " << frame.cols << ", " << frame.rows << endl;
            clog << " live: " << show.cols << ", " << show.rows << endl;
            #endif

            imshow("live", show);
            //imshow("detected", detected);
        }

        if (waitKey(1) == 'q') {
            break;
        }
    }
    return 0;
}