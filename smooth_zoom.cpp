#include "smooth_zoom.h"
#include "INIReader.h"
#include <iostream>
#include <boost/algorithm/string.hpp>
#include <math.h>

using namespace std;

#define DIST_2P(p1, p2) sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y))
#define DIST_ZERO(p) sqrt(p.x * p.x + p.y * p.y)

static vector_t vec_normalize(vector_t v)
{
	vector_t new_vec;
    double value = v.x * v.x + v.y * v.y;
    if (value != 0.0) {
        double d = sqrt(v.x * v.x + v.y * v.y);
        new_vec.x = v.x / d;
        new_vec.y = v.y / d;
    } else {
        // special case
        new_vec.x = 1.0;
        new_vec.y = 0;
    }

	return new_vec;
}

object_t obj_move(env_t env, object_t obj, pos_t target)
{
    clog << "----------- head start ---------" << endl;
    clog << "target: " << target.x << "," << target.y << endl;
    clog << " obj(p): " << obj.pos.x << "," << obj.pos.y << endl;
    clog << " obj(v): " << obj.v.x << "," << obj.v.y << endl;

	// direction toward target
	vector_t tv;
	MAKE_VEC(tv, obj.pos, target);

	object_t new_obj;
	vector_t nv = vec_normalize(tv);

	if (obj.v.x == 0.0 && obj.v.y == 0.0) {
		new_obj.v.x = obj.v.x + nv.x * env.max_a;
		new_obj.v.y = obj.v.y + nv.y * env.max_a;
		new_obj.pos.x = obj.pos.x + obj.v.x;
		new_obj.pos.y = obj.pos.y + obj.v.y;
		return new_obj;
	}

	vector_t force;
	double v = DIST_ZERO(obj.v) + env.max_a;
	force.x = nv.x * v - obj.v.x;
	force.y = nv.y * v - obj.v.y;
	double fa = DIST_ZERO(force);

	double max_v = env.max_v;
	double delta = DIST_2P(obj.pos, target);
	if (delta < env.bd) {
		max_v = max_v * (delta / env.bd);
	}
	if (fa > env.max_a) {
		fa = env.max_a;
	}
	force = vec_normalize(force);
	new_obj.v.x = obj.v.x + force.x * fa;
	new_obj.v.y = obj.v.y + force.y * fa;
	if (DIST_ZERO(new_obj.v) > max_v) {
        double vec = DIST_ZERO(new_obj.v);
        if (vec != 0.0) {
            double r = max_v / vec;
            new_obj.v.x *= r;
            new_obj.v.y *= r;
        }
	}
    clog << "----------- dump start ---------" << endl;
    clog << "(normalized) nv: " << nv.x << "," << nv.y << endl;
    clog << "v: " << v << ", max_a: " << env.max_a << endl;
    clog << "force: " << force.x << ", " << force.y << endl;
    clog << "delta: " << delta << endl;
    clog << "env.bd: " << env.bd << endl;
    clog << "update (x): " << obj.pos.x << ", v:" << new_obj.v.x << endl;
    clog << "update (y): " << obj.pos.y << ", v:" << new_obj.v.y << endl;
	new_obj.pos.x = obj.pos.x + new_obj.v.x;
	new_obj.pos.y = obj.pos.y + new_obj.v.y;
    clog << "result (x): " << new_obj.pos.x << endl;
    clog << "result (y): " << new_obj.pos.y << endl;

	return new_obj;
}

void init_env(env_t *env, double max_a, double max_v, double bt)
{
	env->max_a = max_a;
	env->max_v = max_v;
	env->bd = env->max_v * bt + 0.5 * env->max_a * bt * bt;
}

SmoothZoom::SmoothZoom(string confName)
{
	INIReader reader(confName);
	if (reader.ParseError() < 0) {
        clog << "error: can't load " << confName << endl;
		exit(1);
    }
    double max_a = reader.GetFloat("env", "max_a", 0.0);
    double max_v = reader.GetFloat("env", "max_v", 0.0);
    double bt = reader.GetFloat("env", "bt", 0.0);

    clog << "ai_zoom environment" << endl;
    clog << "-  max_a: " << max_a << endl;
    clog << "-  max_v: " << max_v << endl;
    clog << "-     bt: " << bt << endl;

    init_env(&env, max_a, max_v, bt);
    obj.pos.x = 0;
    obj.pos.y = 0;
    obj.v.x = 0;
    obj.v.y = 0;
    zoomFactor = 1.0;
}

SmoothZoom::~SmoothZoom()
{
}

void SmoothZoom::reset(int w, int h)
{
    pos_t p;
    p.x = (double) w/2;
    p.y = (double) h/2;
    setTarget(p);
    obj.pos.x = 0;
    obj.pos.y = 0;
    obj.v.x = 0;
    obj.v.y = 0;
    obj.pos = p;
    width = w;
    height = h;
    zoomFactor = 0.5;
    zoomCenter = p;
}

void SmoothZoom::putRect(rect_t r)
{
    int cx = r.x + r.w / 2;
    int cy = r.y + r.h / 2;

    zoomCenter.x = (zoomCenter.x * 9 + r.x)/10.0;
    zoomCenter.y = (zoomCenter.y * 9 + r.y)/10.0;
}

rect_t SmoothZoom::tick()
{
    rect_t rect;

    obj = obj_move(env, obj, zoomCenter);
    if (zoomFactor <= 1.0) {
        rect.x = obj.pos.x;
        rect.y = obj.pos.y;

        rect.w = (int)(width * zoomFactor);
        rect.h = (int)(height * zoomFactor);
        rect.w = (rect.w >> 1) << 1; // make it even
        rect.h = (rect.h >> 1) << 1; // make it even
    } else {
        clog << "error: zoom > 1" << endl;
        memset(&rect, 0, sizeof(rect));
    }

    return rect;
}