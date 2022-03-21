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
    clog << "target: " << target.x << ", " << target.y << endl;
    clog << "obj(p): " << obj.pos.x << ", " << obj.pos.y << endl;
    clog << "obj(v): " << obj.v.x << ", " << obj.v.y << endl;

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
    clog << "update (x): " << obj.pos.x << ", v: " << new_obj.v.x << endl;
    clog << "update (y): " << obj.pos.y << ", v: " << new_obj.v.y << endl;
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
    avg_w = reader.GetFloat("env", "avg_w", 10.0);
    box_m = reader.GetFloat("env", "box", 0.1);

    clog << "ai_zoom environment" << endl;
    clog << "-  max_a: " << max_a << endl;
    clog << "-  max_v: " << max_v << endl;
    clog << "-     bt: " << bt << endl;

    init_env(&env, max_a, max_v, bt);
    obj.pos.x = 0;
    obj.pos.y = 0;
    obj.v.x = 0;
    obj.v.y = 0;

    zoom_width = 0.0;
    zoom_height = 0.0;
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
    zoomCenter = p;
}

void SmoothZoom::putRect(rect_t r)
{
    int cx = r.x + r.w / 2;
    int cy = r.y + r.h / 2;

    // average the center point
    zoomCenter.x = (zoomCenter.x * avg_w + r.x)/(avg_w+1.0);
    zoomCenter.y = (zoomCenter.y * avg_w + r.y)/(avg_w+1.0);

    double capture_ratio = (double)width / (double)height;
    double rect_ratio = (double)r.w / (double)r.h;
    double w, h;

    if (rect_ratio > capture_ratio) {
        w = (double)r.w;
        h = w / capture_ratio;
    } else {
        h = (double)r.h;
        w = h * capture_ratio;
    }
    w *= (1.0 + box_m);
    h *= (1.0 + box_m);
    zoom_width = (zoom_width * avg_w + w) / (avg_w + 1.0);
    zoom_height = (zoom_height * avg_w + h) / (avg_w + 1.0);
}

rect_t SmoothZoom::tick()
{
    rect_t rect;

    obj = obj_move(env, obj, zoomCenter);
    rect.x = obj.pos.x - zoom_width/2;
    rect.y = obj.pos.y - zoom_height/2;;

    rect.w = (int)zoom_width;
    rect.h = (int)zoom_height;
    if (rect.w > width)
        rect.w = width;
    if (rect.h > height)
        rect.h = height;

    // check boundary
    if (rect.x < 0) rect.x = 0;
    if (rect.y < 0) rect.y = 0;
    if (rect.x + rect.w > width) rect.x = width - rect.w;
    if (rect.y + rect.h > height) rect.y = height - rect.h;

    // make width, height even
    rect.w = (rect.w >> 1) << 1;
    rect.h = (rect.h >> 1) << 1;

    clog << "w: " << rect.w << ", h: " << rect.h << endl;

    return rect;
}