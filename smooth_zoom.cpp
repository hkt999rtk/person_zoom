#include "smooth_zoom.h"
#include "INIReader.h"
#include <iostream>
#include <boost/algorithm/string.hpp>
#include <math.h>

using namespace std;
#define SCALE_UNIT  512

SmoothZoom::SmoothZoom(string confName)
{
	INIReader reader(confName);
	if (reader.ParseError() < 0) {
        clog << "error: can't load " << confName << endl;
		exit(1);
    }
    avg_w = reader.GetInteger("env", "avg_w", 10);
    box_m_512 = reader.GetInteger("env", "box_m_512", 51);

    clog << "ai_zoom environment" << endl;
    clog << "-  avg_w: " << avg_w << endl;
    clog << "-  box_m: " << box_m_512 << endl;

    zoom_width = 0;
    zoom_height = 0;
    zoom_center_x = 0;
    zoom_center_y = 0;
    mode = MODE_MOVE;
}

SmoothZoom::~SmoothZoom()
{
}

void SmoothZoom::reset(int w, int h)
{
    setTarget(w/2, h/2);
    width = w;
    height = h;
    zoom_center_x = w/2;
    zoom_center_y = h/2;
    zoom_width = width;
    zoom_height = height;
}

void SmoothZoom::putRect(rect_t r)
{
    int capture_ratio_512 = SCALE_UNIT * width / height;
    int rect_ratio_512 = SCALE_UNIT * r.w / r.h;
    int w, h;

    if (rect_ratio_512 > capture_ratio_512) {
        w = r.w;
        h = SCALE_UNIT * w / capture_ratio_512;
    } else {
        h = r.h;
        w = h * capture_ratio_512 / SCALE_UNIT;
    }
    w = w * (SCALE_UNIT + box_m_512) / SCALE_UNIT;
    h = h * (SCALE_UNIT + box_m_512) / SCALE_UNIT;

    int cx = r.x + r.w / 2;
    int cy = r.y + r.h / 2;

    // average the center point
    zoom_center_x = (zoom_center_x * avg_w + cx)/(avg_w+1);
    zoom_center_y = (zoom_center_y * avg_w + cy)/(avg_w+1);
    zoom_width = (zoom_width * avg_w + w) / (avg_w + 1);
    zoom_height = (zoom_height * avg_w + h) / (avg_w + 1);
}

rect_t SmoothZoom::tick()
{
    rect_t rect;

    rect.x = zoom_center_x - zoom_width/2;
    rect.y = zoom_center_y - zoom_height/2;;

    rect.w = zoom_width;
    rect.h = zoom_height;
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
    //clog << "w: " << rect.w << ", h: " << rect.h << endl;

    return rect;
}
