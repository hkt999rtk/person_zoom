#include "smooth_zoom.h"
#include "INIReader.h"
#include <iostream>
#include <boost/algorithm/string.hpp>
#include <math.h>

using namespace std;

static vector_t vec_normalize(vector_t v)
{
	vector_t new_vec;
	double d = sqrt(v.x * v.x + v.y * v.y);
	new_vec.x = v.x / d;
	new_vec.y = v.y / d;

	return new_vec;
}

object_t obj_move(env_t env, object_t obj, pos_t target)
{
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
	double v = DIST_ZERO(obj.v) + env.max_a; // estimate speed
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
		double r = max_v / DIST_ZERO(new_obj.v);
		new_obj.v.x *= r;
		new_obj.v.y *= r;
	}
	new_obj.pos.x = obj.pos.x + new_obj.v.x;
	new_obj.pos.y = obj.pos.y + new_obj.v.y;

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
    double max_a = reader.GetFloat("env", "max_accel", 0.0);
    double max_v = reader.GetFloat("env", "max_velocity", 0.0);
    double bt = reader.GetFloat("env", "border_tick", 0.0);

    clog << "ai_zoom environment" << endl;
    clog << "-  max_a: " << max_a << endl;
    clog << "-  max_v: " << max_v << endl;
    clog << "- b_tick: " << bt << endl;

    init_env(&env, max_a, max_v, bt);
    memset(&obj, 0, sizeof(obj));
}

SmoothZoom::SmoothZoom(double a, double v, double bt)
{
    init_env(&env, a, v, bt);
    memset(&obj, 0, sizeof(obj));
}

SmoothZoom::~SmoothZoom()
{
}

void SmoothZoom::reset(pos_t pos)
{
    setTarget(pos);
    memset(&obj, 0, sizeof(obj));
    obj.pos = pos;
}

pos_t SmoothZoom::tick()
{
    obj = obj_move(env, obj, target);
    return obj.pos;
}