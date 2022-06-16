#!/bin/sh
rm ./output/*.jpg
./build/person_zoom ./simple_walk1.mov
ffmpeg -i output/output-%04d.jpg -c:v libx264 -r 30 ./simple_walk1.mp4
rm ./output/*.jpg
./build/person_zoom ./simple_walk2.mov
ffmpeg -i output/output-%04d.jpg -c:v libx264 -r 30 ./simple_walk2.mp4
rm ./output/*.jpg
./build/person_zoom ./approach.mov
ffmpeg -i output/output-%04d.jpg -c:v libx264 -r 30 ./approach.mp4
rm ./output/*.jpg
./build/person_zoom ./approach_2person.mov
ffmpeg -i output/output-%04d.jpg -c:v libx264 -r 30 ./approach_2person.mp4
rm ./output/*.jpg

