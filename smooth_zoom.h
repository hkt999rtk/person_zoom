#ifndef SMOOTH_ZOOM_H_
#define SMOOTH_ZOOM_H_

#include <string>

typedef struct _rect_t {
    int x;
    int y;
    int w;
    int h;
} rect_t;

#define MAKE_VEC(v, p1, p2) v.x = p2.x - p1.x; v.y = p2.y - p1.y;

#define MODE_MOVE   0
#define MODE_FREEZE 1

using namespace std;
class SmoothZoom {
    protected:
        double avg_w;
        double box_m_512;

        int width; // capture width
        int height; // capture height

        int zoom_center_x;
        int zoom_center_y;
        int zoom_width;
        int zoom_height;

        int mode;

    public:
        SmoothZoom(string confName);
        virtual ~SmoothZoom();

        inline void setTarget(int x, int y) { zoom_center_x = x; zoom_center_y = y; }
        void reset(int width, int height);
        void putRect(rect_t rect);
        rect_t tick();
};

#endif
