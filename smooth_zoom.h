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

#define DIST_ZERO(p) sqrt(p.x * p.x + p.y * p.y)
#define DIST_2P(p1, p2) sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y))
#define MAKE_VEC(v, p1, p2) v.x = p2.x - p1.x; v.y = p2.y - p1.y;

using namespace std;
class SmoothZoom {
    protected:
        env_t env;
        pos_t target;
        object_t obj;

    public:
        SmoothZoom(string confName);
        SmoothZoom(double a, double v, double bt);
        virtual ~SmoothZoom();

        inline void setTarget(pos_t pos) { target = pos; }
        void reset(pos_t pos);
        pos_t tick();
};

#endif
