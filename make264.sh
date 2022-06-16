#!/bin/sh
#ffmpeg -i 480p.mov  -f image2 -vcodec copy -bsf h264_mp4toannexb "h264/%04d.h264"
#ffmpeg -i pro2-2022-01-21.avi  -f image2 -vcodec copy -bsf h264_mp4toannexb "baseline_h264/%04d.h264"
#ffmpeg -i baseline_fox.mp4  -f image2 -vcodec copy -bsf h264_mp4toannexb "baseline_h264/%04d.h264"
ffmpeg -i baseline_fox.mp4  -f image2 -vcodec copy -bsf "baseline_h264/%04d.h264"

