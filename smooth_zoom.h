#ifndef SMOOTH_ZOOM_H_
#define SMOOTH_ZOOM_H_

#include <string>

// data structure
typedef struct _pos_t {
	double x;
	double y;
} pos_t;

typedef struct _env_t {
	double max_a; // max accel
	double max_v; // max velocity
	double bd; // break range
} env_t;

typedef struct _vector_t {
	double x;
	double y;
} vector_t;

typedef struct _object_t {
	pos_t pos;
	vector_t v;
} object_t;

typedef struct _rect_t {
    int x;
    int y;
    int w;
    int h;
} rect_t;

#define MAKE_VEC(v, p1, p2) v.x = p2.x - p1.x; v.y = p2.y - p1.y;

using namespace std;
class SmoothZoom {
    protected:
        env_t env;
        object_t obj;
        double avg_w;
        double box_m;

        int width; // capture width
        int height; // capture height

        pos_t zoomCenter;
        double zoom_width;
        double zoom_height;

    public:
        SmoothZoom(string confName);
        virtual ~SmoothZoom();

        inline void setTarget(pos_t pos) { zoomCenter = pos; }
        void reset(int width, int height);
        void putRect(rect_t rect);
        rect_t tick();
};

#endif
