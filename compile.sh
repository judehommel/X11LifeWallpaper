#!/bin/bash

cd ~/Projects/wallpaper
gcc gl_background.c -o gl_background -lX11 -lGL -lGLU -lm
