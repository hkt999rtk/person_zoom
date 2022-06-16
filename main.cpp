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
//#include <boost/algorithm/string.hpp>
#include "inference.h"
#include "smooth_zoom.h"

using namespace std;
using namespace cv;

const char *yolo_class_name[] = {
    "person", "bicycle", "car", "motorcycle", "airplane" , "bus", "train", "truck", "boat", "traffic light", "fire hydrant",
    "stop sign", "parking meter", "bench", "bird", "cat", "dog", "horse", "sheep" ,"cow" , "elephant", "bear" , "zebra", "giraffe", "backpack",
    "umbrella", "handbag", "tie", "suitcase", "frisbee", "skis", "snowboard", "sports ball", "kite", "baseball bat", "baseball glove", "skateboard",
    "surfboard", "tennis racket", "bottle", "wine glass" ,"cup", "fork", "knife", "spoon", "bowl", "banana", "apple", "sandwich", "orange",
    "broccoli", "carrot", "hot dog", "pizza", "donut", "cake", "chair", "couch", "potted plant", "bed", "dining table", "toilet", "tv", "laptop",
    "mouse", "remote", "keyboard", "cell phone", "microwave", "oven", "toaster", "sink", "refrigerator", "book", "clock", "vase", "scissors",
    "teddy bear", "hair drier", "toothbrush"};

static FILE *outfile;
void create_json()
{
    outfile = fopen("detect.json", "wt");
    if (outfile == NULL) {
        printf("cannot open output.json\n");
        exit(1);
    }
}

void write_json(int i, BoundingBox &bb)
{
    const char *json_format0 = "{\"class\": \"%s\", \"maxx\":%d, \"maxy\":%d, \"minx\":%d, \"miny\":%d}";
    const char *json_formatx = ",{\"class\": \"%s\", \"maxx\":%d, \"maxy\":%d, \"minx\":%d, \"miny\":%d}";
    if (i==0) {
        fprintf(outfile, json_format0, yolo_class_name[bb.classId], bb.maxX, bb.maxY, bb.minX, bb.minY);
    } else {
        fprintf(outfile, json_formatx, yolo_class_name[bb.classId], bb.maxX, bb.maxY, bb.minX, bb.minY);
    }
}

void write_json_head()
{
    const char *json_head = "{\"status\":\"ok\", \"result\":{\"detection\":[";
    fwrite(json_head, 1, strlen(json_head), outfile);
}

void write_json_tail()
{
    const char *json_tail = "]}}\n";
    fwrite(json_tail, 1, strlen(json_tail), outfile);
    fflush(outfile);
}

void write_empty_json()
{
    const char *json_empty = "{\"status\":\"ok\", \"result\":{\"detection\":[]}}\n";
    fwrite(json_empty, 1, strlen(json_empty), outfile);
    fflush(outfile);
}

void close_json()
{
    fclose(outfile);
}

int main(int argc, char **argv)
{
    VideoCapture *cap;

    printf("start\n");
    if (argc == 1) {
        cout << "open camera" << endl;
        cap = new VideoCapture(0);
    } else {
        cout << "open file" << endl;
        cap = new VideoCapture(argv[1]);
    }

    if (!cap->isOpened()) {
        cout << "Cannot open camera" << endl;
        return 1;
    }
    cout << "device is open" << endl;
    create_json();
    InferenceManager im("models.ini");
    SmoothZoom sz("ai_zoom.ini");

    namedWindow("live", WINDOW_AUTOSIZE);

    // read the first frame and reset the moving window
    Mat src, frame, detected, show;
    while (1) {
        bool ret = cap->read(src);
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
        bool ret = cap->read(src);
        if (!ret) {
            cout << "Can't receive frame (stream end). Exiting ...\n";
            break;
        }
        src.copyTo(frame);

		vector<BoundingBox> vec;
		im.detect(frame, detected, string("default"), vec);

        bool first = true;
        BoundingBox bUnion;
        if (vec.size() > 0) {
            write_json_head();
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
                } else {
                    rect_t drawRect;
                    drawRect.x = bb.minX;
                    drawRect.y = bb.minX;
                    drawRect.w = bb.maxX - bb.minX + 1;
                    drawRect.h = bb.maxY - bb.minY + 1;
                    sz.putRect(drawRect);
                }
                write_json(i, bb);
            }
            write_json_tail();
        } else {
            write_empty_json();
        }

        if (!first) { 
            rect_t rectUnion;
            rectUnion.x = bUnion.minX;
            rectUnion.y = bUnion.minY;
            rectUnion.w = bUnion.maxX - bUnion.minX + 1;
            rectUnion.h = bUnion.maxY - bUnion.minY + 1;
            sz.putRect(rectUnion);
        }

        rect_t r = sz.getZoomRect();
        if ((r.w > 0) && (r.h > 0)) {
            cv::Rect crop_region(r.x, r.y, r.w, r.h);
            Mat croppedImg = src(crop_region);
		    rectangle(detected, crop_region, Scalar(70, 255, 70), 2); // RGB
            resize(croppedImg, show, Size(frame.cols, frame.rows), 0, 0, cv::INTER_AREA);

            #if 0
            clog << "x: " << r.x << ", y: " << r.y << ", w: " << r.w << ", h: " << r.h << endl;
            clog << "src_w: " << frame.cols << ", src_h: " << frame.rows << endl;
            clog << "cropped ! " << croppedImg.cols << ", " << croppedImg.rows << endl;
            clog << " resize ! " << frame.cols << ", " << frame.rows << endl;
            clog << " live: " << show.cols << ", " << show.rows << endl;
            #endif

            char name[128];
            static int frame_count = 0;

            sprintf(name, "./output/output-%04d.jpg", frame_count);
            printf("frame count: %d\n", frame_count++);
            imwrite(name, show);
            imshow("PRO2 person tracking", show);
            imshow("detected", detected); // --> the full screen detecting window
        }

        if (waitKey(1) == 'q') {
            break;
        }
    }
    delete cap;

    close_json();
}
