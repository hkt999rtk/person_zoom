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
        if (vec.size() > 0) {
            for (int i=0; i<vec.size(); i++) {
                BoundingBox bb = vec[i];
                if (bb.GetClassId() == 0) { // person
                    rect_t r;
                    r.x = bb.minX;
                    r.y = bb.minY;
                    r.w = bb.maxX - bb.minX + 1;
                    r.h = bb.maxY - bb.minY + 1;
                    sz.putRect(r);
                    break;
                }
            }
        }
        rect_t r = sz.tick();

        imshow("live", detected);

        if (waitKey(1) == 'q') {
            break;
        }
    }
    return 0;
}