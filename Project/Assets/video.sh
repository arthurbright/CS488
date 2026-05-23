# ../A4 animation.lua
# yes | ~/ffmpeg-7.0.2-amd64-static/ffmpeg -r 48 -i Frames/f_%4d.png -c:v libx264 -crf 0 -vf fps=48 -pix_fmt yuv420p Bright-594.mp4


for i in {1..300}; do
    ../A4 animation.lua
done
yes | ~/ffmpeg-7.0.2-amd64-static/ffmpeg -r 48 -i FinalFrames/f_%4d.png -c:v libx264 -crf 0 -vf fps=48 -pix_fmt yuv420p Bright-594.mp4


yes | ~/ffmpeg-7.0.2-amd64-static/ffmpeg -r 48 -i FinalFrames/f_%4d.png -c:v libx264 -crf 1 -vf fps=48 -pix_fmt yuv420p Bright-594-1.mp4