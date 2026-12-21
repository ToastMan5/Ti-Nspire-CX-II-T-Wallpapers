<img width="320" height="700" alt="image" src="https://github.com/user-attachments/assets/6fd3c271-b6c0-4b30-9c30-661fac933f54" />


Draws your 320x240 image behind the Home screen (the Scratchpad / Documents screen and the app icons).
Makes the black panel and row backgrounds transparent. The selected row's blue highlight stays solid so you can still see where you are.
Switch wallpapers any time from a menu with no restart.

Requirements:
TI-Nspire CX II / CX II-T on OS 6.2.0.333
Ndless
Python 3 and Pillow to convert images

Convert your pictures on the computer:
pip install pillow 

python make_wallpaper.py a.jpg b.png c.jpg --dim 0.7 --outdir wallpapers

This writes wp1.bin.tns, wp2.bin.tns, ... into wallpapers/, numbered in the order you list the images. --dim 0.7 darkens them (0 to 1); --fit letterboxes instead of cropping to fill.

With the TI computer software, create a folder called wallpapers in Documents on the calculator and copy the wpN.bin.tns files into it. Copy wphome.tns into Documents.
The required files can be found in wallpapers.zip in Releases
Run Ndless, then run wphome. The first run installs the wallpaper patch, any runs after that opens a selection screen


