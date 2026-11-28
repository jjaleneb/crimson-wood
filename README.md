# Crimson Wood

An ASCII-rendered 3D action RPG made in C++ with raylib. A knight of a fallen order, a crimson forest, and the Warden waiting in a ruined chapel.

## Play

**Windows:** download or clone this folder and double-click `ascii3d.exe`. Keep it next to the `.glb` files and the `sounds` folder.

**Mac:** install raylib (`brew install raylib`), then from this folder:

```
clang++ -std=c++17 -O2 ascii3d.cpp -o ascii3d $(pkg-config --cflags --libs raylib) && ./ascii3d
```

## Controls

WASD move, Shift run, Space attack, F block (raise it just in time to parry), Q dodge, X ash, C cast, Z lock on, R drink, E use, G horse, M map, P change view, arrow keys turn the camera (mouse too in first person).
