#!/bin/bash
g++ -std=c++17 tetris.cpp helper.cpp gfx.cpp game.cpp -o tetris_app.exe -lraylib -lopengl32 -lgdi32 -lwinmm
