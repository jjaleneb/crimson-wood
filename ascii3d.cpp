// moody night forest drawn as ascii, raylib + c++
// WASD move, SHIFT run, SPACE/click attack combo, F/right-click block (parry by raising it just in time), Q dodge, R/3 drink,
// X ash of war, C cast, V switch spell, Z/middle-click lock on (wheel switches), I/TAB inventory, R to get back up
// needs the models folder (knight.glb, trees, props, buildings, animals) and the sounds folder next to the program
// build (mac): clang++ -std=c++17 ascii3d.cpp -o ascii3d $(pkg-config --cflags --libs raylib)
// build (windows, raylib w64devkit): g++ ascii3d.cpp -o ascii3d.exe -lraylib -lopengl32 -lgdi32 -lwinmm

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

// lit shader: cold moonlight, faint sky fill, fog and low ground mist, lightning flash

const char* litVs = R"(
#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;
uniform mat4 mvp;
uniform mat4 matModel;
out vec3 fragPos;
out vec3 fragNormal;
out vec2 fragTexCoord;
void main() {
    fragPos = vec3(matModel * vec4(vertexPosition, 1.0));
    fragNormal = normalize(mat3(matModel) * vertexNormal);
    fragTexCoord = vertexTexCoord;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

// tiny 3x5 font for the fine cells: tom thumb, one row per byte, 5 bits wide (bit 4 is the left column)
// from the adafruit gfx conversion of the tom thumb font, with robey pointer's readability tweaks; the original licence:
//
// Copyright 1999 Brian J. Swetland
// Copyright 1999 Vassilii Khachaturov
// Portions (of vt100.c/vt100.h) copyright Dan Marks
// All rights reserved.
// Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
// following conditions are met:
// 1. Redistributions of source code must retain the above copyright notice, this list of conditions, and the following
//    disclaimer.
// 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions, and the following
//    disclaimer in the documentation and/or other materials provided with the distribution.
// 3. The name of the authors may not be used to endorse or promote products derived from this software without specific
//    prior written permission.
// THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
// THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
// AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
// HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
// OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//
// (the tilde is moved down to the middle so it reads as water)

const unsigned char tinyFont[95][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00},
    {0x08, 0x08, 0x08, 0x00, 0x08},
    {0x0a, 0x0a, 0x00, 0x00, 0x00},
    {0x0a, 0x0e, 0x0a, 0x0e, 0x0a},
    {0x06, 0x0c, 0x06, 0x0c, 0x04},
    {0x08, 0x02, 0x04, 0x08, 0x02},
    {0x0c, 0x0c, 0x0e, 0x0a, 0x06},
    {0x08, 0x08, 0x00, 0x00, 0x00},
    {0x04, 0x08, 0x08, 0x08, 0x04},
    {0x08, 0x04, 0x04, 0x04, 0x08},
    {0x0a, 0x04, 0x0a, 0x00, 0x00},
    {0x00, 0x04, 0x0e, 0x04, 0x00},
    {0x00, 0x00, 0x00, 0x04, 0x08},
    {0x00, 0x00, 0x0e, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x08},
    {0x02, 0x02, 0x04, 0x08, 0x08},
    {0x06, 0x0a, 0x0a, 0x0a, 0x0c},
    {0x04, 0x0c, 0x04, 0x04, 0x04},
    {0x0c, 0x02, 0x04, 0x08, 0x0e},
    {0x0c, 0x02, 0x04, 0x02, 0x0c},
    {0x0a, 0x0a, 0x0e, 0x02, 0x02},
    {0x0e, 0x08, 0x0c, 0x02, 0x0c},
    {0x06, 0x08, 0x0e, 0x0a, 0x0e},
    {0x0e, 0x02, 0x04, 0x08, 0x08},
    {0x0e, 0x0a, 0x0e, 0x0a, 0x0e},
    {0x0e, 0x0a, 0x0e, 0x02, 0x0c},
    {0x00, 0x08, 0x00, 0x08, 0x00},
    {0x00, 0x04, 0x00, 0x04, 0x08},
    {0x02, 0x04, 0x08, 0x04, 0x02},
    {0x00, 0x0e, 0x00, 0x0e, 0x00},
    {0x08, 0x04, 0x02, 0x04, 0x08},
    {0x0e, 0x02, 0x04, 0x00, 0x04},
    {0x04, 0x0a, 0x0e, 0x08, 0x06},
    {0x04, 0x0a, 0x0e, 0x0a, 0x0a},
    {0x0c, 0x0a, 0x0c, 0x0a, 0x0c},
    {0x06, 0x08, 0x08, 0x08, 0x06},
    {0x0c, 0x0a, 0x0a, 0x0a, 0x0c},
    {0x0e, 0x08, 0x0e, 0x08, 0x0e},
    {0x0e, 0x08, 0x0e, 0x08, 0x08},
    {0x06, 0x08, 0x0e, 0x0a, 0x06},
    {0x0a, 0x0a, 0x0e, 0x0a, 0x0a},
    {0x0e, 0x04, 0x04, 0x04, 0x0e},
    {0x02, 0x02, 0x02, 0x0a, 0x04},
    {0x0a, 0x0a, 0x0c, 0x0a, 0x0a},
    {0x08, 0x08, 0x08, 0x08, 0x0e},
    {0x0a, 0x0e, 0x0e, 0x0a, 0x0a},
    {0x0a, 0x0e, 0x0e, 0x0e, 0x0a},
    {0x04, 0x0a, 0x0a, 0x0a, 0x04},
    {0x0c, 0x0a, 0x0c, 0x08, 0x08},
    {0x04, 0x0a, 0x0a, 0x0e, 0x06},
    {0x0c, 0x0a, 0x0e, 0x0c, 0x0a},
    {0x06, 0x08, 0x04, 0x02, 0x0c},
    {0x0e, 0x04, 0x04, 0x04, 0x04},
    {0x0a, 0x0a, 0x0a, 0x0a, 0x06},
    {0x0a, 0x0a, 0x0a, 0x04, 0x04},
    {0x0a, 0x0a, 0x0e, 0x0e, 0x0a},
    {0x0a, 0x0a, 0x04, 0x0a, 0x0a},
    {0x0a, 0x0a, 0x04, 0x04, 0x04},
    {0x0e, 0x02, 0x04, 0x08, 0x0e},
    {0x0e, 0x08, 0x08, 0x08, 0x0e},
    {0x00, 0x08, 0x04, 0x02, 0x00},
    {0x0e, 0x02, 0x02, 0x02, 0x0e},
    {0x04, 0x0a, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x0e},
    {0x08, 0x04, 0x00, 0x00, 0x00},
    {0x00, 0x0c, 0x06, 0x0a, 0x0e},
    {0x08, 0x0c, 0x0a, 0x0a, 0x0c},
    {0x00, 0x06, 0x08, 0x08, 0x06},
    {0x02, 0x06, 0x0a, 0x0a, 0x06},
    {0x00, 0x06, 0x0a, 0x0c, 0x06},
    {0x02, 0x04, 0x0e, 0x04, 0x04},
    {0x06, 0x0a, 0x0e, 0x02, 0x04},
    {0x08, 0x0c, 0x0a, 0x0a, 0x0a},
    {0x08, 0x00, 0x08, 0x08, 0x08},
    {0x00, 0x02, 0x02, 0x0a, 0x04},
    {0x08, 0x0a, 0x0c, 0x0c, 0x0a},
    {0x0c, 0x04, 0x04, 0x04, 0x0e},
    {0x00, 0x0e, 0x0e, 0x0e, 0x0a},
    {0x00, 0x0c, 0x0a, 0x0a, 0x0a},
    {0x00, 0x04, 0x0a, 0x0a, 0x04},
    {0x0c, 0x0a, 0x0a, 0x0c, 0x08},
    {0x06, 0x0a, 0x0a, 0x06, 0x02},
    {0x00, 0x06, 0x08, 0x08, 0x08},
    {0x00, 0x06, 0x0c, 0x06, 0x0c},
    {0x04, 0x0e, 0x04, 0x04, 0x06},
    {0x00, 0x0a, 0x0a, 0x0a, 0x06},
    {0x00, 0x0a, 0x0a, 0x0e, 0x04},
    {0x00, 0x0a, 0x0e, 0x0e, 0x0e},
    {0x00, 0x0a, 0x04, 0x04, 0x0a},
    {0x0a, 0x0a, 0x06, 0x02, 0x04},
    {0x00, 0x0e, 0x06, 0x0c, 0x0e},
    {0x06, 0x04, 0x08, 0x04, 0x06},
    {0x08, 0x08, 0x00, 0x08, 0x08},
    {0x0c, 0x04, 0x02, 0x04, 0x0c},
    {0x00, 0x00, 0x06, 0x0c, 0x00}};

const char* litFs = R"(
#version 330
in vec3 fragPos;
in vec3 fragNormal;
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 viewPos;
uniform vec3 fogColor;
uniform float flash;
uniform float hitFlash;
uniform float specAmount;
uniform float groundMode;
uniform vec3 emissive;
uniform float daylight;
uniform float rim;
uniform vec4 itemLights[16];
uniform int itemLightCount;
uniform float matId;
uniform vec4 pools[12];
uniform int poolCount;
uniform sampler2D reflTex;
uniform float reflOn;
uniform vec2 screenRes;
uniform float timeNow;
uniform float rainNow;
uniform float selfLit;
uniform vec4 shelter;
uniform vec4 shafts[4];
uniform float masonry;
layout(location = 0) out vec4 finalColor;
layout(location = 1) out vec4 matOut;

// value noise for the forest floor, worked out from world position so it never tiles or blurs

float hash(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float vnoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), u.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), u.x), u.y);
}

float fbm(vec2 p) {
    float v = 0.0;
    float a = 0.5;

    for (int i = 0; i < 5; i++) {
        v += a * vnoise(p);
        p = p * 2.03 + vec2(17.1, 9.2);
        a *= 0.5;
    }

    return v;
}

// mud, moss and grass patches, fallen leaves, pebbles, and rain puddles in the hollows

vec3 forestFloor(vec2 xz, out float wet, out vec3 bumpN) {
    float big = fbm(xz * 0.07);
    float mid = fbm(xz * 0.45 + 3.0);
    float fine = vnoise(xz * 6.0);

    vec3 mud = vec3(0.13, 0.1, 0.07);
    vec3 moss = vec3(0.09, 0.21, 0.1);
    vec3 grass = vec3(0.12, 0.27, 0.13);
    vec3 col = mix(mud, moss, smoothstep(0.35, 0.6, mid));
    col = mix(col, grass, smoothstep(0.5, 0.75, big) * smoothstep(0.3, 0.7, mid));

    // leaf litter: scattered rusty and yellow-brown flecks

    float leaf = vnoise(xz * 5.5 + 11.0);
    float leaf2 = vnoise(xz * 7.3 - 5.0);
    col = mix(col, vec3(0.34, 0.15, 0.055), smoothstep(0.74, 0.82, leaf) * 0.9);
    col = mix(col, vec3(0.32, 0.26, 0.1), smoothstep(0.78, 0.86, leaf2) * 0.8);

    // pebbles: rare small light specks

    col = mix(col, vec3(0.32, 0.32, 0.3), step(0.955, vnoise(xz * 9.0 + 2.0)));
    col *= 0.7 + 0.6 * fine;

    // puddles sit where the big noise dips low

    wet = smoothstep(0.27, 0.23, big + (mid - 0.5) * 0.12);

    // the pools by the graces and the chapel: wobbly edges, and always full

    for (int i = 0; i < 12; i++) {
        if (i >= poolCount) break;

        float d = length(xz - pools[i].xy) / pools[i].z + (vnoise(xz * 0.8 + pools[i].w) - 0.5) * 0.35;
        wet = max(wet, smoothstep(1.0, 0.82, d));
    }
    col = mix(col, vec3(0.02, 0.025, 0.03), wet * 0.85);

    // bumps from the noise slope, flattened inside puddles

    float e = 0.15;
    float hx = fbm((xz + vec2(e, 0)) * 0.45 + 3.0) - mid;
    float hz = fbm((xz + vec2(0, e)) * 0.45 + 3.0) - mid;
    bumpN = normalize(vec3(-hx * 9.0, 1.0, -hz * 9.0) * vec3(1.0 - wet, 1.0, 1.0 - wet));
    return col;
}

void main() {
    vec3 n = normalize(fragNormal);
    float wet = 0.0;

    // baked texture from blender (stored as srgb, so bring it back to linear like the material colors)

    vec3 albedo = pow(texture(texture0, fragTexCoord).rgb, vec3(2.2)) * colDiffuse.rgb;

    // cut stone: staggered blocks with dark mortar lines, on walls only

    if (masonry > 0.5 && abs(n.y) < 0.7) {
        vec2 uv = abs(n.x) > abs(n.z) ? fragPos.zy : fragPos.xy;
        vec2 b = uv / vec2(0.75, 0.38);
        b.x += 0.5 * mod(floor(b.y), 2.0);
        vec2 f = fract(b);
        float mortar = clamp(step(f.x, 0.05) + step(f.y, 0.09), 0.0, 1.0);
        albedo *= mix(0.8 + 0.4 * hash(floor(b)), 0.35, mortar);
    }

    if (groundMode > 0.5) {
        vec3 bumpN;
        albedo = forestFloor(fragPos.xz, wet, bumpN);
        n = bumpN;
    }

    // moon low in the sky, cold blue light

    vec3 moonDir = normalize(vec3(-0.6, 0.55, -0.4));
    vec3 moonCol = vec3(0.55, 0.68, 0.95);
    float moon = max(dot(n, moonDir), 0.0);
    float sky = 0.5 + 0.5 * n.y;

    vec3 light = moonCol * moon * 1.2 + vec3(0.13, 0.17, 0.24) * sky + vec3(0.06);

    // by day the same sky is a dim grey overcast: about as bright as night, just a different colour

    vec3 dayLight = vec3(0.9, 0.82, 0.7) * moon * 0.55 + vec3(0.14, 0.15, 0.17) * sky + vec3(0.05);
    light = mix(light, dayLight, daylight);

    // darker near the ground, like the canopy is blocking light

    light *= mix(groundMode > 0.5 ? 0.8 : 0.55, 1.0, clamp(fragPos.y / 3.0, 0.0, 1.0));

    // under the chapel roof it's dim, except where light falls through the holes
    // (shelter: chapel x, z, on/off, roof height; the chapel door faces +z)

    if (shelter.z > 0.5 && fragPos.y < shelter.w) {
        vec2 l = vec2(fragPos.x - shelter.x, shelter.y - fragPos.z);
        bool inside = l.y < 10.0 ? (abs(l.x) < 8.05 && l.y > -17.45) : length(vec2(l.x, l.y - 10.0)) < 8.05;

        if (inside) {
            // follow the light back up to the roof and see if it came through a hole

            vec2 up = fragPos.xz + moonDir.xz / moonDir.y * (shelter.w - fragPos.y);
            float through = 0.0;

            for (int i = 0; i < 4; i++) {
                through = max(through, smoothstep(shafts[i].z, shafts[i].z * 0.7, length(up - shafts[i].xy)));
            }

            light *= mix(0.45, 1.25, through);
        }
    }

    // lightning lights everything from above

    light += vec3(0.75, 0.8, 1.0) * flash * (0.35 + 0.65 * sky);

    // pickups glow onto everything near them: red for flasks, orange for embers

    vec3 glowLight = vec3(0.0);

    for (int i = 0; i < 16; i++) {
        if (i >= itemLightCount) break;

        vec3 lp = itemLights[i].xyz + vec3(0.0, 0.45, 0.0);
        vec3 toL = lp - fragPos;
        float d2 = dot(toL, toL);
        float facing = max(dot(n, normalize(toL)), 0.0) * 0.7 + 0.3;
        float fall = facing / (1.0 + d2 * 1.2) * smoothstep(12.0, 5.0, d2);
        vec3 lc = itemLights[i].w > 1.5 ? vec3(1.0, 0.78, 0.32) : (itemLights[i].w > 0.5 ? vec3(1.0, 0.5, 0.12) : vec3(1.0, 0.14, 0.1));
        glowLight += lc * fall;
    }

    vec3 col = albedo * (light + glowLight * 2.8) * 3.3;

    // moonlight glinting off armor

    vec3 viewDir = normalize(viewPos - fragPos);
    float glint = pow(max(dot(reflect(-moonDir, n), viewDir), 0.0), 20.0);
    col += moonCol * glint * specAmount * (0.6 + 0.4 * dot(albedo, vec3(0.33)));

    // rim light and a little lift on fighters so their outline reads against the background

    float edge = pow(1.0 - max(dot(n, viewDir), 0.0), 2.5);
    col = col * (1.0 + rim * 0.7) + vec3(0.9, 0.88, 0.8) * edge * rim;

    // puddles mirror the moon and the lightning

    float puddleGlint = pow(max(dot(reflect(-moonDir, vec3(0, 1, 0)), viewDir), 0.0), 8.0);
    col += wet * (moonCol * (0.05 + 0.25 * puddleGlint) + vec3(0.6, 0.7, 0.9) * flash * 0.5);

    // puddles mirror the world: the scene rendered from under the ground, wobbled by ripples and rain rings

    if (groundMode > 0.5 && reflOn > 0.5 && wet > 0.05) {
        vec2 suv = gl_FragCoord.xy / screenRes;
        vec2 rip = (vec2(vnoise(fragPos.xz * 2.2 + vec2(timeNow * 0.7, 0.0)), vnoise(fragPos.xz * 2.2 + vec2(3.1, timeNow * 0.6))) - 0.5) * 0.014;

        // rain rings: every little patch of water gets a drop now and then, and a ring spreads out from it

        vec2 dropCell = floor(fragPos.xz * 1.6);
        vec2 inCell = fract(fragPos.xz * 1.6) - 0.5;
        float ringT = fract(timeNow * 0.9 + hash(dropCell));
        vec2 rel = inCell - (vec2(hash(dropCell + 3.7), hash(dropCell + 9.1)) - 0.5) * 0.6;
        float ring = smoothstep(0.06, 0.0, abs(length(rel) - ringT * 0.5)) * (1.0 - ringT) * rainNow;
        rip += normalize(rel + vec2(0.0001)) * ring * 0.02;

        vec3 refl = texture(reflTex, vec2(suv.x, 1.0 - suv.y) + rip).rgb;
        // the reflection was already fogged once when it was drawn, so it gets lifted back up; the water itself stays dark

        col = mix(col, refl * 2.4 + col * 0.15, smoothstep(0.05, 0.6, wet) * 0.9);
    }

    // distance fog plus mist that hugs the ground

    float dist = length(fragPos - viewPos);
    float fog = 1.0 - exp(-dist * 0.045);
    float mist = exp(-max(fragPos.y, 0.0) * 1.2) * clamp(dist / 25.0, 0.0, 1.0) * 0.55;
    float amount = clamp(fog + mist, 0.0, 1.0);

    vec3 result = mix(col, fogColor * (1.0 + flash * 2.0), amount);

    // self-lit things (pickups) shine through most of the fog

    result += emissive * (1.0 - amount * 0.5);

    // stained glass and candle flames: lit by their own colour

    result += albedo * selfLit * (1.0 - amount * 0.4);

    // struck fighters flash white for a moment

    finalColor = vec4(mix(result, vec3(1.0), hitFlash * 0.85), 1.0);

    // material buffer: which way the surface faces (up or wall), how fogged it is, and what it's made of;
    // puddles on the ground count as water

    float id = matId;

    if (groundMode > 0.5 && wet > 0.45) id = 12.0;

    matOut = vec4(n.y * 0.5 + 0.5, amount, id / 15.0, 1.0);
}
)";

// ascii pass: one glyph per cell by brightness, dim colored backing, dark vignette

const char* asciiFs = R"(
#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform sampler2D glyphs;
uniform vec2 resolution;
uniform float cellSize;
uniform float glyphCount;
uniform float atlasCount;
uniform float edgeThreshold;
uniform float impact;
uniform float presenceLow;
uniform float presenceHigh;
uniform float exposure;
uniform sampler2D matTex;
uniform sampler2D glyphLut;
uniform float useMat;
uniform sampler2D glyphsFine;
uniform float forceFine;

// what the surface at this point is made of (0 none), whether it faces up, and how deep in fog it is

vec3 matAt(vec2 p) {
    if (useMat < 0.5) return vec3(0.0, 0.5, 0.0);

    vec4 m = texture(matTex, vec2(p.x / resolution.x, 1.0 - p.y / resolution.y));
    return vec3(floor(m.b * 15.0 + 0.5), m.r, m.g);
}

// glyph tables: rows 0-31 are brightness ramps (material * 2, +1 for walls), rows 32-47 the 8 edge directions per material

float lutGlyph(int col, int row) {
    return floor(texelFetch(glyphLut, ivec2(col, row), 0).r * 255.0 + 0.5);
}

// average brightness of one character cell of size cs (4 taps so single pixels don't flicker the edges)

float cellLum(vec2 cellCenter, float cs) {
    vec2 q = vec2(cs * 0.25);
    vec3 c = vec3(0.0);
    c += texture(texture0, vec2((cellCenter.x - q.x) / resolution.x, 1.0 - (cellCenter.y - q.y) / resolution.y)).rgb;
    c += texture(texture0, vec2((cellCenter.x + q.x) / resolution.x, 1.0 - (cellCenter.y - q.y) / resolution.y)).rgb;
    c += texture(texture0, vec2((cellCenter.x - q.x) / resolution.x, 1.0 - (cellCenter.y + q.y) / resolution.y)).rgb;
    c += texture(texture0, vec2((cellCenter.x + q.x) / resolution.x, 1.0 - (cellCenter.y + q.y) / resolution.y)).rgb;
    return pow(dot(c * 0.25 * exposure, vec3(0.299, 0.587, 0.114)), 0.5);
}

// figures: you, aldric, enemies, horses, pickups, the peddler

bool isActor(float m) {
    return m == 5.0 || m == 6.0 || m == 7.0 || m == 10.0 || m == 11.0;
}

// one character cell of size cs: rgb is its colour, a is how bright it reads (for the impact frame)

vec4 shadeCell(vec2 screen, float cs, bool fine) {
    vec2 cell = floor(screen / cs);
    vec2 center = (cell + 0.5) * cs;
    vec2 uv = center / resolution;
    vec2 local = fract(screen / cs);

    vec3 col = texture(texture0, vec2(uv.x, 1.0 - uv.y)).rgb * exposure;
    float lum = cellLum(center, cs);

    // sobel across the neighbouring cells gives edge strength and direction (screen y points down)

    float l[9];

    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < 3; i++) {
            l[j * 3 + i] = cellLum(center + vec2(float(i - 1), float(j - 1)) * cs, cs);
        }
    }

    float gx = (l[2] + 2.0 * l[5] + l[8]) - (l[0] + 2.0 * l[3] + l[6]);
    float gy = (l[6] + 2.0 * l[7] + l[8]) - (l[0] + 2.0 * l[1] + l[2]);
    float strength = length(vec2(gx, gy));

    // difference of gaussians: this cell against its neighbourhood, keeps flat gradients from counting as edges

    float wide = 0.0;

    for (int k = 0; k < 9; k++) wide += l[k];

    float dog = abs(lum - wide / 9.0);

    float glyph;
    bool isEdge = strength > edgeThreshold && dog > 0.05 && lum > 0.2;

    // the material here; deep fog falls back to the plain ramp

    vec3 mc = matAt(center);
    float mid = mc.z > 0.75 ? 0.0 : mc.x;

    // where one material meets another (or the empty sky), that's a silhouette edge too

    float same[9];
    bool matEdge = false;

    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < 3; i++) {
            float o = matAt(center + vec2(float(i - 1), float(j - 1)) * cs).x;
            same[j * 3 + i] = abs(o - mc.x) < 0.5 ? 1.0 : 0.0;

            if (same[j * 3 + i] < 0.5 && (i == 1 || j == 1)) matEdge = true;
        }
    }

    // ground meeting grass or puddles is texture, not an outline

    if (mc.x == 1.0 || mc.x == 8.0 || mc.x == 12.0) matEdge = false;

    float ex = gx, ey = gy;

    if (!isEdge && matEdge && mid > 0.0 && lum > 0.15) {
        isEdge = true;
        ex = (same[2] + 2.0 * same[5] + same[8]) - (same[0] + 2.0 * same[3] + same[6]);
        ey = (same[6] + 2.0 * same[7] + same[8]) - (same[0] + 2.0 * same[1] + same[2]);
    }

    if (isEdge) {
        // 8 directions, each material draws its edges its own way: ( ) on cloth, _ | on stone, / \ on grass

        float a = atan(ey, ex);
        int bin = int(floor((a + 3.14159265) / 0.78539816 + 0.5)) % 8;
        glyph = lutGlyph(bin, 32 + int(mid));
    } else {
        // brightness picks from this material's own ramp, walls and flat tops read differently

        int level = int(clamp(pow(lum, 1.5), 0.0, 0.999) * 16.0);
        int row = int(mid) * 2 + (mc.y < 0.75 ? 1 : 0);
        glyph = lutGlyph(level, row);
    }

    // negative space: dark cells mostly stay empty, and the brighter a cell the likelier it shows a glyph,
    // so shadowed ground reads as scattered marks and anything lit stands out against black

    float h = fract(sin(dot(cell + (fine ? 0.37 : 0.0), vec2(12.9898, 78.233))) * 43758.5453);
    float presence = smoothstep(presenceLow, presenceHigh, lum);

    // figures stay dense against the sparse world

    bool actor = isActor(mid);

    if (actor && lum > 0.08) presence = 1.0;

    bool show = isEdge || h < presence;

    // fine cells use the tiny font, world cells the big one

    vec2 guv = vec2((glyph + local.x) / atlasCount, local.y);
    float shape = fine ? texture(glyphsFine, guv).r : texture(glyphs, guv).r;
    float mask = show && glyph > 0.5 ? shape : 0.0;

    // glyphs carry the scene colour, pushed brighter and a little more saturated

    // fine cells pack about twice the ink into the same space, so they're toned down to match

    vec3 ink = col * (isEdge ? 2.1 : 1.8) * (actor ? 1.45 : 1.0) * (fine ? 0.7 : 1.0);
    float grey = dot(ink, vec3(0.299, 0.587, 0.114));
    ink = max(mix(vec3(grey), ink, 1.25), 0.0);

    // almost black between the glyphs

    vec3 backing = col * 0.025;

    vec3 outCol = backing + ink * mask;
    return vec4(outCol, step(0.18, lum) * mask);
}

void main() {
    vec2 screen = vec2(fragTexCoord.x, 1.0 - fragTexCoord.y) * resolution;
    vec2 uv = screen / resolution;

    // a world cell holding any part of a figure splits into 2x2 fine cells, so figures read finer than the ground

    vec2 corner = floor(screen / cellSize) * cellSize;
    bool fine = forceFine > 0.5;

    for (int k = 0; k < 5; k++) {
        vec2 p = k < 4 ? corner + (vec2(float(k % 2), float(k / 2)) + 0.5) * cellSize * 0.5 : corner + cellSize * 0.5;
        vec3 m = matAt(p);

        if (m.z <= 0.75 && isActor(m.x)) fine = true;
    }

    vec4 shaded = shadeCell(screen, fine ? cellSize * 0.5 : cellSize, fine);
    vec3 outCol = shaded.rgb;

    // vignette pulls the eye to the middle

    float v = mix(0.35, 1.0, smoothstep(1.15, 0.35, length(uv - 0.5) * 1.6));
    outCol *= v;

    // impact frame: a hard white-on-black flash of the glyphs for a couple of frames when a blow lands

    if (impact > 0.0) outCol = mix(outCol, vec3(shaded.a), impact);

    finalColor = vec4(outCol, 1.0);
}
)";

// stand-in for raylib's batch shader inside the scene pass: same look, but writes nothing to the material buffer

const char* fxVs = R"(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec2 fragTexCoord;
out vec4 fragColor;
void main() {
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

const char* fxFs = R"(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
layout(location = 0) out vec4 finalColor;
layout(location = 1) out vec4 matOut;
void main() {
    finalColor = texture(texture0, fragTexCoord) * colDiffuse * fragColor;
    matOut = vec4(0.0);
}
)";

// bloom and haze: average a block of the scene down to a small texture; bright mode keeps only what glows

const char* downFs = R"(
#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 srcTexel;
uniform float threshold;
uniform float gain;
void main() {
    vec3 c = vec3(0.0);

    for (int j = -2; j < 2; j++) {
        for (int i = -2; i < 2; i++) c += texture(texture0, fragTexCoord + (vec2(i, j) + 0.5) * srcTexel).rgb;
    }

    c /= 16.0;
    c = max(c - vec3(threshold), 0.0) * gain;
    finalColor = vec4(c, 1.0);
}
)";

// separable gaussian, one direction per pass

const char* blurFs = R"(
#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 dir;
void main() {
    float w[5] = float[](0.227, 0.194, 0.121, 0.054, 0.016);
    vec3 c = texture(texture0, fragTexCoord).rgb * w[0];

    for (int i = 1; i < 5; i++) {
        c += texture(texture0, fragTexCoord + dir * float(i)).rgb * w[i];
        c += texture(texture0, fragTexCoord - dir * float(i)).rgb * w[i];
    }

    finalColor = vec4(c, 1.0);
}
)";

// 0 cypress, 1 leafy, 2 dead

struct Tree {
    Vector3 pos;
    float scale;
    float spin;
    int kind;
};

struct Prop {
    Vector3 pos;
    float scale;
    float spin;
    int kind;
};

struct Drop {
    Vector3 pos;
    float speed;
};

void useShader(Model& model, Shader shader) {
    for (int i = 0; i < model.materialCount; i++) {
        model.materials[i].shader = shader;
    }
}

// how wide each thing is at the knight's height, plus the knight's own width

const float playerRadius = 0.35f;
const float treeRadius[3] = {1.0f, 0.7f, 0.6f};
// ground props: 0 rock, 1 bush, 2 grass, 3 flowers, 4 fern, 5 mushrooms, 6 tall grass

const int propKinds = 7;
const float propRadius[propKinds] = {0.95f, 0.75f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

// how far away each prop kind is still worth drawing (the fog has swallowed it past this)

const float propCull[propKinds] = {70.0f, 60.0f, 38.0f, 34.0f, 42.0f, 28.0f, 42.0f};

// pickups: 0 health flask, 1 ember shard, 2 aldric's locket

struct Item {
    Vector3 pos;
    Vector3 vel;
    int kind;
    float age;
    bool taken;
};

// invisible round colliders along ruin walls, radius stored in scale

const int colliderKind = 99;

// the fog wall across the chapel arch: solid until the warden falls (you pass it with E, not by walking)

const int gateKind = 98;
bool gGateSolid = true;

// the chapel's solid parts, in its own blender space (x across, y from the door at -18 to the apse at +19):
// boxes are (x0, y0, x1, y1), circles are (x, y, r), and the apse wall is a half ring around (0, 10)

struct ChapelShape {
    Vector3 pos = {0, 0, 0};
    float yaw = 0;
    std::vector<Vector4> boxes;
    std::vector<Vector3> circles;
};

ChapelShape gChapel;

Vector2 chapelLocal(Vector3 p) {
    float c = cosf(gChapel.yaw * DEG2RAD);
    float s = sinf(gChapel.yaw * DEG2RAD);
    float dx = p.x - gChapel.pos.x;
    float dz = p.z - gChapel.pos.z;
    return {dx * c - dz * s, -(dx * s + dz * c)};
}

// inside the walls (pad widens it, so a negative pad keeps away from them)

bool insideChapel(Vector3 p, float pad = 0.0f) {
    Vector2 l = chapelLocal(p);

    if (l.y < 10.0f) return fabsf(l.x) < 8.0f + pad && l.y > -17.4f - pad;

    return Vector2Length({l.x, l.y - 10.0f}) < 8.0f + pad;
}

bool chapelSolid(Vector3 p, float pad) {
    Vector2 l = chapelLocal(p);

    if (fabsf(l.x) > 12.0f || l.y < -20.0f || l.y > 21.0f) return false;

    for (const auto& b : gChapel.boxes) {
        if (l.x > b.x - pad && l.x < b.z + pad && l.y > b.y - pad && l.y < b.w + pad) return true;
    }

    for (const auto& c : gChapel.circles) {
        if (Vector2Distance(l, {c.x, c.y}) < c.z + pad) return true;
    }

    // apse wall

    if (l.y > 10.0f - pad) {
        float r = Vector2Length({l.x, l.y - 10.0f});

        if (r > 8.0f - pad && r < 8.9f + pad) return true;
    }

    return false;
}

// huts, cabins, ruins and wells scattered through the wood
// each kind has its solid parts in its own blender space, like the chapel (the door side is -y)

enum StructKind { ST_HUT, ST_CABIN, ST_RUIN_HOUSE, ST_RUIN_TOWER, ST_WELL, ST_KINDS };

struct Placed {
    int kind;
    Vector3 pos;
    float yaw;
};

struct StructShape {
    std::vector<Vector4> boxes;
    std::vector<Vector3> circles;
    float reach;
};

std::vector<Placed> gPlaced;
StructShape gShapes[ST_KINDS];

Vector2 localOf(Vector3 p, Vector3 at, float yaw) {
    float c = cosf(yaw * DEG2RAD);
    float s = sinf(yaw * DEG2RAD);
    float dx = p.x - at.x;
    float dz = p.z - at.z;
    return {dx * c - dz * s, -(dx * s + dz * c)};
}

Vector3 worldOf(Vector3 at, float yaw, float x, float y) {
    float c = cosf(yaw * DEG2RAD);
    float s = sinf(yaw * DEG2RAD);
    float mz = -y;
    return {at.x + x * c + mz * s, 0, at.z - x * s + mz * c};
}

void buildShapes() {
    // hut: a ring of wall with the doorway left open

    for (int i = 0; i < 18; i++) {
        float a = (-60.0f + i * 300.0f / 17.0f) * DEG2RAD;
        gShapes[ST_HUT].circles.push_back({2.2f * cosf(a), 2.2f * sinf(a), 0.4f});
    }

    gShapes[ST_HUT].circles.push_back({1.4f, -2.7f, 0.45f});
    gShapes[ST_HUT].circles.push_back({0.6f, 0.6f, 0.5f});
    gShapes[ST_HUT].circles.push_back({1.3f, 1.3f, 0.3f});
    gShapes[ST_HUT].reach = 3.5f;

    // cabin: log walls with the doorway open, the chimney, the woodpile, and the furniture inside

    gShapes[ST_CABIN].boxes = {{-3.2f, 2.05f, 3.2f, 2.4f}, {-3.2f, -2.4f, -2.85f, 2.4f}, {2.85f, -2.4f, 3.2f, 2.4f},
                               {-3.2f, -2.4f, -0.8f, -2.05f}, {0.8f, -2.4f, 3.2f, -2.05f},
                               {3.1f, 0.4f, 4.0f, 1.4f}, {-2.4f, -3.4f, -1.4f, -2.6f}, {1.6f, -3.3f, 2.9f, -2.7f},
                               {-2.85f, 0.0f, -1.5f, 2.05f}, {-0.1f, 0.35f, 1.3f, 1.25f}, {2.3f, 0.1f, 2.85f, 1.7f}};
    gShapes[ST_CABIN].circles = {{-2.4f, -1.55f, 0.35f}};
    gShapes[ST_CABIN].reach = 5.0f;

    // roofless house: four walls, a doorway in the front one

    gShapes[ST_RUIN_HOUSE].boxes = {{-3.8f, -2.8f, -1.65f, -2.2f}, {-0.35f, -2.8f, 3.8f, -2.2f}, {-3.8f, 2.2f, 3.8f, 2.8f},
                                    {-3.8f, -2.8f, -3.2f, 2.8f}, {3.2f, -2.8f, 3.8f, 2.8f}};
    gShapes[ST_RUIN_HOUSE].reach = 5.0f;

    // tower: a ring of stone with a door at the front

    for (int i = 0; i < 20; i++) {
        float a = i * 2.0f * PI / 20.0f;

        if (fabsf(a - 1.5f * PI) < 0.3f) continue;

        gShapes[ST_RUIN_TOWER].circles.push_back({2.45f * cosf(a), 2.45f * sinf(a), 0.5f});
    }

    gShapes[ST_RUIN_TOWER].reach = 3.6f;

    // well

    gShapes[ST_WELL].circles = {{0, 0, 1.05f}};
    gShapes[ST_WELL].reach = 1.6f;
}

// which building you're standing inside, if any (-1 for none)

int insideStruct(Vector3 p) {
    for (int i = 0; i < (int)gPlaced.size(); i++) {
        const Placed& s = gPlaced[i];
        Vector2 l = localOf(p, s.pos, s.yaw);

        if (s.kind == ST_HUT && Vector2Length(l) < 2.1f) return i;
        if (s.kind == ST_CABIN && fabsf(l.x) < 2.9f && fabsf(l.y) < 2.1f) return i;
        if (s.kind == ST_RUIN_HOUSE && fabsf(l.x) < 3.3f && fabsf(l.y) < 2.3f) return i;
        if (s.kind == ST_RUIN_TOWER && Vector2Length(l) < 2.2f) return i;
    }

    return -1;
}

bool structSolid(Vector3 p, float pad) {
    for (const auto& s : gPlaced) {
        const StructShape& sh = gShapes[s.kind];

        if (fabsf(p.x - s.pos.x) > sh.reach + 1.0f || fabsf(p.z - s.pos.z) > sh.reach + 1.0f) continue;

        Vector2 l = localOf(p, s.pos, s.yaw);

        for (const auto& b : sh.boxes) {
            if (l.x > b.x - pad && l.x < b.z + pad && l.y > b.y - pad && l.y < b.w + pad) return true;
        }

        for (const auto& c : sh.circles) {
            if (Vector2Distance(l, {c.x, c.y}) < c.z + pad) return true;
        }
    }

    return false;
}

bool blockedAt(Vector3 pos, const std::vector<Tree>& trees, const std::vector<Prop>& props) {
    Vector2 p = {pos.x, pos.z};

    // the wood closes in at the edge of the world

    if (fabsf(pos.x) > 93.5f || fabsf(pos.z) > 93.5f) return true;
    if (chapelSolid(pos, playerRadius)) return true;
    if (structSolid(pos, playerRadius)) return true;

    for (const auto& t : trees) {
        float r = treeRadius[t.kind] * t.scale + playerRadius;

        if (Vector2Distance(p, {t.pos.x, t.pos.z}) < r) return true;
    }

    for (const auto& pr : props) {
        if (pr.kind == gateKind) {
            if (gGateSolid && Vector2Distance(p, {pr.pos.x, pr.pos.z}) < pr.scale + playerRadius) return true;

            continue;
        }

        if (pr.kind == colliderKind) {
            if (Vector2Distance(p, {pr.pos.x, pr.pos.z}) < pr.scale + playerRadius) return true;

            continue;
        }

        if (propRadius[pr.kind] <= 0) continue;

        float r = propRadius[pr.kind] * pr.scale + playerRadius;

        if (Vector2Distance(p, {pr.pos.x, pr.pos.z}) < r) return true;
    }

    return false;
}

float randf(float lo, float hi) {
    return lo + (hi - lo) * GetRandomValue(0, 10000) / 10000.0f;
}

float approach(float cur, float target, float rate, float dt) {
    return cur + (target - cur) * (1.0f - expf(-rate * dt));
}

// pose blending: raylib stores animation poses in model space, so we convert to bone-local
// transforms, blend there (so arms stay attached to a moving spine), then rebuild and apply

typedef std::vector<Transform> Pose;

struct Skeleton {
    int count = 0;
    const BoneInfo* bones = nullptr;
    std::vector<float> upperMask;
};

void sampleLocal(const Skeleton& sk, const ModelAnimation& a, float frame, Pose& out) {
    int f0 = (int)frame;
    float b = Clamp(frame - f0, 0.0f, 1.0f);
    f0 = ((f0 % a.keyframeCount) + a.keyframeCount) % a.keyframeCount;
    int f1 = (f0 + 1) % a.keyframeCount;

    Pose g(sk.count);

    for (int i = 0; i < sk.count; i++) {
        const Transform& p0 = a.keyframePoses[f0][i];
        const Transform& p1 = a.keyframePoses[f1][i];
        g[i].translation = Vector3Lerp(p0.translation, p1.translation, b);
        g[i].rotation = QuaternionSlerp(p0.rotation, p1.rotation, b);
        g[i].scale = Vector3Lerp(p0.scale, p1.scale, b);
    }

    out.resize(sk.count);

    for (int i = 0; i < sk.count; i++) {
        int p = sk.bones[i].parent;

        if (p < 0) {
            out[i] = g[i];
            continue;
        }

        Quaternion inv = QuaternionInvert(g[p].rotation);
        out[i].rotation = QuaternionMultiply(inv, g[i].rotation);
        out[i].translation = Vector3RotateByQuaternion(Vector3Subtract(g[i].translation, g[p].translation), inv);
        out[i].scale = g[i].scale;
    }
}

void blendPose(const Pose& a, const Pose& b, float w, Pose& out) {
    out.resize(a.size());
    w = Clamp(w, 0.0f, 1.0f);

    for (size_t i = 0; i < a.size(); i++) {
        out[i].translation = Vector3Lerp(a[i].translation, b[i].translation, w);
        out[i].rotation = QuaternionSlerp(a[i].rotation, b[i].rotation, w);
        out[i].scale = Vector3Lerp(a[i].scale, b[i].scale, w);
    }
}

// per-bone blend: mask says how much of the overlay each bone takes

void layerPose(Pose& base, const Pose& over, const std::vector<float>& mask, float w) {
    for (size_t i = 0; i < base.size(); i++) {
        float k = Clamp(mask[i] * w, 0.0f, 1.0f);

        if (k <= 0) continue;

        base[i].translation = Vector3Lerp(base[i].translation, over[i].translation, k);
        base[i].rotation = QuaternionSlerp(base[i].rotation, over[i].rotation, k);
    }
}

// rebuild model-space bones from the local pose and push them to the model through a one-frame animation

struct PoseOutput {
    Pose global;
    Transform* frame = nullptr;
    ModelAnimation anim = {};
};

void applyPose(const Skeleton& sk, const Pose& local, Model& model, PoseOutput& po) {
    po.global.resize(sk.count);

    for (int i = 0; i < sk.count; i++) {
        int p = sk.bones[i].parent;

        if (p < 0) {
            po.global[i] = local[i];
            continue;
        }

        const Transform& pg = po.global[p];
        po.global[i].rotation = QuaternionMultiply(pg.rotation, local[i].rotation);
        po.global[i].translation = Vector3Add(Vector3RotateByQuaternion(local[i].translation, pg.rotation), pg.translation);
        po.global[i].scale = local[i].scale;
    }

    po.frame = po.global.data();
    po.anim.boneCount = sk.count;
    po.anim.keyframeCount = 1;
    po.anim.keyframePoses = &po.frame;
    UpdateModelAnimation(model, po.anim, 0.0f);
}

// animation clips shared by everyone (same skeleton)

struct Clips {
    ModelAnimation* anims = nullptr;
    int count = 0;
    int idle = -1, walk = -1, run = -1, slash = -1, slash2 = -1, slash3 = -1, block = -1, roll = -1, hit = -1, death = -1;
    int ride = -1;
    int sitDown = -1, sit = -1;
    int drink = -1, spin = -1;
};

// frame data for the three-hit combo, in raylib's 60 frames per second
// active = blade can hurt, comboOpen = next hit can start, cancel = can roll out of the recovery

struct AttackData {
    int clip;
    float activeStart, activeEnd;
    float comboOpen;
    float cancel;
    float lungeFrame, lungeSpeed;
    float damage, knock, stamina;
    int trail;
};

enum Action { NONE, ATTACK, ROLL, HIT, DEAD, SKILL, DRINK, CAST };

struct Fighter {
    Model model;
    PoseOutput out;
    Pose lastPose, fadeFrom;
    float fadeTime = 1, fadeLen = 0.12f;

    Vector3 pos = {0, 0, 0};
    Vector3 vel = {0, 0, 0};
    float facing = 0;
    float hp = 100, maxHp = 100;
    float stamina = 100, maxStamina = 100, staminaDelay = 0;
    float damageScale = 1;
    Color tint = WHITE;
    bool isPlayer = false;

    Action action = NONE;
    float actionFrame = 0;
    int comboStep = 0;
    bool swingLanded = false;
    bool whooshed = false;
    float queued = 0;
    bool lunged = false;
    Vector3 rollDir = {0, 0, 1};
    float hitLen = 30;

    bool blocking = false;
    float blockWeight = 0;
    float blockHeld = 0;

    float gait = 0;
    float idleFrame = 0;

    Vector3 knock = {0, 0, 0};
    float flashTime = 0;

    // enemy brain

    float cooldown = 0;
    float strafeDir = 1, strafeTimer = 0;
    int comboLeft = 0;
    float blockTimer = 0;
    int reactedTo = -1;
    bool dropped = false;

    // what kind of foe: 0 knight, 1 bandit, 2 brute, 3 boss, 4 night rider

    int kind = 0;
    const char* name = "knight";
    float scale = 1;
    float speedMul = 1, animRate = 1, lungeMul = 1;
    float aggroRange = 22;
    Vector3 home = {0, 0, 0};
    int emberDrop = 3;

    // poise: heavy foes shrug off hits until enough damage piles up

    float poise = 0, poiseMax = 0;

    // delayed swings: hang at the top of the wind-up to bait an early roll

    float holdAt = -1, holdLeft = 0;
    bool slammed = false;
    int phase = 1;
    bool aggro = false;

    // focus points for the weapon skill, and a swing from the saddle

    float fp = 50, maxFp = 50;
    float mSwing = 0;
    float mSide = 1;
    unsigned int hitMask = 0;
    bool hidden = false;

    // fights on your side (a summoned ally)

    bool ally = false;

    // what the weapon in hand does: swing speed, reach, how hard it breaks poise, what it builds up

    float swingRate = 1, reachMul = 1, poiseMul = 1;
    float bleedBuild = 0, poisonBuild = 0;

    // status buildup on this fighter: bleed bursts at 100, poison sets in at 100 and ticks down

    float bleed = 0, poison = 0, poisonTime = 0, statusCalm = 0;

    // which clip a skill or spell plays, and which one it is

    int skillClip = -1;
    int skillKind = 0;
};

// you and your ally are one side, everyone else the other

bool team(const Fighter& f) {
    return f.isPlayer || f.ally;
}

Vector3 forwardOf(float facing) {
    return {sinf(facing * DEG2RAD), 0, cosf(facing * DEG2RAD)};
}

void turnToward(Fighter& f, Vector3 dir, float rate, float dt) {
    if (Vector3Length(dir) < 0.001f) return;

    float target = atan2f(dir.x, dir.z) * RAD2DEG;
    float diff = fmodf(target - f.facing + 540.0f, 360.0f) - 180.0f;
    f.facing += diff * fminf(1.0f, rate * dt);
}

// start a new action, crossfading from whatever pose the fighter is in right now

// load a recording and cut it into separate hits: each loud onset becomes its own sound
// (a file of twenty footsteps turns into twenty footstep variations); trims dead air at the start

std::vector<Sound> loadSlices(const char* path, float minGap, float maxLen, float rel, int maxCount, bool trimTail = true) {
    std::vector<Sound> out;

    if (!FileExists(path)) return out;

    Wave w = LoadWave(path);

    if (w.data == nullptr || w.frameCount == 0) return out;

    WaveFormat(&w, 44100, 16, 1);
    const short* x = (const short*)w.data;
    const int win = 441;
    int n = (int)w.frameCount / win;

    // loudness envelope in 10ms windows

    std::vector<float> env(n, 0.0f);
    float peak = 1.0f;

    for (int i = 0; i < n; i++) {
        int m = 0;

        for (int k = 0; k < win; k++) m = std::max(m, abs((int)x[i * win + k]));

        env[i] = (float)m;
        peak = fmaxf(peak, env[i]);
    }

    float thr = peak * rel;
    std::vector<int> onsets;
    int last = -100000;

    for (int i = 1; i < n; i++) {
        if (env[i] > thr && env[i - 1] <= thr && i - last >= (int)(minGap * 100)) {
            onsets.push_back(i);
            last = i;
        }
    }

    for (size_t k = 0; k < onsets.size() && (int)out.size() < maxCount; k++) {
        int o = onsets[k];
        int end = std::min(k + 1 < onsets.size() ? onsets[k + 1] - 1 : n, o + (int)(maxLen * 100));

        // stop once it's been quiet for a while

        if (trimTail) {
            int quiet = 0;

            for (int j = o + 3; j < end; j++) {
                quiet = env[j] < thr * 0.15f ? quiet + 1 : 0;

                if (quiet >= 12) {
                    end = j;
                    break;
                }
            }
        }

        int a = std::max(0, (o - 2) * win);
        int b = std::min((int)w.frameCount, end * win);

        if (b - a < win * 3) continue;

        // copy just this slice (copying the whole recording per slice was slow)

        Wave c = w;
        c.frameCount = (unsigned int)(b - a);
        c.data = MemAlloc((unsigned int)(c.frameCount * sizeof(short)));
        memcpy(c.data, x + a, c.frameCount * sizeof(short));

        // short fade out so a cut never clicks

        short* cx = (short*)c.data;
        int fadeN = std::min((int)c.frameCount, 441);

        for (int k = 0; k < fadeN; k++) cx[c.frameCount - 1 - k] = (short)(cx[c.frameCount - 1 - k] * (k / (float)fadeN));

        out.push_back(LoadSoundFromWave(c));
        UnloadWave(c);
    }

    if (out.empty()) out.push_back(LoadSoundFromWave(w));

    UnloadWave(w);
    return out;
}

// a second copy of an already-loaded model: its own vertex buffers (each one is skinned separately)
// but the same textures and materials, so the file isn't parsed and the textures aren't decoded again

void* dupBytes(const void* src, size_t n) {
    if (!src || n == 0) return nullptr;

    void* d = MemAlloc((unsigned int)n);
    memcpy(d, src, n);
    return d;
}

Model cloneModel(const Model& src) {
    Model m = src;
    m.meshes = (Mesh*)MemAlloc(sizeof(Mesh) * src.meshCount);

    for (int i = 0; i < src.meshCount; i++) {
        const Mesh& a = src.meshes[i];
        Mesh b = {};
        size_t v = (size_t)a.vertexCount;
        b.vertexCount = a.vertexCount;
        b.triangleCount = a.triangleCount;
        b.boneCount = a.boneCount;
        b.vertices = (float*)dupBytes(a.vertices, v * 3 * sizeof(float));
        b.texcoords = (float*)dupBytes(a.texcoords, v * 2 * sizeof(float));
        b.texcoords2 = (float*)dupBytes(a.texcoords2, v * 2 * sizeof(float));
        b.normals = (float*)dupBytes(a.normals, v * 3 * sizeof(float));
        b.tangents = (float*)dupBytes(a.tangents, v * 4 * sizeof(float));
        b.colors = (unsigned char*)dupBytes(a.colors, v * 4);
        b.indices = (unsigned short*)dupBytes(a.indices, (size_t)a.triangleCount * 3 * sizeof(unsigned short));
        b.boneIndices = (unsigned char*)dupBytes(a.boneIndices, v * 4);
        b.boneWeights = (float*)dupBytes(a.boneWeights, v * 4 * sizeof(float));
        b.animVertices = (float*)dupBytes(a.animVertices, v * 3 * sizeof(float));
        b.animNormals = (float*)dupBytes(a.animNormals, v * 3 * sizeof(float));
        UploadMesh(&b, true);
        m.meshes[i] = b;
    }

    return m;
}

// sound events: game code just says what happened and where; the main loop picks a sample and plays it

enum SfxId {
    S_STEP, S_CLANK, S_SWING, S_HIT_FLESH, S_HIT_ARMOR, S_BLOCK, S_PARRY, S_ROLL, S_LAND,
    S_GUARDBREAK, S_HURT, S_PLAYER_DEATH, S_SKILL, S_LOWSTAM,
    S_GRUNT, S_SHOUT, S_BRUTE_ROAR, S_BRUTE_WINDUP, S_ENEMY_DEATH, S_AGGRO,
    S_WARDEN_STEP, S_WARDEN_SWING, S_WARDEN_ROAR, S_SLAM, S_SHOCK, S_WARDEN_DEATH, S_SUMMON,
    S_HOOF, S_WHINNY, S_SNORT, S_BUCK, S_HJUMP, S_WHISTLE, S_RIDER_APPROACH, S_HORN,
    S_PICK_EMBER, S_PICK_FLASK, S_DRINK, S_CHEST, S_STAIN, S_FOG,
    S_GRACE_FOUND, S_SIT, S_STAND, S_LEVEL, S_REST,
    S_MENU_MOVE, S_MENU_SELECT, S_MENU_BACK, S_INV_OPEN, S_INV_CLOSE, S_YOU_DIED,
    S_COUNT
};

struct SfxEvent {
    int id;
    Vector3 pos;
    float vol;
    float pitch;
    bool ui;
};

std::vector<SfxEvent> gSfx;

void sfx(int id, Vector3 pos, float vol = 1.0f, float pitch = 1.0f) {
    gSfx.push_back({id, pos, vol, pitch, false});
}

// no distance or pan: menus, stings, and sounds that are yours

void sfxUi(int id, float vol = 1.0f, float pitch = 1.0f) {
    gSfx.push_back({id, {0, 0, 0}, vol, pitch, true});
}

void startAction(Fighter& f, Action a, float fade = 0.1f) {
    f.action = a;
    f.actionFrame = 0;
    f.swingLanded = false;
    f.lunged = false;
    f.slammed = false;
    f.whooshed = false;
    f.hitMask = 0;

    if (a == ROLL) {
        sfx(S_ROLL, f.pos, 0.9f);
        sfx(S_CLANK, f.pos, 0.5f);
    }

    if (a == SKILL) sfx(S_SKILL, f.pos, 1.0f);

    if (a == DEAD) sfx(S_LAND, f.pos, 0.9f, 0.75f / sqrtf(f.scale));
    f.queued = 0;
    f.fadeFrom = f.lastPose;
    f.fadeTime = 0;
    f.fadeLen = fade;
}

void endAction(Fighter& f) {
    f.action = NONE;
    f.comboStep = 0;
    f.fadeFrom = f.lastPose;
    f.fadeTime = 0;
    f.fadeLen = 0.2f;
}

bool spendStamina(Fighter& f, float amount) {
    if (f.stamina < amount * 0.5f) {
        if (f.isPlayer) sfxUi(S_LOWSTAM, 0.7f);

        return false;
    }

    f.stamina = fmaxf(0.0f, f.stamina - amount);
    f.staminaDelay = 0.8f;
    return true;
}

bool invulnerable(const Fighter& f) {
    return f.action == ROLL && f.actionFrame > 3 && f.actionFrame < 27;
}

const float walkSpeed = 2.6f;
const float runSpeed = 5.2f;
const float walkCycle = 1.63f;
const float runCycle = 3.4f;

// pick the pose for this frame: locomotion underneath, shield layered on the upper body, actions on top

void animateFighter(Fighter& f, const Skeleton& sk, const Clips& c, const AttackData* attacks, float dt) {
    ModelAnimation* A = c.anims;
    float speed = Vector3Length({f.vel.x, 0, f.vel.z}) / f.scale;

    // walk and run share one gait phase so blending between them never scissors the legs

    float cycle = speed < walkSpeed ? walkCycle : Lerp(walkCycle, runCycle, Clamp((speed - walkSpeed) / (runSpeed - walkSpeed), 0.0f, 1.0f));
    float lastGait = f.gait;
    f.gait = fmodf(f.gait + speed / cycle * dt, 1.0f);

    // a footfall each time a heel comes down (a quarter and three quarters through the cycle)

    if (speed > 0.4f && f.action == NONE) {
        for (float at : {0.25f, 0.75f}) {
            bool crossed = lastGait < f.gait ? (lastGait < at && f.gait >= at) : (lastGait < at || f.gait >= at);

            if (crossed) {
                float loud = Clamp(speed / runSpeed, 0.35f, 1.0f) * (f.isPlayer ? 1.0f : 0.8f) * f.scale;

                if (f.kind == 3) {
                    sfx(S_WARDEN_STEP, f.pos, 0.9f);
                } else {
                    sfx(S_STEP, f.pos, loud, 1.0f / sqrtf(f.scale));

                    if (GetRandomValue(0, 99) < 45) sfx(S_CLANK, f.pos, 0.35f * loud, 1.0f / f.scale);
                }
            }
        }
    }
    f.idleFrame = fmodf(f.idleFrame + dt * 60.0f, (float)(A[c.idle].keyframeCount - 1));

    Pose idle, walk, run, loco;
    sampleLocal(sk, A[c.idle], f.idleFrame, idle);
    sampleLocal(sk, A[c.walk], f.gait * (A[c.walk].keyframeCount - 1), walk);
    sampleLocal(sk, A[c.run], f.gait * (A[c.run].keyframeCount - 1), run);

    if (speed <= walkSpeed) {
        blendPose(idle, walk, speed / walkSpeed, loco);
    } else {
        blendPose(walk, run, (speed - walkSpeed) / (runSpeed - walkSpeed), loco);
    }

    // shield up: whole body when standing, upper body only while moving so the legs keep walking

    f.blockWeight = approach(f.blockWeight, f.blocking && f.action == NONE ? 1.0f : 0.0f, 16.0f, dt);

    if (f.blockWeight > 0.01f) {
        Pose guard;
        sampleLocal(sk, A[c.block], 0, guard);
        float still = 1.0f - Clamp(speed / walkSpeed, 0.0f, 1.0f);
        std::vector<float> mask(sk.count);

        for (int i = 0; i < sk.count; i++) mask[i] = fmaxf(sk.upperMask[i], still);

        layerPose(loco, guard, mask, f.blockWeight);
    }

    Pose result = loco;

    if (f.action != NONE) {
        int clip = c.idle;
        bool loop = false;

        if (f.action == ATTACK) clip = attacks[f.comboStep].clip;
        if (f.action == ROLL) clip = c.roll;
        if (f.action == HIT) clip = c.hit;
        if (f.action == DEAD) clip = c.death;
        if (f.action == SKILL) clip = f.skillClip >= 0 ? f.skillClip : (c.spin >= 0 ? c.spin : attacks[1].clip);
        if (f.action == DRINK) clip = c.drink;
        if (f.action == CAST) clip = f.skillClip >= 0 ? f.skillClip : attacks[2].clip;

        float len = (float)(A[clip].keyframeCount - 1);
        float rate = f.action == DEAD ? 1.0f : f.animRate;

        // heavy weapons swing slower, light ones quicker

        if (f.action == ATTACK) rate *= f.swingRate;

        // a delayed swing creeps through the top of its wind-up before it comes down

        if (f.action == ATTACK && f.holdLeft > 0 && f.actionFrame >= f.holdAt) {
            f.holdLeft -= dt;
            rate *= 0.05f;
        }

        f.actionFrame += dt * 60.0f * rate * (f.action == HIT ? 30.0f / f.hitLen : 1.0f);

        if (f.action == DEAD) f.actionFrame = fminf(f.actionFrame, len);

        if (!loop && f.action != DEAD && f.actionFrame >= len) {
            endAction(f);
        } else {
            sampleLocal(sk, A[clip], fminf(f.actionFrame, len), result);
        }
    }

    // crossfade from the previous pose whenever the action changed

    if (f.fadeTime < f.fadeLen && f.fadeFrom.size() == result.size()) {
        f.fadeTime += dt;
        float w = Clamp(f.fadeTime / f.fadeLen, 0.0f, 1.0f);
        w = w * w * (3 - 2 * w);
        Pose mixed;
        blendPose(f.fadeFrom, result, w, mixed);
        result = mixed;
    }

    f.lastPose = result;
    applyPose(sk, result, f.model, f.out);
}

// living fighters block each other

bool fighterBlocked(Vector3 pos, const Fighter* self, const std::vector<Fighter*>& all) {
    for (const Fighter* o : all) {
        if (o == self || o->action == DEAD) continue;

        if (Vector2Distance({pos.x, pos.z}, {o->pos.x, o->pos.z}) < 0.475f * (self->scale + o->scale)) return true;
    }

    return false;
}

// move with sliding, against trees, rocks, bushes and other fighters

void moveFighter(Fighter& f, Vector3 delta, const std::vector<Tree>& trees, const std::vector<Prop>& props, const std::vector<Fighter*>& all) {
    Vector3 next = Vector3Add(f.pos, delta);
    Vector3 onlyX = {f.pos.x + delta.x, f.pos.y, f.pos.z};
    Vector3 onlyZ = {f.pos.x, f.pos.y, f.pos.z + delta.z};

    auto clear = [&](Vector3 p) { return !blockedAt(p, trees, props) && !fighterBlocked(p, &f, all); };

    // already wedged in something (a rock grown round you, say): let it walk out

    if (blockedAt(f.pos, trees, props)) {
        f.pos = next;
        return;
    }

    if (clear(next)) {
        f.pos = next;
        return;
    }

    if (delta.x != 0 && clear(onlyX)) {
        f.pos = onlyX;
        f.vel.z *= 0.5f;
        return;
    }

    if (delta.z != 0 && clear(onlyZ)) {
        f.pos = onlyZ;
        f.vel.x *= 0.5f;
        return;
    }

    // still stuck: feel round the obstacle, trying ever wider angles either side

    for (float deg : {35.0f, -35.0f, 70.0f, -70.0f, 105.0f, -105.0f}) {
        float a = deg * DEG2RAD;
        Vector3 d = {delta.x * cosf(a) + delta.z * sinf(a), 0, -delta.x * sinf(a) + delta.z * cosf(a)};
        Vector3 p = Vector3Add(f.pos, Vector3Scale(d, 0.85f));

        if (clear(p)) {
            f.pos = p;
            return;
        }
    }

    f.vel = Vector3Scale(f.vel, 0.5f);
}

// wild horses: graze and wander, spook if you rush them, can be broken in and ridden

enum HorseState { H_GRAZE, H_WANDER, H_FLEE, H_TAMING, H_TAME, H_RIDDEN };

struct Horse {
    Model model;
    PoseOutput out;
    Vector3 pos = {0, 0, 0};
    Vector3 vel = {0, 0, 0};
    Vector3 home = {0, 0, 0};
    Vector3 target = {0, 0, 0};
    float facing = 0;
    HorseState state = H_GRAZE;
    bool tamed = false;
    bool called = false;
    bool grazing = true;
    float timer = 0;
    float fear = 0;
    float stamina = 100;
    float gait = 0, idleFrame = 0, grazeFrame = 0, buckFrame = 0;
    float grazeW = 0, buckW = 0;
    float vy = 0;
    int jumps = 0;
    Color tint = WHITE;
    const char* name = "wild horse";
};

struct HorseClips {
    ModelAnimation* anims = nullptr;
    int count = 0;
    int idle = -1, walk = -1, gallop = -1, graze = -1, buck = -1;
};

const float horseScale = 1.1f;
const float horseWalk = 2.4f;
const float horseGallop = 10.5f;

// how far the body travels per animation cycle, so hooves don't skate

const float horseWalkStride = 1.45f;
const float horseGallopStride = 4.2f;

// turn a facing angle (degrees) toward a direction

float turnAngle(float facing, Vector3 dir, float rate, float dt) {
    if (Vector3Length(dir) < 0.001f) return facing;

    float target = atan2f(dir.x, dir.z) * RAD2DEG;
    float diff = fmodf(target - facing + 540.0f, 360.0f) - 180.0f;
    return facing + diff * fminf(1.0f, rate * dt);
}

// idle, walk and gallop blended by speed, with grazing and bucking laid over the top

void animateHorse(Horse& h, const Skeleton& sk, const HorseClips& c, float dt) {
    ModelAnimation* A = c.anims;
    float speed = Vector3Length({h.vel.x, 0, h.vel.z});
    float fast = Clamp((speed - 2.5f) / 4.5f, 0.0f, 1.0f);
    float stride = Lerp(horseWalkStride, horseGallopStride, fast) * horseScale;

    float lastGait = h.gait;
    h.gait = fmodf(h.gait + speed / stride * dt, 1.0f);

    if (speed > 0.3f && fast < 0.5f) {
        // a slow walk lands each hoof on its own; any quicker and the diagonal pairs land together

        const float walkBeats[4] = {0.0f, 0.25f, 0.5f, 0.75f};
        int beats = speed < 1.8f ? 4 : 2;

        for (int k = 0; k < 4; k += 4 / beats) {
            float at = walkBeats[k];
            bool crossed = lastGait <= h.gait ? (lastGait < at && h.gait >= at) : (lastGait < at || h.gait >= at);

            if (crossed && h.pos.y < 0.05f) sfx(S_HOOF, h.pos, Clamp(0.4f + speed / 10.0f, 0.4f, 1.0f), 0.95f + 0.04f * k);
        }
    }
    h.idleFrame = fmodf(h.idleFrame + dt * 60.0f, (float)(A[c.idle].keyframeCount - 1));
    h.grazeFrame = fmodf(h.grazeFrame + dt * 60.0f, (float)(A[c.graze].keyframeCount - 1));

    Pose idle, walk, gallop, loco;
    sampleLocal(sk, A[c.idle], h.idleFrame, idle);
    sampleLocal(sk, A[c.walk], h.gait * (A[c.walk].keyframeCount - 1), walk);
    sampleLocal(sk, A[c.gallop], h.gait * (A[c.gallop].keyframeCount - 1), gallop);

    Pose moving;
    blendPose(walk, gallop, fast, moving);
    blendPose(idle, moving, Clamp(speed / 1.2f, 0.0f, 1.0f), loco);

    // head down in the grass when standing still

    bool wantGraze = (h.state == H_GRAZE || (h.state == H_TAME && h.grazing)) && speed < 0.3f;
    h.grazeW = approach(h.grazeW, wantGraze ? 1.0f : 0.0f, 2.5f, dt);

    if (h.grazeW > 0.01f) {
        Pose graze;
        sampleLocal(sk, A[c.graze], h.grazeFrame, graze);
        Pose mixed;
        blendPose(loco, graze, h.grazeW, mixed);
        loco = mixed;
    }

    // rearing and kicking while someone tries to break it

    h.buckW = approach(h.buckW, h.state == H_TAMING ? 1.0f : 0.0f, 8.0f, dt);

    if (h.buckW > 0.01f) {
        Pose buck;
        sampleLocal(sk, A[c.buck], h.buckFrame, buck);
        Pose mixed;
        blendPose(loco, buck, h.buckW, mixed);
        loco = mixed;
    }

    applyPose(sk, loco, h.model, h.out);
}

// the body is long, so check the chest, middle and rump against trees and rocks

bool horseBlocked(Vector3 pos, float facing, const std::vector<Tree>& trees, const std::vector<Prop>& props) {
    Vector3 fwd = forwardOf(facing);

    return blockedAt(pos, trees, props) || blockedAt(Vector3Add(pos, Vector3Scale(fwd, 1.0f)), trees, props) ||
           blockedAt(Vector3Add(pos, Vector3Scale(fwd, -0.9f)), trees, props);
}

// returns false if the horse ran into something

bool moveHorse(Horse& h, Vector3 delta, const std::vector<Tree>& trees, const std::vector<Prop>& props) {
    Vector3 next = Vector3Add(h.pos, delta);

    // already wedged against something: let it walk out

    if (horseBlocked(h.pos, h.facing, trees, props)) {
        h.pos = next;
        return true;
    }

    Vector3 onlyX = {h.pos.x + delta.x, h.pos.y, h.pos.z};
    Vector3 onlyZ = {h.pos.x, h.pos.y, h.pos.z + delta.z};

    if (!horseBlocked(next, h.facing, trees, props)) {
        h.pos = next;
        return true;
    }

    if (delta.x != 0 && !horseBlocked(onlyX, h.facing, trees, props)) {
        h.pos = onlyX;
        return true;
    }

    if (delta.z != 0 && !horseBlocked(onlyZ, h.facing, trees, props)) {
        h.pos = onlyZ;
        return true;
    }

    // feel round it: try angled steps either side and turn the horse toward whichever is free

    float len = Vector3Length(delta);

    if (len > 0.0001f) {
        for (float deg : {30.0f, -30.0f, 60.0f, -60.0f, 95.0f, -95.0f, 135.0f, -135.0f}) {
            float a = deg * DEG2RAD;
            Vector3 d = {delta.x * cosf(a) + delta.z * sinf(a), 0, -delta.x * sinf(a) + delta.z * cosf(a)};
            float face = atan2f(d.x, d.z) * RAD2DEG;
            Vector3 p = Vector3Add(h.pos, Vector3Scale(d, 0.8f));

            if (!horseBlocked(p, face, trees, props)) {
                h.pos = p;
                float diff = fmodf(face - h.facing + 540.0f, 360.0f) - 180.0f;
                h.facing += diff * 0.25f;
                return true;
            }
        }
    }

    return false;
}

// nearest point on the horse's body line (rump to chest) to some spot

Vector3 closestOnHorse(const Horse& h, Vector3 p) {
    Vector3 fwd = forwardOf(h.facing);
    Vector3 a = Vector3Add(h.pos, Vector3Scale(fwd, -0.9f));
    Vector3 ab = Vector3Scale(fwd, 1.9f);
    float t = Clamp(Vector3DotProduct(Vector3Subtract(p, a), ab) / Vector3DotProduct(ab, ab), 0.0f, 1.0f);
    return Vector3Add(a, Vector3Scale(ab, t));
}

// sparks for blocks and parries

struct Spark {
    Vector3 pos, vel;
    float life;
};

void burst(std::vector<Spark>& sparks, Vector3 at, int n, float power) {
    for (int i = 0; i < n; i++) {
        Vector3 v = {randf(-1, 1), randf(0.2f, 1.2f), randf(-1, 1)};
        sparks.push_back({at, Vector3Scale(Vector3Normalize(v), randf(2.0f, 6.0f) * power), randf(0.15f, 0.35f)});
    }
}

// combat feedback shared across the frame

struct Juice {
    float hitstop = 0;
    float shake = 0;
    float impact = 0;
    const char* banner = nullptr;
    float bannerTime = 0;
    const char* toast = nullptr;
    float toastTime = 0;
};

void stagger(Fighter& t, Vector3 dir, float knock, float len) {
    t.knock = Vector3Scale(dir, knock);
    t.hitLen = len;
    t.blocking = false;
    t.comboLeft = 0;
    startAction(t, HIT, 0.05f);
}

// a clean hit: damage and a flash, then the target flinches, falls, or (if it has poise left) shrugs it off

void landHit(Fighter& t, Vector3 dir, float damage, float knock, float staggerLen, Juice& juice, float poiseDmg = -1) {
    // plate rings, leather and phantoms thud

    bool plate = t.kind == 0 || t.kind == 2 || t.kind == 3 || t.kind == 4;
    sfx(plate ? S_HIT_ARMOR : S_HIT_FLESH, t.pos, 1.0f, 1.0f / sqrtf(t.scale));

    if (t.isPlayer) sfx(S_CLANK, t.pos, 0.6f);

    t.hp -= damage;

    // voices: you grunt or cry out, foes grunt now and then and groan when they fall

    if (t.isPlayer) {
        sfxUi(t.hp <= 0 ? S_PLAYER_DEATH : S_HURT, 0.9f);
    } else if (t.hp <= 0) {
        sfx(t.kind == 3 ? S_WARDEN_DEATH : S_ENEMY_DEATH, t.pos, 1.0f, 1.0f / sqrtf(t.scale));
    } else if (GetRandomValue(0, 99) < 40) {
        if (t.kind == 1) sfx(S_SHOUT, t.pos, 0.8f, 1.1f);
        else if (t.kind == 2) sfx(S_GRUNT, t.pos, 1.0f, 0.7f);
        else if (t.kind == 3) sfx(S_GRUNT, t.pos, 1.0f, 0.55f);
        else sfx(S_GRUNT, t.pos, 0.9f, t.kind == 5 ? 1.25f : 1.0f);
    }
    t.flashTime = 0.12f;

    bool killed = t.hp <= 0;

    if (killed) {
        t.knock = Vector3Scale(dir, knock * 1.3f / t.scale);
        t.blocking = false;
        startAction(t, DEAD, 0.05f);
    } else if (t.poiseMax > 0) {
        t.poise += poiseDmg >= 0 ? poiseDmg : damage;

        if (t.poise >= t.poiseMax) {
            t.poise = 0;
            t.holdLeft = 0;
            stagger(t, dir, knock / t.scale, staggerLen * 1.4f);
        } else {
            t.knock = Vector3Add(t.knock, Vector3Scale(dir, 0.6f));
        }
    } else {
        turnToward(t, Vector3Negate(dir), 1000.0f, 1.0f);
        stagger(t, dir, knock, staggerLen);
    }

    juice.hitstop = fmaxf(juice.hitstop, killed ? 0.13f : 0.07f);
    juice.shake = fmaxf(juice.shake, killed ? 0.3f : 0.18f);
    juice.impact = killed ? 0.07f : 0.04f;
}

// bleed and poison build up with each hit; bleed bursts for a chunk of health, poison sets in and ticks

void addStatus(Fighter& t, float bleedAmt, float poisonAmt, Juice& juice, std::vector<Spark>& sparks) {
    if (t.action == DEAD || (bleedAmt <= 0 && poisonAmt <= 0)) return;

    t.statusCalm = 2.5f;

    if (bleedAmt > 0) {
        t.bleed += bleedAmt;

        if (t.bleed >= 100.0f) {
            t.bleed = 0;

            // big foes lose a smaller share

            float share = (t.kind == 3 || t.kind == 4) ? 0.06f : (t.isPlayer ? 0.15f : 0.12f);
            float dmg = t.maxHp * share + (t.isPlayer ? 10.0f : 25.0f);
            t.hp -= dmg;
            t.flashTime = 0.18f;
            sfx(S_HIT_FLESH, t.pos, 1.0f, 0.6f);
            sfx(S_SHOCK, t.pos, 0.45f, 1.6f);
            burst(sparks, Vector3Add(t.pos, {0, 1.3f * t.scale, 0}), 34, 1.3f);
            juice.shake = fmaxf(juice.shake, 0.25f);
            juice.hitstop = fmaxf(juice.hitstop, 0.08f);
            juice.banner = "BLOOD LOSS";
            juice.bannerTime = 0.9f;

            if (t.hp <= 0) {
                t.blocking = false;
                startAction(t, DEAD, 0.05f);
            }
        }
    }

    if (poisonAmt > 0 && t.poisonTime <= 0) {
        t.poison += poisonAmt;

        if (t.poison >= 100.0f) {
            t.poison = 0;
            t.poisonTime = 18.0f;
            sfx(S_HURT, t.pos, t.isPlayer ? 0.7f : 0.0f, 0.8f);

            if (t.isPlayer) {
                juice.banner = "POISONED";
                juice.bannerTime = 0.9f;
            }
        }
    }
}

// buildup drains away once the hits stop, poison eats health while it lasts

void tickStatus(Fighter& f, float dt) {
    if (f.action == DEAD || f.hidden) {
        f.bleed = f.poison = f.poisonTime = 0;
        return;
    }

    f.statusCalm -= dt;

    if (f.statusCalm <= 0) {
        f.bleed = fmaxf(0.0f, f.bleed - 8.0f * dt);
        f.poison = fmaxf(0.0f, f.poison - 6.0f * dt);
    }

    if (f.poisonTime > 0) {
        f.poisonTime -= dt;
        float per = f.isPlayer ? 2.5f : (f.kind == 3 || f.kind == 4 ? 3.0f + f.maxHp * 0.002f : 2.5f + f.maxHp * 0.01f);
        f.hp -= per * dt;

        if (f.hp <= 0) {
            f.blocking = false;
            startAction(f, DEAD, 0.05f);
        }
    }
}

// if the attacker's blade is in its active frames, hit whoever is in front and in reach

void resolveSwing(Fighter& attacker, const AttackData* attacks, std::vector<Fighter*>& targets, Juice& juice, std::vector<Spark>& sparks) {
    if (attacker.action != ATTACK) return;

    const AttackData& atk = attacks[attacker.comboStep];

    // the whoosh comes just before the blade arrives

    if (!attacker.whooshed && attacker.actionFrame >= atk.activeStart - 4) {
        attacker.whooshed = true;
        if (attacker.kind == 3) sfx(S_WARDEN_SWING, attacker.pos, 1.0f);
        else sfx(S_SWING, attacker.pos, attacker.comboStep == 2 ? 1.0f : 0.85f, (attacker.comboStep == 2 ? 0.85f : 1.0f) / sqrtf(attacker.scale));
    }

    if (attacker.swingLanded) return;

    if (attacker.actionFrame < atk.activeStart || attacker.actionFrame > atk.activeEnd) return;

    Vector3 fwd = forwardOf(attacker.facing);
    float reach = (attacker.comboStep == 2 ? 2.6f : 2.2f) * attacker.scale * attacker.reachMul;

    for (Fighter* t : targets) {
        if (t == &attacker || t->action == DEAD || t->hidden) continue;
        if (team(*t) == team(attacker)) continue;
        if (invulnerable(*t)) continue;

        Vector3 to = Vector3Subtract(t->pos, attacker.pos);
        to.y = 0;
        float dist = Vector3Length(to);

        if (dist > reach + (t->scale - 1.0f) * 0.6f) continue;

        Vector3 dir = dist > 0.01f ? Vector3Scale(to, 1.0f / dist) : fwd;

        if (Vector3DotProduct(fwd, dir) < 0.3f) continue;

        attacker.swingLanded = true;

        float damage = atk.damage * attacker.damageScale;
        bool facingAttacker = Vector3DotProduct(forwardOf(t->facing), Vector3Negate(dir)) > 0.3f;
        Vector3 shieldPos = Vector3Add(t->pos, Vector3Add(Vector3Scale(forwardOf(t->facing), 0.45f * t->scale), {0, 1.25f * t->scale, 0}));

        // shield up and facing the blow: a fresh block is a parry, otherwise it costs stamina

        if (t->blockWeight > 0.5f && facingAttacker) {
            bool finisher = attacker.comboStep == 2;

            if (t->blockHeld < 0.2f && !finisher) {
                sfx(S_PARRY, shieldPos, 1.0f);
                burst(sparks, shieldPos, 26, 1.4f);
                stagger(attacker, Vector3Negate(dir), 3.0f, 55);
                juice.hitstop = 0.14f;
                juice.shake = 0.25f;
                juice.impact = 0.06f;

                if (t->isPlayer) {
                    juice.banner = "PARRY";
                    juice.bannerTime = 0.8f;
                }

                return;
            }

            float cost = damage * 1.4f * (finisher ? 1.8f : 1.0f);

            if (t->stamina >= cost * 0.6f) {
                t->stamina = fmaxf(0.0f, t->stamina - cost);
                t->staminaDelay = 0.8f;
                t->hp -= damage * 0.1f;
                t->knock = Vector3Scale(dir, 1.6f);
                sfx(S_BLOCK, shieldPos, 0.9f);
                burst(sparks, shieldPos, 12, 1.0f);
                juice.hitstop = fmaxf(juice.hitstop, 0.05f);
                juice.shake = fmaxf(juice.shake, 0.1f);
                return;
            }

            // out of stamina: the guard breaks open

            t->stamina = 0;
            t->staminaDelay = 1.2f;
            sfx(S_GUARDBREAK, shieldPos, 1.0f);
            burst(sparks, shieldPos, 20, 1.2f);
            t->hp -= damage * 0.5f;
            stagger(*t, dir, 3.0f, 70);
            juice.hitstop = 0.1f;
            juice.shake = 0.22f;
            juice.banner = "GUARD BREAK";
            juice.bannerTime = 0.8f;

            if (t->hp <= 0) startAction(*t, DEAD, 0.05f);

            return;
        }

        // clean hit: damage, knockback, flash, and the target flinches or falls

        landHit(*t, dir, damage, atk.knock * attacker.scale, attacker.comboStep == 2 ? 45 : 30, juice, damage * attacker.poiseMul);
        addStatus(*t, attacker.bleedBuild, attacker.poisonBuild, juice, sparks);

        if (attacker.comboStep == 2) juice.hitstop = fmaxf(juice.hitstop, 0.1f);

        // landing blows feeds a little focus back

        if (attacker.isPlayer) attacker.fp = fminf(attacker.maxFp, attacker.fp + 2.0f);
    }
}

// a fighter's own attack timeline: lunge forward on the swing, chain the combo if the next press is buffered

void updateAttack(Fighter& f, const AttackData* attacks, int maxSteps, float dt) {
    if (f.action != ATTACK) return;

    const AttackData& atk = attacks[f.comboStep];

    if (!f.lunged && f.actionFrame >= atk.lungeFrame) {
        f.lunged = true;
        f.knock = Vector3Add(f.knock, Vector3Scale(forwardOf(f.facing), atk.lungeSpeed * f.lungeMul));
    }

    f.queued = fmaxf(0.0f, f.queued - dt);

    if (f.queued > 0 && f.comboStep + 1 < maxSteps && f.actionFrame >= atk.comboOpen) {
        const AttackData& next = attacks[f.comboStep + 1];

        if (spendStamina(f, next.stamina)) {
            int step = f.comboStep + 1;
            startAction(f, ATTACK, 0.08f);
            f.comboStep = step;
        } else {
            f.queued = 0;
        }
    }
}

// red knights: close in, circle at sword range while waiting, sometimes raise the shield when you swing,
// attack with one or two hits

void thinkEnemy(Fighter& e, Fighter& player, int playerSwingId, float dt, const std::vector<Tree>& trees, const std::vector<Prop>& props, const std::vector<Fighter*>& all) {
    e.cooldown -= dt;
    e.strafeTimer -= dt;
    e.blockTimer -= dt;

    Vector3 wantVel = {0, 0, 0};

    if (e.action == DEAD) {
        e.vel = {0, 0, 0};
        return;
    }

    Vector3 to = Vector3Subtract(player.pos, e.pos);
    to.y = 0;
    float dist = Vector3Length(to);
    Vector3 dir = dist > 0.01f ? Vector3Scale(to, 1.0f / dist) : Vector3{0, 0, 1};
    bool playerAlive = player.action != DEAD;

    // keep tracking you early in the wind-up so attacks aren't trivially sidestepped

    if (e.action == ATTACK && e.actionFrame < 12) turnToward(e, to, 6.0f, dt);

    // react to your swing: a chance to raise the shield, rolled once per swing

    if (playerAlive && e.action == NONE && player.action == ATTACK && player.actionFrame < 12 && e.reactedTo != playerSwingId && dist < 3.2f * e.scale) {
        e.reactedTo = playerSwingId;

        // brutes and the warden don't bother blocking

        if (e.kind < 2 && GetRandomValue(0, 99) < 35) e.blockTimer = randf(0.7f, 1.1f);
    }

    // once something has noticed you it keeps coming, a bit further than it first saw

    if (playerAlive && dist < e.aggroRange && !e.aggro) {
        e.aggro = true;
        sfx(S_AGGRO, e.pos, 1.0f);

        if (e.kind == 2) sfx(S_BRUTE_ROAR, e.pos, 1.0f);
    }
    if (!playerAlive || dist > e.aggroRange * 2.0f) e.aggro = false;

    float S = e.scale;

    e.blocking = e.blockTimer > 0 && e.action == NONE;

    if (e.action == NONE && playerAlive && e.aggro) {
        // finish a two-hit combo

        if (e.comboLeft > 0 && dist < 2.4f * S) {
            e.comboLeft--;
            startAction(e, ATTACK, 0.08f);
            e.comboStep = 1;
        } else if (!e.blocking && dist < 2.0f * S && e.cooldown <= 0) {
            startAction(e, ATTACK, 0.1f);
            e.comboStep = 0;
            e.comboLeft = GetRandomValue(0, 99) < 40 ? 1 : 0;
            e.cooldown = randf(1.8f, 3.0f) / e.speedMul;

            if (e.kind == 1 && GetRandomValue(0, 99) < 45) sfx(S_SHOUT, e.pos, 0.8f);
            if (e.kind == 0 && GetRandomValue(0, 99) < 25) sfx(S_GRUNT, e.pos, 0.7f);

            // heavy foes sometimes hang at the top of the swing, growling

            if (e.kind >= 2 && GetRandomValue(0, 99) < 60) {
                e.holdAt = 14.0f;
                e.holdLeft = randf(0.25f, 0.8f);
                sfx(S_BRUTE_WINDUP, e.pos, 1.0f, e.kind == 3 ? 0.7f : 1.0f);
            }
        } else {
            // approach, or circle you at a respectful distance while the cooldown runs

            if (dist > 3.4f * S) {
                wantVel = Vector3Scale(dir, (dist > 8.0f ? 2.6f : 2.0f) * e.speedMul);
            } else {
                if (e.strafeTimer <= 0) {
                    e.strafeDir = GetRandomValue(0, 1) ? 1.0f : -1.0f;
                    e.strafeTimer = randf(1.2f, 2.6f);
                }

                Vector3 side = {dir.z * e.strafeDir, 0, -dir.x * e.strafeDir};
                float keep = dist < 2.4f * S ? -0.8f : (dist > 3.0f * S ? 0.6f : 0.0f);
                wantVel = Vector3Scale(Vector3Add(Vector3Scale(side, 1.3f), Vector3Scale(dir, keep)), e.speedMul);

                if (e.blocking) wantVel = Vector3Scale(wantVel, 0.5f);
            }
        }

        turnToward(e, to, 8.0f / S, dt);
    } else if (e.action == NONE) {
        // nobody to fight: wander back to where it stands guard

        Vector3 back = Vector3Subtract(e.home, e.pos);
        back.y = 0;

        if (Vector3Length(back) > 1.5f) {
            wantVel = Vector3Scale(Vector3Normalize(back), 1.6f);
            turnToward(e, back, 4.0f, dt);
        }
    }

    // a fighter in the middle of a combo should continue it when its window opens

    if (e.action == ATTACK && e.comboLeft > 0 && e.comboStep == 0) e.queued = 0.3f;

    e.vel.x = approach(e.vel.x, wantVel.x, 8.0f, dt);
    e.vel.z = approach(e.vel.z, wantVel.z, 8.0f, dt);

    if (e.action == NONE && Vector3Length(e.vel) > 0.01f) moveFighter(e, Vector3Scale(e.vel, dt), trees, props, all);
}

// trails: 0 overhead chop, 1 horizontal sweep, 2 thrust

void drawTrail(const Fighter& f, const AttackData& atk) {
    float start = atk.activeStart - 2;
    float end = atk.activeEnd + 2;
    const float fadeFrames = 8.0f;
    float frame = f.actionFrame;

    if (frame < start || frame > end + fadeFrames) return;

    float progress = Clamp((frame - start) / (end - start), 0.0f, 1.0f);
    float fade = frame > end ? 1.0f - (frame - end) / fadeFrames : 1.0f;

    if (fade <= 0) return;

    float angle = f.facing * DEG2RAD;
    const int steps = 14;

    auto place = [&](Vector3 p) { return Vector3Add(Vector3RotateByAxisAngle(Vector3Scale(p, f.scale), {0, 1, 0}, angle), f.pos); };

    auto quad = [&](Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col) {
        DrawTriangle3D(a, b, d, col);
        DrawTriangle3D(a, d, c, col);
        DrawTriangle3D(a, d, b, col);
        DrawTriangle3D(a, c, d, col);
    };

    for (int i = 0; i < steps; i++) {
        float t0 = (float)i / steps;
        float t1 = (float)(i + 1) / steps;
        unsigned char b = (unsigned char)(255 * fade * (0.35f + 0.65f * t1));
        Color c = {(unsigned char)(b * 0.85f), (unsigned char)(b * 0.95f), b, 255};
        Vector3 a0, a1, b0, b1;

        if (atk.trail == 0) {
            float head = progress * 125.0f;
            float tail = fmaxf(0.0f, head - 80.0f);
            float r0 = (tail + (head - tail) * t0) * DEG2RAD;
            float r1 = (tail + (head - tail) * t1) * DEG2RAD;
            Vector3 s = {-0.2f, 1.45f, 0.05f};
            a0 = {s.x, s.y + 0.7f * cosf(r0), s.z + 0.7f * sinf(r0)};
            b0 = {s.x, s.y + 1.35f * cosf(r0), s.z + 1.35f * sinf(r0)};
            a1 = {s.x, s.y + 0.7f * cosf(r1), s.z + 0.7f * sinf(r1)};
            b1 = {s.x, s.y + 1.35f * cosf(r1), s.z + 1.35f * sinf(r1)};
        } else if (atk.trail == 1) {
            float head = 10.0f + progress * 160.0f;
            float tail = fmaxf(10.0f, head - 90.0f);
            float r0 = (tail + (head - tail) * t0) * DEG2RAD;
            float r1 = (tail + (head - tail) * t1) * DEG2RAD;
            Vector3 s = {-0.05f, 1.3f, 0.05f};
            Vector3 d0 = {-cosf(r0), -0.15f * r0, sinf(r0)};
            Vector3 d1 = {-cosf(r1), -0.15f * r1, sinf(r1)};
            a0 = Vector3Add(s, Vector3Scale(d0, 0.7f));
            b0 = Vector3Add(s, Vector3Scale(d0, 1.4f));
            a1 = Vector3Add(s, Vector3Scale(d1, 0.7f));
            b1 = Vector3Add(s, Vector3Scale(d1, 1.4f));
        } else {
            float reachNow = 0.3f + 1.5f * progress;
            float z0 = Lerp(0.3f, reachNow, t0);
            float z1 = Lerp(0.3f, reachNow, t1);
            float w0 = 0.09f * t0;
            float w1 = 0.09f * t1;
            a0 = {-0.15f, 1.28f - w0, z0};
            b0 = {-0.15f, 1.28f + w0, z0};
            a1 = {-0.15f, 1.28f - w1, z1};
            b1 = {-0.15f, 1.28f + w1, z1};
            quad(place({-0.15f - w0, 1.28f, z0}), place({-0.15f + w0, 1.28f, z0}), place({-0.15f - w1, 1.28f, z1}), place({-0.15f + w1, 1.28f, z1}), c);
        }

        quad(place(a0), place(b0), place(a1), place(b1), c);
    }
}

// ascii hud: everything snaps to the same 10px character grid the world is drawn on,
// using the same default font at its native size so it looks like part of the picture

const int hudCell = 10;

void gridChar(int col, int row, int ch, Color c) {
    DrawTextCodepoint(GetFontDefault(), ch, {(float)(col * hudCell + 2), (float)(row * hudCell)}, 10, c);
}

void gridText(int col, int row, const char* text, Color c) {
    for (int i = 0; text[i]; i++) {
        if (text[i] != ' ') gridChar(col + i, row, text[i], c);
    }
}

// dark cells behind hud text so it reads over the busy scene

void gridShade(int col, int row, int w, int h, unsigned char alpha) {
    DrawRectangle(col * hudCell, row * hudCell, w * hudCell, h * hudCell, {0, 0, 0, alpha});
}

// +----+ box with | sides

void gridBox(int col, int row, int w, int h, Color c) {
    gridShade(col, row, w, h, 170);

    for (int x = 1; x < w - 1; x++) {
        gridChar(col + x, row, '-', c);
        gridChar(col + x, row + h - 1, '-', c);
    }

    for (int y = 1; y < h - 1; y++) {
        gridChar(col, row + y, '|', c);
        gridChar(col + w - 1, row + y, '|', c);
    }

    gridChar(col, row, '+', c);
    gridChar(col + w - 1, row, '+', c);
    gridChar(col, row + h - 1, '+', c);
    gridChar(col + w - 1, row + h - 1, '+', c);
}

// [#######-----] bar, the last filled cell uses a lighter glyph for partial amounts

void gridBar(int col, int row, int w, float frac, int full, Color c, Color dim) {
    frac = Clamp(frac, 0.0f, 1.0f);
    float cells = frac * w;
    gridChar(col, row, '[', dim);

    for (int i = 0; i < w; i++) {
        float f = cells - i;

        if (f >= 1.0f) gridChar(col + 1 + i, row, full, c);
        else if (f > 0.5f) gridChar(col + 1 + i, row, '=', c);
        else if (f > 0.0f) gridChar(col + 1 + i, row, ':', c);
        else gridChar(col + 1 + i, row, '.', dim);
    }

    gridChar(col + 1 + w, row, ']', dim);
}

// big banner letters, 5 cells tall, each "pixel" drawn as a character

const char* bigGlyph(char ch) {
    switch (ch) {
        case 'A': return " ### #   #######   ##   #";
        case 'B': return "#### #   ##### #   ##### ";
        case 'C': return " #####    #    #     ####";
        case 'D': return "#### #   ##   ##   ##### ";
        case 'E': return "######    #### #    #####";
        case 'F': return "######    #### #    #    ";
        case 'G': return " #####    #  ###   # ####";
        case 'H': return "#   ##   #######   ##   #";
        case 'I': return "#####  #    #    #  #####";
        case 'K': return "#   ##  # ###  #  # #   #";
        case 'L': return "#    #    #    #    #####";
        case 'M': return "#   ### ### # ##   ##   #";
        case 'N': return "#   ###  ## # ##  ###   #";
        case 'W': return "#   ##   ## # ### ###   #";
        case 'O': return " ### #   ##   ##   # ### ";
        case 'P': return "#### #   ##### #    #    ";
        case 'Q': return " ### #   ## # ##  #  ## #";
        case 'R': return "#### #   ##### #  # #   #";
        case 'S': return " #####     ###     ##### ";
        case 'T': return "#####  #    #    #    #  ";
        case 'U': return "#   ##   ##   ##   # ### ";
        case 'V': return "#   ##   ##   # # #   #  ";
        case 'Y': return "#   # # #   #    #    #  ";
        default: return "                         ";
    }
}

int bigWidth(const char* text) {
    return (int)strlen(text) * 6 - 1;
}

void bigText(int centerCol, int row, const char* text, int fill, Color c, Color shadow) {
    int col = centerCol - bigWidth(text) / 2;
    gridShade(col - 2, row - 1, bigWidth(text) + 4, 7, 150);

    for (int i = 0; text[i]; i++) {
        const char* g = bigGlyph(text[i]);

        for (int y = 0; y < 5; y++) {
            for (int x = 0; x < 5; x++) {
                if (g[y * 5 + x] != '#') continue;

                gridChar(col + i * 6 + x + 1, row + y + 1, '.', shadow);
                gridChar(col + i * 6 + x, row + y, fill, c);
            }
        }
    }
}

Color fade(Color c, float a) {
    c.a = (unsigned char)(c.a * Clamp(a, 0.0f, 1.0f));
    return c;
}

// everything the inventory can show: a 5x3 glyph icon plus tooltip text

enum ItemId { IT_FLASK, IT_EMBER, IT_HELM, IT_CHEST, IT_HANDS, IT_LEGS, IT_SWORD, IT_SHIELD, IT_ASH, IT_STONE,
              IT_GREATSWORD, IT_SPEAR, IT_DAGGER, IT_LOCKET, IT_BOLT, IT_FLAME, IT_COUNT };

struct ItemInfo {
    const char* name;
    const char* type;
    const char* icon[3];
    Color color;
    const char* line1;
    const char* line2;
    const char* desc;
};

const ItemInfo itemInfo[IT_COUNT] = {
    {"Health Flask", "consumable", {"  n  ", " / \\ ", "(ooo)"}, {225, 70, 55, 255},
     "restores 45 HP over a moment", "carry up to 5", "red draught, bitter as iron"},
    {"Ember Shard", "currency", {"  ^  ", " <*> ", "  v  "}, {250, 160, 60, 255},
     "dropped by fallen foes", "glows in the dark", "warm to the touch, still humming"},
    {"Great Helm", "head", {" .-. ", "|=-=|", "|___|"}, {200, 205, 210, 255},
     "narrow slit, wide world", "", "dented twice, never pierced"},
    {"Plate Cuirass", "chest", {"/|-|\\", "|###|", " \\_/ "}, {200, 205, 210, 255},
     "steel over mail", "", "scuffed from a hundred falls"},
    {"Gauntlets", "hands", {"     ", " nnn ", "(___)"}, {200, 205, 210, 255},
     "grip steady in the rain", "", "knuckles worn smooth on the hilt"},
    {"Greaves", "legs", {" |-| ", " | | ", " d b "}, {200, 205, 210, 255},
     "light enough to roll in", "", "mud to the knee, always"},
    {"Longsword", "weapon", {"    /", " \\ / ", "  X  "}, {225, 225, 235, 255},
     "chop 30  sweep 30  thrust 55", "SPACE to swing, again to combo", "the blade of a fallen order"},
    {"Kite Shield", "offhand", {"/---\\", "| + |", " \\_/ "}, {190, 160, 120, 255},
     "F to block, blocking costs stamina", "raise it late to parry", "the crest has long worn away"},
    {"Spinning Slash", "ash of war", {"\\ | /", "--@--", "/ | \\"}, {150, 180, 240, 255},
     "X: whirl, cut all around", "costs 18 focus", "a dance the order never taught"},
    {"Smithing Stone", "material", {" /\\ ", "<##>", " \\/ "}, {170, 185, 205, 255},
     "upgrades your weapons at a grace", "+1 needs 1 stone, +5 needs 5", "cold ore with a faint inner light"},
    {"Ashen Greatsword", "weapon", {"   //", " \\// ", "  XX "}, {200, 190, 175, 255},
     "slow, huge reach, breaks poise", "X: ground slam (24 focus)", "forged for a giant, carried by fools"},
    {"Pilgrim's Spear", "weapon", {"    ^", "   / ", "  /  "}, {175, 205, 150, 255},
     "long reach, venom on the tip", "X: piercing lunge (14 focus)", "the pilgrims never reached the chapel"},
    {"Bloodfang Dagger", "weapon", {"     ", "  /  ", " x   "}, {225, 80, 70, 255},
     "very quick, opens wounds that bleed", "X: bloody flurry (16 focus)", "it was hungry long before you held it"},
    {"Aldric's Locket", "key item", {" .-. ", "( o )", " '-' "}, {240, 205, 120, 255},
     "a small gold locket, dented", "take it back to Sir Aldric", "a portrait inside, too worn to see"},
    {"Crimson Bolt", "incantation", {"  .  ", "-=*>", "  '  "}, {230, 70, 60, 255},
     "C: hurl a bolt of blood (12 focus)", "builds bleed, scales with mind", "the order's first and plainest prayer"},
    {"Blood Flame", "incantation", {" ( ) ", "(*@*)", " \\_/ "}, {240, 120, 60, 255},
     "C: burst of flame ahead (20 focus)", "heavy bleed, scales with mind", "Sir Aldric's gift, still warm"},
};

// weapons you can carry: damage, swing speed, reach, stamina, poise damage, what they build up, and their ash of war

struct WeaponInfo {
    const char* name;
    const char* shortName;
    int item;
    float dmgMul, rate, reach, staminaMul, poiseMul;
    float bleed, poison;
    const char* ash;
    float ashFp;
};

const int weaponCount = 4;

const WeaponInfo weapons[weaponCount] = {
    {"Longsword", "Longsword", IT_SWORD, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0, 0, "Spinning Slash", 18},
    {"Ashen Greatsword", "Greatsword", IT_GREATSWORD, 1.75f, 0.72f, 1.3f, 1.5f, 2.4f, 0, 0, "Ground Slam", 24},
    {"Pilgrim's Spear", "Spear", IT_SPEAR, 0.85f, 1.12f, 1.45f, 0.9f, 0.9f, 0, 26, "Piercing Lunge", 14},
    {"Bloodfang Dagger", "Dagger", IT_DAGGER, 0.55f, 1.5f, 0.8f, 0.55f, 0.5f, 32, 0, "Bloody Flurry", 16},
};

// incantations, cast with C

struct SpellInfo {
    const char* name;
    int item;
    float fp;
};

const int spellCount = 2;

const SpellInfo spells[spellCount] = {
    {"Crimson Bolt", IT_BOLT, 12},
    {"Blood Flame", IT_FLAME, 20},
};

// one inventory slot: a box, the icon inside, a stack count on the bottom edge

void drawSlot(int col, int row, int item, int count, bool selected, bool equipped, const char* empty) {
    Color edge = selected ? Color{240, 220, 150, 255} : equipped ? Color{120, 150, 110, 255} : Color{70, 76, 88, 255};
    gridShade(col, row, 7, 5, selected ? 210 : 170);
    gridBox(col, row, 7, 5, edge);

    if (item < 0) {
        // empty slots show a faint label so you know what goes there

        if (empty) gridText(col + 1 + (5 - (int)strlen(empty)) / 2, row + 2, empty, {55, 60, 70, 255});

        return;
    }

    const ItemInfo& it = itemInfo[item];

    for (int y = 0; y < 3; y++) gridText(col + 1, row + 1 + y, it.icon[y], it.color);

    if (count > 1 || item == IT_FLASK) {
        const char* n = TextFormat("%d", count);
        gridText(col + 6 - (int)strlen(n), row + 4, n, {240, 220, 150, 255});
    }
}

int main() {
    const int screenW = 1280;
    const int screenH = 720;
    InitWindow(screenW, screenH, "Crimson Wood");

    // find the game files: inside a .app they sit in Contents/Resources, otherwise next to the program
    // (the blender models live in the models folder, the sounds in the sounds folder)

    {
        const char* appDir = GetApplicationDirectory();

        if (FileExists(TextFormat("%s../Resources/models/knight.glb", appDir))) ChangeDirectory(TextFormat("%s../Resources", appDir));
        else if (FileExists(TextFormat("%smodels/knight.glb", appDir))) ChangeDirectory(appDir);
    }

    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    InitAudioDevice();

    // sound banks from the sounds folder; anything missing just stays silent
    // each variation gets two extra aliases so the same sound can overlap itself

    struct Bank {
        std::vector<std::vector<Sound>> v;
        float vol = 1.0f;
    };

    auto makeBank = [](std::vector<Sound> base, float vol) {
        Bank b;
        b.vol = vol;

        for (auto& snd : base) b.v.push_back({snd, LoadSoundAlias(snd), LoadSoundAlias(snd)});

        return b;
    };

    auto firstFile = [](std::initializer_list<const char*> names) {
        for (const char* n : names) {
            if (FileExists(n)) return n;
        }

        return "";
    };

    Bank stepGrass = makeBank(loadSlices("sounds/step_grass.wav", 0.25f, 0.45f, 0.25f, 16), 0.5f);
    Bank stepMud = makeBank(loadSlices("sounds/step_mud.wav", 0.25f, 0.45f, 0.25f, 12), 0.5f);
    Bank stepStone = makeBank(loadSlices("sounds/step_stone.wav", 0.2f, 0.45f, 0.25f, 8), 0.55f);
    Bank clank = makeBank(loadSlices("sounds/armor_clank.wav", 0.3f, 0.7f, 0.25f, 12), 0.35f);
    Bank swing = makeBank(loadSlices("sounds/sword_swing.wav", 0.3f, 1.0f, 0.3f, 1), 0.7f);
    Bank hitFlesh = makeBank(loadSlices("sounds/sword_hit_flesh.wav", 0.3f, 1.0f, 0.3f, 1), 0.8f);
    Bank hitArmor = makeBank(loadSlices(firstFile({"sounds/sword_hit_armor.wav", "sounds/sqord_hit_armor.wav"}), 0.3f, 1.2f, 0.3f, 1), 0.75f);
    Bank block = makeBank(loadSlices("sounds/shield_block.wav", 0.3f, 1.2f, 0.3f, 1), 0.8f);
    Bank rollS = makeBank(loadSlices("sounds/roll.wav", 0.3f, 1.0f, 0.2f, 1), 0.7f);
    Bank landS = makeBank(loadSlices("sounds/land.wav", 0.3f, 1.0f, 0.2f, 1), 0.8f);
    Bank thunder = makeBank(loadSlices("sounds/thunder.wav", 30.0f, 11.0f, 0.3f, 1, false), 0.9f);

    // clean one-shots: each listed file is a variation

    auto loadSet = [&](std::initializer_list<const char*> files, float vol) {
        std::vector<Sound> v;

        for (const char* f : files) {
            if (FileExists(f)) v.push_back(LoadSound(f));
        }

        return makeBank(v, vol);
    };

    std::vector<Bank> banks(S_COUNT);
    banks[S_GUARDBREAK] = loadSet({"sounds/guard_break.wav"}, 0.9f);
    banks[S_HURT] = loadSet({"sounds/player_hurt_1.wav", "sounds/player_hurt_2.wav", "sounds/player_hurt_3.wav"}, 0.6f);
    banks[S_PLAYER_DEATH] = loadSet({"sounds/player_death.wav"}, 0.75f);
    banks[S_SKILL] = loadSet({"sounds/spinning_slash.wav"}, 0.8f);
    banks[S_LOWSTAM] = loadSet({"sounds/low_stamina.wav"}, 0.45f);
    banks[S_GRUNT] = loadSet({"sounds/knight_grunt_1.wav", "sounds/knight_grunt_2.wav", "sounds/knight_grunt_3.wav"}, 0.55f);
    banks[S_SHOUT] = loadSet({"sounds/bandit_shout_1.wav", "sounds/bandit_shout_2.wav"}, 0.55f);
    banks[S_BRUTE_ROAR] = loadSet({"sounds/brute_roar.wav"}, 0.8f);
    banks[S_BRUTE_WINDUP] = loadSet({"sounds/brute_windup.wav"}, 0.55f);
    banks[S_ENEMY_DEATH] = loadSet({"sounds/enemy_death_1.wav", "sounds/enemy_death_2.wav"}, 0.7f);
    banks[S_AGGRO] = loadSet({"sounds/aggro.wav"}, 0.5f);
    banks[S_WARDEN_STEP] = loadSet({"sounds/warden_footstep.wav"}, 0.7f);
    banks[S_WARDEN_SWING] = loadSet({"sounds/warden_swing.wav"}, 0.9f);
    banks[S_WARDEN_ROAR] = loadSet({"sounds/warden_roar.wav"}, 1.0f);
    banks[S_SLAM] = loadSet({"sounds/warden_slam.wav"}, 1.0f);
    banks[S_SHOCK] = loadSet({"sounds/shockwave.wav"}, 0.8f);
    banks[S_WARDEN_DEATH] = loadSet({"sounds/warden_death.wav"}, 1.0f);
    banks[S_SUMMON] = loadSet({"sounds/phantom_summon.wav"}, 0.8f);
    banks[S_HOOF] = makeBank(loadSlices("sounds/gallop.mp3", 0.09f, 0.14f, 0.35f, 24), 0.5f);

    if (!FileExists("sounds/gallop.mp3")) {
        banks[S_HOOF] = loadSet({"sounds/hoof_1.wav", "sounds/hoof_2.wav", "sounds/hoof_3.wav", "sounds/hoof_4.wav", "sounds/hoof_5.wav",
                                 "sounds/hoof_6.wav", "sounds/hoof_7.wav", "sounds/hoof_8.wav", "sounds/hoof_9.wav"}, 0.35f);
    }
    banks[S_WHINNY] = loadSet({"sounds/horse_whinny_1.wav", "sounds/horse_whinny_2.wav"}, 0.6f);
    banks[S_SNORT] = loadSet({"sounds/horse_snort_1.wav", "sounds/horse_snort_2.wav"}, 0.45f);
    banks[S_BUCK] = loadSet({"sounds/horse_buck.wav"}, 0.7f);
    banks[S_HJUMP] = loadSet({"sounds/horse_jump.wav"}, 0.7f);
    banks[S_WHISTLE] = loadSet({"sounds/whistle.wav"}, 0.5f);
    banks[S_RIDER_APPROACH] = loadSet({"sounds/rider_approach.wav"}, 0.6f);
    banks[S_HORN] = loadSet({"sounds/rider_horn.wav"}, 0.55f);
    banks[S_PICK_EMBER] = loadSet({"sounds/pickup_ember.wav"}, 0.45f);
    banks[S_PICK_FLASK] = loadSet({"sounds/pickup_flask.wav"}, 0.5f);
    banks[S_DRINK] = loadSet({"sounds/drink_flask.wav"}, 0.6f);
    banks[S_CHEST] = loadSet({"sounds/chest_open.wav"}, 0.8f);
    banks[S_STAIN] = loadSet({"sounds/bloodstain_recover.wav"}, 0.6f);
    banks[S_FOG] = loadSet({"sounds/fog_gate.wav"}, 0.7f);
    banks[S_GRACE_FOUND] = loadSet({"sounds/grace_discovered.wav"}, 0.7f);
    banks[S_SIT] = loadSet({"sounds/sit_down.wav"}, 0.6f);
    banks[S_STAND] = loadSet({"sounds/stand_up.wav"}, 0.6f);
    banks[S_LEVEL] = loadSet({"sounds/level_up.wav"}, 0.7f);
    banks[S_REST] = loadSet({"sounds/rest.wav"}, 0.55f);
    banks[S_MENU_MOVE] = loadSet({"sounds/menu_move.wav"}, 0.35f);
    banks[S_MENU_SELECT] = loadSet({"sounds/menu_select.wav"}, 0.5f);
    banks[S_MENU_BACK] = loadSet({"sounds/menu_back.wav"}, 0.4f);
    banks[S_INV_OPEN] = loadSet({"sounds/inventory_open.wav"}, 0.5f);
    banks[S_INV_CLOSE] = loadSet({"sounds/inventory_close.wav"}, 0.45f);
    banks[S_YOU_DIED] = loadSet({"sounds/you_died.wav"}, 0.8f);
    banks[S_PARRY] = loadSet({"sounds/parry.wav"}, 0.9f);
    float aggroCooldown = 0;
    float breathCooldown = 0;

    // looping ambience, streamed from disk (the forest recordings are big)

    auto loadLoop = [](const char* path) {
        Music m = {};

        if (FileExists(path)) m = LoadMusicStream(path);

        if (IsMusicValid(m)) {
            m.looping = true;
            SetMusicVolume(m, 0.0f);
            PlayMusicStream(m);
        }

        return m;
    };

    Music rainLoop = loadLoop(firstFile({"sounds/rain_loop.ogg", "sounds/rain_loop.wav"}));
    Music rainHeavy = loadLoop(firstFile({"sounds/rain_heavy_loop.ogg", "sounds/rain_heavy_loop.wav"}));
    Music forestDay = loadLoop(firstFile({"sounds/forest_day_loop.ogg", "sounds/forest_day_loop.wav"}));
    Music forestNight = loadLoop(firstFile({"sounds/forest_night_loop.ogg", "sounds/forest_night_loop.wav"}));
    Music windLoop = loadLoop(firstFile({"sounds/wind.ogg", "sounds/wind.wav", "sounds/wind_loop.wav"}));
    Music drips = loadLoop(firstFile({"sounds/drips_loops.ogg", "sounds/drips_loop.wav", "sounds/drips_loops.wav"}));
    Music graceHum = loadLoop("sounds/grace_hum_loop.wav");
    Music gallopLoop = loadLoop("sounds/gallop_loop.wav");
    Music* loops[7] = {&rainLoop, &rainHeavy, &forestDay, &forestNight, &windLoop, &drips, &graceHum};

    // music: title and boss loop; the intro and ending play once from the top each time

    auto loadTrack = [](const char* path, bool loop) {
        Music m = {};

        if (FileExists(path)) m = LoadMusicStream(path);

        if (IsMusicValid(m)) m.looping = loop;

        return m;
    };

    Music titleMusic = loadTrack(firstFile({"sounds/title_music_loop.ogg", "sounds/title_music_loop.wav"}), true);
    Music introMusic = loadTrack(firstFile({"sounds/intro_music.ogg", "sounds/intro_music.wav"}), false);
    Music bossMusic = loadTrack(firstFile({"sounds/boss_music_loop.ogg", "sounds/boss_music_loop.wav"}), true);
    Music endMusic = loadTrack(firstFile({"sounds/ending_music.ogg", "sounds/ending_music.wav"}), false);
    Music* tracks[4] = {&titleMusic, &introMusic, &bossMusic, &endMusic};
    float trackVol[4] = {0, 0, 0, 0};
    bool wasDead = false;
    float thunderDelay = -1.0f;
    float thunderVol = 1.0f;
    float lastFlash = 0.0f;

    Color night = {15, 22, 33, 255};
    float fogCol[3] = {0.075f, 0.11f, 0.15f};

    // shaders

    Shader lit = LoadShaderFromMemory(litVs, litFs);
    lit.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(lit, "matModel");
    int viewPosLoc = GetShaderLocation(lit, "viewPos");
    int flashLoc = GetShaderLocation(lit, "flash");
    int hitFlashLoc = GetShaderLocation(lit, "hitFlash");
    SetShaderValue(lit, GetShaderLocation(lit, "fogColor"), fogCol, SHADER_UNIFORM_VEC3);

    Shader ascii = LoadShaderFromMemory(nullptr, asciiFs);
    int glyphsLoc = GetShaderLocation(ascii, "glyphs");

    // glyph atlas, darkest to brightest, no blank so every surface shows a character

    // glyph atlas: every printable ascii character, index = code - 32 (so 0 is a blank)

    const int glyphCount = 95;
    const int atlasCount = 95;
    const int cellSize = 10;

    Image atlasImg = GenImageColor(cellSize * atlasCount, cellSize, BLACK);

    // pixel-for-pixel glyphs: the 5x7 font sits in a 10px world cell with room around it, so nothing blurs

    for (int i = 0; i < atlasCount; i++) {
        char s[2] = {(char)(32 + i), 0};
        Image g = GenImageColor(cellSize, cellSize, BLACK);
        ImageDrawText(&g, s, 2, 0, 10, WHITE);
        ImageDrawImage(&atlasImg, g, i * cellSize, 0, WHITE);
        UnloadImage(g);
    }

    Texture2D glyphTex = LoadTextureFromImage(atlasImg);
    UnloadImage(atlasImg);

    // fine glyphs for figures: the 3x5 tiny font in 5px cells, half a world cell

    const int fineCell = cellSize / 2;
    Image fineImg = GenImageColor(fineCell * atlasCount, fineCell, BLACK);

    for (int i = 0; i < atlasCount; i++) {
        for (int r = 0; r < 5; r++) {
            for (int c = 0; c < 5; c++) {
                if ((tinyFont[i][r] >> (4 - c)) & 1) ImageDrawPixel(&fineImg, i * fineCell + c, r, WHITE);
            }
        }
    }

    Texture2D glyphFineTex = LoadTextureFromImage(fineImg);
    UnloadImage(fineImg);

    // glyph vocabularies per material, 16 brightness steps each (flat tops, then walls), and 8 edge strokes
    // 0 none, 1 ground, 2 foliage, 3 stone, 4 bark/wood, 5 metal, 6 enemy, 7 fur, 8 grass, 9 flowers/mushrooms,
    // 10 glow, 11 cloth, 12 water

    const char* rampTop[16] = {
        "..::--==++**##%@", "..,,'':;;--~~==+", "..'',;;++**==%%&", "..__--~~^^\"\"==##", "..::--==oo00##%%",
        "..::oe8Q$&#%@@@@", "..::;;sszzxx&&%%", "..'',,::;;ooOO@@", "..''`,,;;\\//||!!", "..,,oo**&&%%@@@@",
        "..**++##$$%%@@@@", "..::;;sszzxx&&%%", "..--~~--~~==~~==", "..::--==++**##%@", "..::--==++**##%@", "..::--==++**##%@"};
    const char* rampWall[16] = {
        "..::--==++**##%@", "..,,'':;;--~~==+", "..'',;;++**==%%&", "..''||!!II[[##HH", "..''||!!ll11[[##",
        "..::|!8Q$&#%@@@@", "..::;;((xx))&&%%", "..'',,::;;ooOO@@", "..''`,,;;\\//||!!", "..,,oo**&&%%@@@@",
        "..**++##$$%%@@@@", "..::;;((xx))&&%%", "..--~~--~~==~~==", "..::--==++**##%@", "..::--==++**##%@", "..::--==++**##%@"};
    const char* edgeSets[16] = {
        "|/-\\|/-\\", "~/_\\~/-\\", "|/~\\|/~\\", "|/_\\|/^\\", "]/_\\[/-\\", "]/_\\[/=\\",
        ")/_\\(/~\\", ")/,\\(/'\\", "|/,\\|/'\\", "*/o\\*/o\\", "*/+\\*/+\\", ")/_\\(/~\\",
        "~/-\\~/-\\", "|/-\\|/-\\", "|/-\\|/-\\", "|/-\\|/-\\"};

    Image lutImg = GenImageColor(16, 48, BLACK);

    for (int m = 0; m < 16; m++) {
        for (int k = 0; k < 16; k++) {
            ImageDrawPixel(&lutImg, k, m * 2, {(unsigned char)(rampTop[m][k] - 32), 0, 0, 255});
            ImageDrawPixel(&lutImg, k, m * 2 + 1, {(unsigned char)(rampWall[m][k] - 32), 0, 0, 255});
        }

        for (int k = 0; k < 8; k++) ImageDrawPixel(&lutImg, k, 32 + m, {(unsigned char)(edgeSets[m][k] - 32), 0, 0, 255});
    }

    Texture2D glyphLutTex = LoadTextureFromImage(lutImg);
    UnloadImage(lutImg);

    float res[2] = {(float)screenW, (float)screenH};
    float cellF = (float)cellSize;
    float countF = (float)glyphCount;
    float atlasF = (float)atlasCount;
    float edgeThreshold = 0.55f;
    float presenceLow = 0.07f;
    float presenceHigh = 0.42f;
    float glowThreshold = 0.42f;
    int resLoc = GetShaderLocation(ascii, "resolution");
    SetShaderValue(ascii, resLoc, res, SHADER_UNIFORM_VEC2);
    SetShaderValue(ascii, GetShaderLocation(ascii, "cellSize"), &cellF, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ascii, GetShaderLocation(ascii, "glyphCount"), &countF, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ascii, GetShaderLocation(ascii, "atlasCount"), &atlasF, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ascii, GetShaderLocation(ascii, "edgeThreshold"), &edgeThreshold, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ascii, GetShaderLocation(ascii, "presenceLow"), &presenceLow, SHADER_UNIFORM_FLOAT);
    SetShaderValue(ascii, GetShaderLocation(ascii, "presenceHigh"), &presenceHigh, SHADER_UNIFORM_FLOAT);
    int impactLoc = GetShaderLocation(ascii, "impact");
    int exposureLoc = GetShaderLocation(ascii, "exposure");
    int matTexLoc = GetShaderLocation(ascii, "matTex");
    int glyphLutLoc = GetShaderLocation(ascii, "glyphLut");
    int useMatLoc = GetShaderLocation(ascii, "useMat");
    int glyphsFineLoc = GetShaderLocation(ascii, "glyphsFine");
    int forceFineLoc = GetShaderLocation(ascii, "forceFine");
    int matIdLoc = GetShaderLocation(lit, "matId");

    Shader fxShader = LoadShaderFromMemory(fxVs, fxFs);

    // material ids handed to the lit shader before each draw

    enum Mat { M_NONE, M_GROUND, M_FOLIAGE, M_STONE, M_WOOD, M_METAL, M_ENEMY, M_FUR, M_GRASS, M_FLOWER, M_GLOW, M_CLOTH, M_WATER };

    auto setMat = [&](int m) {
        float v = (float)m;
        SetShaderValue(lit, matIdLoc, &v, SHADER_UNIFORM_FLOAT);
    };
    float oneExposure = 1.0f;
    SetShaderValue(ascii, exposureLoc, &oneExposure, SHADER_UNIFORM_FLOAT);
    int specLoc = GetShaderLocation(lit, "specAmount");

    // environment models from blender

    Model treeModels[3] = {LoadModel("models/tree_cypress.glb"), LoadModel("models/tree_leafy.glb"), LoadModel("models/tree_dead.glb")};
    Model propModels[propKinds] = {LoadModel("models/rock.glb"), LoadModel("models/bush.glb"), LoadModel("models/grass.glb"), LoadModel("models/flowers.glb"),
                                   LoadModel("models/fern.glb"), LoadModel("models/mushrooms.glb"), LoadModel("models/grass_tall.glb")};
    Model itemModels[2] = {LoadModel("models/flask.glb"), LoadModel("models/ember.glb")};
    int groundModeLoc = GetShaderLocation(lit, "groundMode");
    int emissiveLoc = GetShaderLocation(lit, "emissive");
    int selfLitLoc = GetShaderLocation(lit, "selfLit");
    int shelterLoc = GetShaderLocation(lit, "shelter");
    int shaftsLoc = GetShaderLocation(lit, "shafts");
    int masonryLoc = GetShaderLocation(lit, "masonry");
    int daylightLoc = GetShaderLocation(lit, "daylight");
    int rimLoc = GetShaderLocation(lit, "rim");
    int fogLoc = GetShaderLocation(lit, "fogColor");
    int itemLightsLoc = GetShaderLocation(lit, "itemLights");
    int itemLightCountLoc = GetShaderLocation(lit, "itemLightCount");
    Model ground = LoadModelFromMesh(GenMeshPlane(300, 300, 1, 1));
    ground.materials[0].maps[MATERIAL_MAP_DIFFUSE].color = {18, 38, 30, 255};
    useShader(ground, lit);

    for (int i = 0; i < 3; i++) useShader(treeModels[i], lit);
    for (int i = 0; i < propKinds; i++) useShader(propModels[i], lit);
    for (int i = 0; i < 2; i++) useShader(itemModels[i], lit);
    // knight animations

    Clips clips;
    clips.anims = LoadModelAnimations("models/knight.glb", &clips.count);

    struct Named {
        const char* name;
        int* slot;
    };

    Named wanted[] = {{"Idle", &clips.idle}, {"Walk", &clips.walk}, {"Run", &clips.run}, {"Slash", &clips.slash}, {"Slash2", &clips.slash2},
                      {"Slash3", &clips.slash3}, {"Block", &clips.block}, {"Roll", &clips.roll}, {"Hit", &clips.hit}, {"Death", &clips.death}};

    for (auto& w : wanted) {
        for (int i = 0; i < clips.count; i++) {
            if (strcmp(clips.anims[i].name, w.name) == 0) *w.slot = i;
        }

        if (*w.slot < 0) {
            TraceLog(LOG_ERROR, "knight.glb is missing the %s animation", w.name);
            CloseWindow();
            return 1;
        }
    }

    // the riding pose is optional, older exports fall back to standing idle

    for (int i = 0; i < clips.count; i++) {
        if (strcmp(clips.anims[i].name, "Ride") == 0) clips.ride = i;
        if (strcmp(clips.anims[i].name, "SitDown") == 0) clips.sitDown = i;
        if (strcmp(clips.anims[i].name, "Sit") == 0) clips.sit = i;
        if (strcmp(clips.anims[i].name, "Drink") == 0) clips.drink = i;
        if (strcmp(clips.anims[i].name, "SpinSlash") == 0) clips.spin = i;
    }

    if (clips.ride < 0) clips.ride = clips.idle;
    if (clips.sitDown < 0) clips.sitDown = clips.idle;
    if (clips.sit < 0) clips.sit = clips.idle;
    if (clips.drink < 0) clips.drink = clips.idle;


    // horse animations

    HorseClips hclips;
    hclips.anims = LoadModelAnimations("models/horse.glb", &hclips.count);

    Named horseWanted[] = {{"HorseIdle", &hclips.idle}, {"HorseWalk", &hclips.walk}, {"HorseGallop", &hclips.gallop},
                           {"HorseGraze", &hclips.graze}, {"HorseBuck", &hclips.buck}};

    for (auto& w : horseWanted) {
        for (int i = 0; i < hclips.count; i++) {
            if (strcmp(hclips.anims[i].name, w.name) == 0) *w.slot = i;
        }

        if (*w.slot < 0) {
            TraceLog(LOG_ERROR, "horse.glb is missing the %s animation", w.name);
            CloseWindow();
            return 1;
        }
    }

    // the three-hit combo: overhead chop, horizontal sweep, lunging thrust (enemies use the first two)

    const AttackData attacks[3] = {
        {clips.slash, 23, 31, 30, 33, 20, 2.4f, 30, 3.2f, 14, 0},
        {clips.slash2, 12, 22, 20, 24, 9, 2.0f, 30, 3.0f, 14, 1},
        {clips.slash3, 17, 25, 999, 30, 15, 3.6f, 55, 5.2f, 22, 2},
    };

    // forest built from groves, not an even spread: each grove leans toward one species,
    // trees bunch near its middle and thin out at the edge, which leaves natural clearings between

    std::vector<Tree> trees;

    // landmarks: a ruined chapel (the warden's arena) and a stone circle with a chest

    const Vector3 chapelPos = {64.0f, 0, -70.0f};
    const Vector3 circlePos = {-52.0f, 0, 44.0f};
    const float circleClear = 11.5f;

    // the chapel door faces south, back toward the clearing you start in

    const float chapelYaw = 0.0f;
    const Vector3 chapelFront = {sinf(chapelYaw * DEG2RAD), 0, cosf(chapelYaw * DEG2RAD)};
    gChapel.pos = chapelPos;
    gChapel.yaw = chapelYaw;

    // the chapel's footprint plus a margin, for keeping trees, bushes and grass off it

    auto nearChapel = [&](float x, float z, float pad) {
        Vector2 l = chapelLocal({x, 0, z});
        return fabsf(l.x) < 10.5f + pad && l.y > -19.5f - pad && l.y < 19.0f + pad;
    };

    // the cobbled path from the door, wandering a little

    auto onChapelPath = [&](float x, float z) {
        Vector2 l = chapelLocal({x, 0, z});
        return l.y < -19.0f && l.y > -40.0f && fabsf(l.x - 0.6f * sinf(l.y * 0.25f)) < 2.1f;
    };

    // a lawn in front of the door, where the grace and the pools are

    const Vector3 chapelYard = Vector3Add(chapelPos, Vector3Scale(chapelFront, 28.0f));

    // hollowmere: a few huts and a cabin around a well, plus a woodcutter's cabin and lone ruins out in the wood

    const Vector3 hamletPos = {-38.0f, 0, -38.0f};
    buildShapes();

    auto yawTo = [](Vector3 from, Vector3 to) { return atan2f(to.x - from.x, to.z - from.z) * RAD2DEG; };

    const Vector3 hutA = {-45.5f, 0, -31.5f}, hutB = {-31.0f, 0, -45.0f}, hutC = {-47.0f, 0, -45.5f}, cabinA = {-29.5f, 0, -30.0f};
    const Vector3 cabinB = {44.0f, 0, 30.0f}, ruinA = {18.0f, 0, -60.0f}, ruinB = {-64.0f, 0, 6.0f}, towerA = {-72.0f, 0, -64.0f}, towerB = {76.0f, 0, 28.0f};

    gPlaced = {{ST_WELL, hamletPos, 0},
               {ST_HUT, hutA, yawTo(hutA, hamletPos)},
               {ST_HUT, hutB, yawTo(hutB, hamletPos)},
               {ST_HUT, hutC, yawTo(hutC, hamletPos)},
               {ST_CABIN, cabinA, yawTo(cabinA, hamletPos)},
               {ST_CABIN, cabinB, yawTo(cabinB, {0, 0, 0})},
               {ST_RUIN_HOUSE, ruinA, yawTo(ruinA, {0, 0, 0})},
               {ST_RUIN_HOUSE, ruinB, 30.0f},
               {ST_RUIN_TOWER, towerA, yawTo(towerA, {0, 0, 0})},
               {ST_RUIN_TOWER, towerB, yawTo(towerB, {0, 0, 0})}};

    auto nearStruct = [&](float x, float z, float pad) {
        for (const auto& s : gPlaced) {
            if (Vector2Distance({x, z}, {s.pos.x, s.pos.z}) < gShapes[s.kind].reach + pad) return true;
        }

        return false;
    };

    auto treeOk = [&](float x, float z) {
        if (Vector2Length({x, z}) < 6.5f) return false;
        if (nearStruct(x, z, 3.5f) || Vector2Distance({x, z}, {hamletPos.x, hamletPos.z}) < 13.0f) return false;
        if (nearChapel(x, z, 4.0f) || onChapelPath(x, z) || Vector2Distance({x, z}, {chapelYard.x, chapelYard.z}) < 9.0f) return false;
        if (Vector2Distance({x, z}, {circlePos.x, circlePos.z}) < circleClear) return false;

        // a clear path in from the south, where the opening walk comes from

        if (fabsf(x - 1.5f) < 3.5f && z > 0 && z < 20.0f) return false;
        if (fabsf(x) > 92 || fabsf(z) > 92) return false;

        for (const auto& t : trees) {
            if (Vector2Distance({x, z}, {t.pos.x, t.pos.z}) < 1.6f) return false;
        }

        return true;
    };

    const int groveCount = 30;

    for (int g = 0; g < groveCount; g++) {
        Vector2 c = {randf(-85, 85), randf(-85, 85)};
        float radius = randf(5.0f, 13.0f);
        int count = GetRandomValue(6, 16);

        // grove character: cypress stand, broadleaf stand, or a dying patch

        int roll = GetRandomValue(0, 99);
        int main = roll < 55 ? 0 : (roll < 85 ? 1 : 2);

        for (int i = 0; i < count; i++) {
            float a = randf(0, 2 * PI);
            float r = radius * sqrtf(randf(0, 1)) * randf(0.4f, 1.0f);
            float x = c.x + cosf(a) * r;
            float z = c.y + sinf(a) * r;

            if (!treeOk(x, z)) continue;

            int kind = GetRandomValue(0, 99) < 75 ? main : GetRandomValue(0, 2);

            // older, bigger trees in the middle of a grove

            float scale = randf(0.75f, 1.0f) + 0.45f * (1.0f - r / radius);
            trees.push_back({{x, 0, z}, scale, randf(0, 360), kind});
        }
    }

    // a few loners between groves so the gaps don't look empty

    for (int i = 0; i < 45; i++) {
        float x = randf(-90, 90);
        float z = randf(-90, 90);

        if (!treeOk(x, z)) continue;

        int roll = GetRandomValue(0, 99);
        trees.push_back({{x, 0, z}, randf(0.7f, 1.1f), randf(0, 360), roll < 50 ? 0 : (roll < 75 ? 1 : 2)});
    }

    // the edge of the world: a thick wall of old trees all the way round, too dense to push through
    // (kept out of the trees list, since nothing can reach them and collision would only slow down)

    std::vector<Tree> edgeTrees;

    for (float z = -116.0f; z <= 116.0f; z += 2.8f) {
        for (float x = -116.0f; x <= 116.0f; x += 2.8f) {
            float px = x + randf(-1.1f, 1.1f);
            float pz = z + randf(-1.1f, 1.1f);
            float edge = fmaxf(fabsf(px), fabsf(pz));

            if (edge < 94.5f) continue;

            int roll = GetRandomValue(0, 99);
            int kind = roll < 55 ? 0 : (roll < 88 ? 1 : 2);
            float scale = randf(0.9f, 1.25f) + 0.4f * Clamp((edge - 95.0f) / 15.0f, 0.0f, 1.0f);
            edgeTrees.push_back({{px, 0, pz}, scale, randf(0, 360), kind});
        }
    }

    auto nearestTree = [&](float x, float z) {
        float best = 1e9f;

        for (const auto& t : trees) best = fminf(best, Vector2Distance({x, z}, {t.pos.x, t.pos.z}));

        return best;
    };

    // ground cover follows the trees: bushes gather at grove edges, rocks come in little piles,
    // grass grows thickest in the open where light reaches the ground

    std::vector<Prop> props;

    for (int placed = 0, tries = 0; placed < 150 && tries < 20000; tries++) {
        const Tree& t = trees[GetRandomValue(0, (int)trees.size() - 1)];
        float a = randf(0, 2 * PI);
        float r = randf(1.8f, 4.5f);
        float x = t.pos.x + cosf(a) * r;
        float z = t.pos.z + sinf(a) * r;

        if (Vector2Length({x, z}) < 4.5f || nearestTree(x, z) < 1.5f) continue;

        props.push_back({{x, 0, z}, randf(0.6f, 1.4f), randf(0, 360), 1});
        placed++;
    }

    for (int pile = 0; pile < 28; pile++) {
        Vector2 c = {randf(-85, 85), randf(-85, 85)};
        int n = GetRandomValue(1, 4);

        for (int i = 0; i < n; i++) {
            float x = c.x + randf(-2.2f, 2.2f);
            float z = c.y + randf(-2.2f, 2.2f);

            if (Vector2Length({x, z}) < 4.5f || nearestTree(x, z) < 1.8f) continue;

            // one big boulder per pile, the rest smaller

            props.push_back({{x, 0, z}, i == 0 ? randf(1.1f, 1.7f) : randf(0.45f, 0.9f), randf(0, 360), 0});
        }
    }

    for (int placed = 0, tries = 0; placed < 2000 && tries < 40000; tries++) {
        float x = randf(-55, 55);
        float z = randf(-55, 55);
        float open = Clamp((nearestTree(x, z) - 1.0f) / 6.0f, 0.0f, 1.0f);

        if (randf(0, 1) > 0.25f + 0.75f * open) continue;

        props.push_back({{x, 0, z}, randf(0.6f, 1.5f), randf(0, 360), 2});
        placed++;
    }

    // wildflowers grow in patches out in the open where light gets through

    for (int patch = 0, tries = 0; patch < 45 && tries < 4000; tries++) {
        Vector2 c = {randf(-55, 55), randf(-55, 55)};

        if (nearestTree(c.x, c.y) < 4.0f) continue;

        patch++;
        int n = GetRandomValue(8, 26);
        float radius = randf(1.5f, 3.5f);

        for (int i = 0; i < n; i++) {
            float a = randf(0, 2 * PI);
            float r = radius * sqrtf(randf(0, 1));
            float x = c.x + cosf(a) * r;
            float z = c.y + sinf(a) * r;

            if (nearestTree(x, z) < 1.2f) continue;

            props.push_back({{x, 0, z}, randf(0.8f, 1.4f), randf(0, 360), 3});
        }
    }

    // ferns crowd the shade under the trees

    for (int placed = 0, tries = 0; placed < 380 && tries < 20000; tries++) {
        const Tree& t = trees[GetRandomValue(0, (int)trees.size() - 1)];

        if (fabsf(t.pos.x) > 60 || fabsf(t.pos.z) > 60) continue;

        float a = randf(0, 2 * PI);
        float r = randf(1.3f, 5.0f);
        float x = t.pos.x + cosf(a) * r;
        float z = t.pos.z + sinf(a) * r;

        if (Vector2Length({x, z}) < 3.0f || nearestTree(x, z) < 1.1f) continue;

        props.push_back({{x, 0, z}, randf(0.7f, 1.5f), randf(0, 360), 4});
        placed++;
    }

    // mushrooms cling to the bases of trunks, mostly the dead ones

    for (int placed = 0, tries = 0; placed < 170 && tries < 20000; tries++) {
        const Tree& t = trees[GetRandomValue(0, (int)trees.size() - 1)];

        if (t.kind != 2 && GetRandomValue(0, 99) < 55) continue;

        float a = randf(0, 2 * PI);
        float r = randf(0.6f, 1.6f) * t.scale;
        props.push_back({{t.pos.x + cosf(a) * r, 0, t.pos.z + sinf(a) * r}, randf(0.8f, 1.8f), randf(0, 360), 5});
        placed++;
    }

    // tall grass mixes in at the edges of clearings

    for (int placed = 0, tries = 0; placed < 800 && tries < 30000; tries++) {
        float x = randf(-55, 55);
        float z = randf(-55, 55);
        float d = nearestTree(x, z);

        if (d < 2.0f || d > 9.0f || Vector2Length({x, z}) < 2.5f) continue;

        props.push_back({{x, 0, z}, randf(0.7f, 1.3f), randf(0, 360), 6});
        placed++;
    }

    // nothing grows through the chapel floor or inside the circle

    props.erase(std::remove_if(props.begin(), props.end(), [&](const Prop& pr) {
        float ds = Vector2Distance({pr.pos.x, pr.pos.z}, {circlePos.x, circlePos.z});
        bool cover = pr.kind >= 2;
        if (nearStruct(pr.pos.x, pr.pos.z, cover ? 0.3f : 1.5f)) return true;

        return nearChapel(pr.pos.x, pr.pos.z, cover ? 0.0f : 1.5f) || onChapelPath(pr.pos.x, pr.pos.z) || ds < (cover ? 3.0f : 7.5f);
    }), props.end());

    // line grass grows where the grass meshes would have: count them onto a 1m grid and blur that into meadows

    const int grassGrid = 120;
    const float grassHalf = 60.0f;
    std::vector<float> grassDense(grassGrid * grassGrid, 0.0f);
    std::vector<float> grassTall(grassGrid * grassGrid, 0.0f);

    {
        for (const auto& pr : props) {
            int gx = (int)floorf(pr.pos.x + grassHalf);
            int gz = (int)floorf(pr.pos.z + grassHalf);

            if (gx < 0 || gz < 0 || gx >= grassGrid || gz >= grassGrid) continue;

            int c = gz * grassGrid + gx;

            if (pr.kind == 2) grassDense[c] += 1.0f;

            if (pr.kind == 6) {
                grassDense[c] += 0.6f;
                grassTall[c] += 1.0f;
            }
        }

        // box blur, across then down, twice

        auto blurGrid = [&](std::vector<float>& g, int r) {
            std::vector<float> tmp(g.size());

            for (int pass = 0; pass < 2; pass++) {
                for (int z = 0; z < grassGrid; z++) {
                    for (int x = 0; x < grassGrid; x++) {
                        float sum = 0;

                        for (int k = -r; k <= r; k++) sum += g[z * grassGrid + std::clamp(x + k, 0, grassGrid - 1)];

                        tmp[z * grassGrid + x] = sum / (2 * r + 1);
                    }
                }

                for (int z = 0; z < grassGrid; z++) {
                    for (int x = 0; x < grassGrid; x++) {
                        float sum = 0;

                        for (int k = -r; k <= r; k++) sum += tmp[std::clamp(z + k, 0, grassGrid - 1) * grassGrid + x];

                        g[z * grassGrid + x] = sum / (2 * r + 1);
                    }
                }
            }
        };

        blurGrid(grassDense, 2);
        blurGrid(grassTall, 2);

        // an open meadow ends up around 0.2 grass per square metre, so that counts as full

        for (int z = 0; z < grassGrid; z++) {
            for (int x = 0; x < grassGrid; x++) {
                int c = z * grassGrid + x;
                float wx = x + 0.5f - grassHalf;
                float wz = z + 0.5f - grassHalf;
                float d = Clamp(grassDense[c] / 0.2f, 0.0f, 1.0f);

                // nothing through the chapel floor or inside the circle, same as the meshes

                if (insideChapel({wx, 0, wz}, 1.0f) || onChapelPath(wx, wz) || nearStruct(wx, wz, 0.2f) || Vector2Distance({wx, wz}, {circlePos.x, circlePos.z}) < 3.0f) d = 0;

                grassDense[c] = d * d * (3 - 2 * d);
                grassTall[c] = Clamp(grassTall[c] / 0.12f, 0.0f, 1.0f);
            }
        }
    }

    // smooth lookup into one of those grids

    auto grassSample = [&](const std::vector<float>& g, float x, float z) {
        float fx = x + grassHalf - 0.5f;
        float fz = z + grassHalf - 0.5f;

        if (fx < 0 || fz < 0 || fx >= grassGrid - 1 || fz >= grassGrid - 1) return 0.0f;

        int x0 = (int)fx;
        int z0 = (int)fz;
        float a = Lerp(g[z0 * grassGrid + x0], g[z0 * grassGrid + x0 + 1], fx - x0);
        float b = Lerp(g[(z0 + 1) * grassGrid + x0], g[(z0 + 1) * grassGrid + x0 + 1], fx - x0);
        return Lerp(a, b, fz - z0);
    };

    // the stone circle faces back toward the clearing you start in

    const float circleYaw = atan2f(-circlePos.x, -circlePos.z) * RAD2DEG;

    // blender (x, y) on the ground plane to a world point, for a model placed at base with yaw

    auto ruinPoint = [](Vector3 base, float yaw, float bx, float by) {
        float mx = bx;
        float mz = -by;
        float c = cosf(yaw * DEG2RAD);
        float sn = sinf(yaw * DEG2RAD);
        return Vector3{base.x + mx * c + mz * sn, 0, base.z - mx * sn + mz * c};
    };

    auto addCollider = [&](Vector3 base, float yaw, float bx, float by, float r) {
        props.push_back({ruinPoint(base, yaw, bx, by), r, 0, colliderKind});
    };

    // chapel walls: long side walls, the front with its door gap, the turret and the bell tower, pilasters and buttresses

    gChapel.boxes = {{-8.9f, -17.9f, -8.0f, 10.0f}, {8.0f, -17.9f, 8.9f, 10.0f},
                     {-8.9f, -18.4f, -1.8f, -17.0f}, {1.8f, -18.4f, 8.9f, -17.0f},
                     {-10.6f, -18.5f, -8.8f, -16.7f}, {8.9f, -18.3f, 14.3f, -12.9f}};

    for (float y : {-12.0f, -7.0f, -2.0f, 3.0f, 8.0f}) {
        for (float sx = -1; sx <= 1; sx += 2) {
            gChapel.boxes.push_back({sx > 0 ? 7.2f : -8.0f, y - 0.58f, sx > 0 ? 8.0f : -7.2f, y + 0.58f});
            gChapel.boxes.push_back({sx > 0 ? 8.9f : -10.3f, y - 0.5f, sx > 0 ? 10.3f : -8.9f, y + 0.5f});
        }
    }

    for (float deg : {22.0f, 72.0f, 108.0f, 158.0f}) {
        float a = deg * DEG2RAD;
        gChapel.circles.push_back({7.65f * cosf(a), 10.0f + 7.65f * sinf(a), 0.5f});
        gChapel.circles.push_back({9.6f * cosf(a), 10.0f + 9.6f * sinf(a), 0.65f});
    }

    // altar, the statue on its plinth, pews by the door, rubble, fallen column drums, candle stands

    gChapel.boxes.push_back({-1.75f, 12.6f, 1.75f, 14.2f});
    gChapel.boxes.push_back({-1.1f, 15.4f, 1.1f, 17.2f});

    const float pews[7][4] = {{-6.8f, -15.55f, -2.4f, -14.75f}, {-6.8f, -13.75f, -4.4f, -12.95f}, {-6.8f, -11.95f, -2.4f, -11.15f}, {-6.8f, -10.15f, -2.4f, -9.35f},
                              {2.4f, -13.75f, 6.8f, -12.95f}, {2.4f, -11.95f, 6.8f, -11.15f}, {4.4f, -10.15f, 6.8f, -9.35f}};

    for (auto& pw : pews) gChapel.boxes.push_back({pw[0], pw[1], pw[2], pw[3]});

    for (Vector3 c : {Vector3{6.2f, -14.2f, 1.5f}, {-6.4f, 2.2f, 0.95f}, {2.6f, 16.8f, 0.8f}, {-6.8f, -15.6f, 0.7f}, {6.9f, 8.8f, 0.7f},
                      {-4.8f, 8.2f, 0.6f}, {-3.7f, 7.9f, 0.45f}}) {
        gChapel.circles.push_back(c);
    }

    // candle stands: where they are, and where their flames sit (the last one has fallen over)

    const Vector3 candleStands[8] = {{4.8f, 8.6f, 2.24f}, {-4.8f, 8.6f, 2.24f}, {3.0f, 15.2f, 2.6f}, {-3.0f, 15.2f, 2.6f},
                                     {6.6f, -4.5f, 2.24f}, {-6.6f, -4.5f, 2.24f}, {6.6f, 5.5f, 2.24f}, {0.0f, 13.3f, 1.9f}};

    for (int i = 0; i < 7; i++) gChapel.circles.push_back({candleStands[i].x, candleStands[i].y, 0.35f});

    // the fog fills the doorway

    for (float x : {-1.35f, -0.45f, 0.45f, 1.35f}) props.push_back({ruinPoint(chapelPos, chapelYaw, x, -17.45f), 0.5f, 0, gateKind});

    const Vector3 gateCenter = ruinPoint(chapelPos, chapelYaw, 0.0f, -17.45f);
    const Vector3 gateOutside = ruinPoint(chapelPos, chapelYaw, 0.0f, -19.6f);
    const Vector3 gateInside = ruinPoint(chapelPos, chapelYaw, 0.0f, -15.4f);

    // standing stones and the altar in the middle of the circle

    const float standingStones[8][2] = {{5.0f, -0.18f}, {3.64f, 3.43f}, {-0.12f, 5.0f}, {-3.39f, 3.67f}, {-4.99f, 0.28f}, {-3.75f, -3.31f}, {-0.21f, -5.0f}, {3.76f, -3.3f}};

    for (auto& st : standingStones) addCollider(circlePos, circleYaw, st[0], st[1], 0.6f);

    for (float x : {-0.55f, 0.55f}) addCollider(circlePos, circleYaw, x, 0.0f, 0.6f);

    // the chapel comes in pieces so each can get its own material, and the front can be hidden from inside

    enum { CH_SHELL, CH_FACADE, CH_WOOD, CH_IRON, CH_CLOTH, CH_ROOF, CH_GLASS, CH_PARTS };
    const char* chapelFiles[CH_PARTS] = {"models/chapel_shell.glb", "models/chapel_facade.glb", "models/chapel_wood.glb", "models/chapel_iron.glb", "models/chapel_cloth.glb", "models/chapel_roof.glb", "models/chapel_glass.glb"};
    Model chapelParts[CH_PARTS];

    for (int i = 0; i < CH_PARTS; i++) {
        chapelParts[i] = LoadModel(chapelFiles[i]);
        useShader(chapelParts[i], lit);
    }

    // the dark inside the chapel, and the holes in its roof that let light down (the shader assumes the door faces +z)

    {
        float shelterV[4] = {chapelPos.x, chapelPos.z, 1.0f, 12.0f};
        float shaftsV[16];
        const Vector3 holes[4] = {{-3.6f, -6.0f, 2.3f}, {4.2f, 2.0f, 1.8f}, {1.8f, 14.2f, 1.4f}, {5.5f, -14.5f, 3.6f}};

        for (int i = 0; i < 4; i++) {
            Vector3 w = ruinPoint(chapelPos, chapelYaw, holes[i].x, holes[i].y);
            shaftsV[i * 4 + 0] = w.x;
            shaftsV[i * 4 + 1] = w.z;
            shaftsV[i * 4 + 2] = holes[i].z;
            shaftsV[i * 4 + 3] = 0;
        }

        SetShaderValue(lit, shelterLoc, shelterV, SHADER_UNIFORM_VEC4);
        SetShaderValueV(lit, shaftsLoc, shaftsV, SHADER_UNIFORM_VEC4, 4);
    }

    Model circleModel = LoadModel("models/stone_circle.glb");
    Model chestBase = LoadModel("models/chest_base.glb");
    Model chestLid = LoadModel("models/chest_lid.glb");
    useShader(circleModel, lit);
    useShader(chestBase, lit);
    useShader(chestLid, lit);

    // the chest sits in front of the altar, facing out of the circle

    const Vector3 chestPos = ruinPoint(circlePos, circleYaw, 0.0f, -1.4f);
    const float chestYaw = circleYaw;
    const Vector3 lidHinge = ruinPoint(circlePos, circleYaw, 0.0f, -1.4f + 0.28f);
    bool chestOpen = false;
    float lidAngle = 0;
    addCollider(circlePos, circleYaw, 0.0f, -1.4f, 0.45f);

    // sites of grace: rest, level up, and where you rise again after dying

    struct Grace {
        Vector3 pos;
        const char* name;
        bool found;
    };

    std::vector<Grace> graces = {
        {{3.0f, 0, -2.5f}, "Clearing of First Steps", true},
        {Vector3Add(chapelPos, Vector3Scale(chapelFront, 30.0f)), "Chapel Approach", false},
        {Vector3Add(circlePos, Vector3Scale(Vector3Normalize(Vector3Negate(circlePos)), 10.0f)), "Circle of Old Stones", false},
    };

    int lastGrace = 0;

    // still water: a pool by the first grace and the circle's grace, and a long one in front of the chapel
    // (x, z, radius, noise seed for the edge)

    std::vector<Vector4> pools;

    {
        Vector3 g0 = graces[0].pos;
        Vector3 g2 = graces[2].pos;
        Vector3 front = chapelFront;
        Vector3 side = {-front.z, 0, front.x};
        Vector3 c = Vector3Add(chapelPos, Vector3Scale(front, 24.5f));
        Vector3 toCircle = Vector3Normalize(Vector3Subtract(circlePos, g2));
        Vector3 circleSide = {-toCircle.z, 0, toCircle.x};
        Vector3 p2 = Vector3Add(g2, Vector3Scale(circleSide, 4.0f));

        pools.push_back({g0.x + 3.6f, g0.z - 3.4f, 2.4f, 1.3f});
        pools.push_back({c.x - side.x * 5.4f, c.z - side.z * 5.4f, 2.4f, 4.7f});
        pools.push_back({c.x + side.x * 5.6f + front.x * 0.8f, c.z + side.z * 5.6f + front.z * 0.8f, 2.6f, 8.2f});
        pools.push_back({c.x - side.x * 4.8f + front.x * 5.5f, c.z - side.z * 4.8f + front.z * 5.5f, 1.9f, 2.9f});
        pools.push_back({p2.x, p2.z, 2.2f, 6.1f});
    }

    auto inPool = [&](float x, float z) {
        for (const auto& pl : pools) {
            if (Vector2Distance({x, z}, {pl.x, pl.y}) < pl.z * 0.9f) return true;
        }

        return false;
    };

    // nothing grows in the water

    props.erase(std::remove_if(props.begin(), props.end(), [&](const Prop& pr) { return pr.kind < propKinds && inPool(pr.pos.x, pr.pos.z); }), props.end());

    for (int z = 0; z < grassGrid; z++) {
        for (int x = 0; x < grassGrid; x++) {
            if (inPool(x + 0.5f - grassHalf, z + 0.5f - grassHalf)) grassDense[z * grassGrid + x] = 0;
        }
    }

    {
        int poolN = (int)pools.size();
        SetShaderValueV(lit, GetShaderLocation(lit, "pools"), pools.data(), SHADER_UNIFORM_VEC4, poolN);
        SetShaderValue(lit, GetShaderLocation(lit, "poolCount"), &poolN, SHADER_UNIFORM_INT);
        float sres[2] = {(float)screenW, (float)screenH};
        SetShaderValue(lit, GetShaderLocation(lit, "screenRes"), sres, SHADER_UNIFORM_VEC2);
    }

    // the player and every foe get their own copy of the knight model so poses don't clash
    // 5 crimson knights, 4 bandits, 2 brutes, the warden in the chapel, and a rider who only comes at night

    const int knightCount = 5;
    const int banditCount = 4;
    const int bruteCount = 2;
    const int phantomCount = 2;
    const int phantomStart = knightCount + banditCount + bruteCount;
    const int enemyCount = knightCount + banditCount + bruteCount + phantomCount + 2;
    const int bossIdx = enemyCount - 2;
    const int riderIdx = enemyCount - 1;

    Fighter player;
    player.model = LoadModel("models/knight.glb");
    player.isPlayer = true;
    player.tint = WHITE;
    useShader(player.model, lit);

    std::vector<Fighter> enemies(enemyCount);

    for (int i = 0; i < enemyCount; i++) {
        Fighter& e = enemies[i];
        e.model = cloneModel(player.model);
        e.isPlayer = false;
        useShader(e.model, lit);

        if (i < knightCount) {
            e.kind = 0;
            e.name = "crimson knight";
            e.tint = {215, 70, 60, 255};
            e.damageScale = 0.5f;
            e.bleedBuild = 18;
        } else if (i < knightCount + banditCount) {
            // bandits: quick and fragile, in dirty leather-brown

            e.kind = 1;
            e.name = "bandit";
            e.tint = {150, 112, 78, 255};
            e.maxHp = 55;
            e.damageScale = 0.35f;
            e.scale = 0.93f;
            e.speedMul = 1.4f;
            e.animRate = 1.3f;
            e.aggroRange = 26;
            e.emberDrop = 2;
            e.poisonBuild = 25;
        } else if (i < knightCount + banditCount + bruteCount) {
            // brutes: huge, slow, hard to stagger, love a delayed swing

            e.kind = 2;
            e.name = "brute";
            e.tint = {95, 98, 112, 255};
            e.maxHp = 240;
            e.damageScale = 1.1f;
            e.scale = 1.3f;
            e.speedMul = 0.8f;
            e.animRate = 0.8f;
            e.poiseMax = 60;
            e.aggroRange = 16;
            e.emberDrop = 7;
        } else if (i < phantomStart + phantomCount) {
            // phantom knights: the warden calls them up in its second phase

            e.kind = 5;
            e.name = "phantom knight";
            e.tint = {130, 170, 235, 255};
            e.maxHp = 90;
            e.damageScale = 0.45f;
            e.speedMul = 1.1f;
            e.aggroRange = 40;
            e.emberDrop = 1;
        } else if (i == bossIdx) {
            e.kind = 3;
            e.name = "CRIMSON WARDEN";
            e.tint = {205, 45, 38, 255};
            e.maxHp = 1100;
            e.damageScale = 1.4f;
            e.scale = 1.85f;
            e.speedMul = 0.9f;
            e.animRate = 0.75f;
            e.poiseMax = 120;
            e.aggroRange = 11;
            e.emberDrop = 60;
            e.bleedBuild = 20;
        } else {
            e.kind = 4;
            e.name = "NIGHT'S RIDER";
            e.tint = {48, 46, 56, 255};
            e.maxHp = 420;
            e.damageScale = 1.0f;
            e.poiseMax = 9999;
            e.aggroRange = 60;
            e.emberDrop = 35;
            e.bleedBuild = 28;
        }

        e.hp = e.maxHp;
    }

    // the ashen peddler: a fallen knight who sits by the first grace and trades embers for goods

    const Vector3 peddlerPos = Vector3Add(graces[0].pos, {2.6f, 0, -1.8f});
    const float peddlerYaw = atan2f(graces[0].pos.x - peddlerPos.x, graces[0].pos.z - peddlerPos.z) * RAD2DEG;
    Model peddler = cloneModel(player.model);
    useShader(peddler, lit);
    PoseOutput peddlerOut;
    float peddlerFrame = 0;
    int shopSel = 0;
    props.push_back({peddlerPos, 0.5f, 0, colliderKind});

    // the buildings' models

    const char* structFiles[ST_KINDS] = {"models/hut.glb", "models/cabin.glb", "models/ruin_house.glb", "models/ruin_tower.glb", "models/well.glb"};
    Model structModels[ST_KINDS];

    for (int i = 0; i < ST_KINDS; i++) {
        structModels[i] = LoadModel(structFiles[i]);
        useShader(structModels[i], lit);
    }

    // huts and cabins have their roofs apart, so they can lift off while you're inside

    Model hutRoof = LoadModel("models/hut_roof.glb");
    Model cabinRoof = LoadModel("models/cabin_roof.glb");
    useShader(hutRoof, lit);
    useShader(cabinRoof, lit);

    // villagers: folk who stayed in hollowmere, and a woodcutter who won't leave his trees

    struct Villager {
        Model model;
        PoseOutput out;
        Vector3 pos, home, target;
        float yaw = 0, frame = 0, wait = 0, talkT = 0, roam = 6.0f;
        bool walking = false;
        const char* name;
        std::vector<const char*> lines;
        int line = 0;
        Color tint;
    };

    std::vector<Villager> villagers(5);

    {
        const char* names[5] = {"Maren, the well-keeper", "Brother Odo", "Old Tamsin", "Wat, a deserter", "Corwin the woodcutter"};
        const Color tints[5] = {{120, 92, 70, 255}, {78, 70, 88, 255}, {104, 100, 92, 255}, {82, 90, 70, 255}, {112, 76, 52, 255}};
        const Vector3 homes[5] = {Vector3Add(hamletPos, {2.5f, 0, 1.5f}), Vector3Add(hamletPos, {-3.0f, 0, 3.5f}), Vector3Add(hutC, {2.5f, 0, 3.5f}),
                                  Vector3Add(cabinA, {-1.5f, 0, -4.0f}), Vector3Add(cabinB, {-4.0f, 0, -5.0f})};
        const std::vector<const char*> talk[5] = {
            {"The water's still sweet. Strange, with what sleeps in that chapel.", "Folk came here to pray once. Now they come to hide.", "If you go east, mind the bell. It rings on its own some nights."},
            {"I kept the candles in that chapel for thirty years.", "The Warden was a guardian once. Something in the red glass turned him.", "Rest at the graces, child. Grace remembers you, even when I can't."},
            {"Eh? Speak up. The crows took my good ear.", "The deer won't let you near. Clever things. Smarter than knights.", "My husband walked into that wood with a sword. Came back as a horse. Don't ask."},
            {"Don't look at me like that. Half the order ran.", "The Rider comes when the moon's up. I don't stay out after dark.", "There's an old tower to the southwest. Good place to hide. Bad place to sleep."},
            {"Every tree I fell, two grow back red.", "The wild horses like apples. And patience. Mostly patience.", "Lost my axe near the chapel steps. Keep it if you find it."}};

        for (int i = 0; i < 5; i++) {
            Villager& v = villagers[i];
            v.model = cloneModel(player.model);
            useShader(v.model, lit);
            v.home = homes[i];
            v.pos = v.home;
            v.target = v.home;
            v.name = names[i];
            v.lines = talk[i];
            v.tint = tints[i];
            v.wait = randf(0, 4);
            v.roam = i == 4 ? 4.0f : 7.0f;
        }
    }

    // wildlife: deer herds in the meadows, rabbits everywhere, crows on the ruins

    enum { CR_DEER, CR_RABBIT, CR_CROW };

    struct Critter {
        int kind;
        Vector3 pos, home, dir = {0, 0, 1};
        float yaw = 0, speed = 0, phase = 0, timer = 0, alt = 0, hopT = 0;
        int state = 0;
    };

    std::vector<Critter> critters;
    Model deerModel = LoadModel("models/deer.glb");
    Model deerLeg = LoadModel("models/deer_leg.glb");
    Model rabbitModel = LoadModel("models/rabbit.glb");
    Model crowModel = LoadModel("models/crow.glb");
    Model crowWing = LoadModel("models/crow_wing.glb");

    for (Model* m : {&deerModel, &deerLeg, &rabbitModel, &crowModel, &crowWing}) useShader(*m, lit);

    {
        auto openSpot = [&](float minD, float maxD, float clear) {
            for (int tries = 0; tries < 2000; tries++) {
                Vector3 p = {randf(-82, 82), 0, randf(-82, 82)};
                float d = Vector2Length({p.x, p.z});

                if (d < minD || d > maxD || nearestTree(p.x, p.z) < clear || nearStruct(p.x, p.z, 2.0f) || insideChapel(p, 3.0f)) continue;
                if (!blockedAt(p, trees, props)) return p;
            }

            return Vector3{20, 0, 20};
        };

        for (int herd = 0; herd < 4; herd++) {
            Vector3 c = openSpot(22, 80, 4.0f);

            for (int k = 0; k < 3; k++) {
                Critter d;
                d.kind = CR_DEER;
                d.pos = Vector3Add(c, {randf(-2.5f, 2.5f), 0, randf(-2.5f, 2.5f)});

                if (blockedAt(d.pos, trees, props)) d.pos = c;

                d.home = d.pos;
                d.yaw = randf(0, 360);
                d.timer = randf(1, 6);
                critters.push_back(d);
            }
        }

        for (int i = 0; i < 12; i++) {
            Critter r;
            r.kind = CR_RABBIT;
            r.pos = openSpot(10, 85, 1.5f);
            r.home = r.pos;
            r.yaw = randf(0, 360);
            r.timer = randf(0.5f, 4);
            critters.push_back(r);
        }

        const Vector3 roosts[4] = {Vector3Add(chapelPos, Vector3Scale(chapelFront, 22.0f)), Vector3Add(ruinA, {0, 0, 4.5f}), Vector3Add(towerA, {4.0f, 0, 3.0f}), Vector3Add(hamletPos, {6.0f, 0, -5.0f})};

        for (int f = 0; f < 4; f++) {
            for (int k = 0; k < 5; k++) {
                Critter c;
                c.kind = CR_CROW;
                c.home = roosts[f];
                c.pos = Vector3Add(roosts[f], {randf(-2.5f, 2.5f), 0, randf(-2.5f, 2.5f)});
                c.yaw = randf(0, 360);
                c.timer = randf(0.3f, 2.0f);
                c.phase = randf(0, 6.28f);
                critters.push_back(c);
            }
        }
    }

    // aldric slumps against a stone by the circle's grace, later by the chapel's

    const Vector3 aldricSpots[2] = {Vector3Add(graces[2].pos, {-2.4f, 0, 1.6f}), Vector3Add(graces[1].pos, {2.4f, 0, -1.6f})};

    // his summon sign glows on the ground beside the fog wall

    const Vector3 signPos = Vector3Add(gateOutside, Vector3Scale({cosf(chapelYaw * DEG2RAD), 0, -sinf(chapelYaw * DEG2RAD)}, 2.6f));


    // sir aldric: a wounded knight by the circle's grace; help him and he fights beside you at the chapel

    Fighter aldric;
    aldric.model = cloneModel(player.model);
    useShader(aldric.model, lit);
    aldric.ally = true;
    aldric.kind = 6;
    aldric.name = "SIR ALDRIC";
    aldric.tint = {205, 180, 120, 255};
    aldric.maxHp = 340;
    aldric.hp = aldric.maxHp;
    aldric.damageScale = 0.9f;
    aldric.aggroRange = 14;
    aldric.hidden = true;
    aldric.action = DEAD;
    aldric.dropped = true;
    PoseOutput aldricSitOut;
    float aldricFrame = 0;

    // 0 not met, 1 looking for the locket, 2 locket returned (waits at the chapel), 3 warden beaten

    int questStage = 0;
    bool hasLocket = false;
    bool aldricSummoned = false;
    float aldricLeave = 0;
    const int locketBandit = knightCount;

    std::vector<Fighter*> everyone;
    everyone.push_back(&player);

    for (auto& e : enemies) everyone.push_back(&e);

    everyone.push_back(&aldric);

    // skeleton info, and which bones count as upper body for layering the shield over walking legs

    Skeleton sk;
    sk.count = (int)player.model.skeleton.boneCount;
    sk.bones = player.model.skeleton.bones;
    sk.upperMask.resize(sk.count);

    for (int i = 0; i < sk.count; i++) {
        const char* n = sk.bones[i].name;
        bool upper = strncmp(n, "spine", 5) == 0 || strncmp(n, "upperarm", 8) == 0 || strncmp(n, "forearm", 7) == 0 || strncmp(n, "hand", 4) == 0;
        sk.upperMask[i] = upper ? 1.0f : 0.0f;
    }

    // the spine joint, used to find the head wherever the body is (standing, seated, riding)

    int spineBone = 0;
    int handBone = 0;

    for (int i = 0; i < sk.count; i++) {
        if (strcmp(sk.bones[i].name, "spine") == 0) spineBone = i;
        if (strcmp(sk.bones[i].name, "hand.R") == 0) handBone = i;
    }

    // horses: each gets its own model (skinning is per model), sharing one skeleton description

    const int horseCount = 6;
    const int steedIdx = 5;
    std::vector<Horse> horses(horseCount);
    const Color coats[horseCount] = {{190, 118, 78, 255}, {218, 112, 62, 255}, {205, 205, 212, 255}, {92, 86, 84, 255}, {214, 178, 118, 255}, {40, 38, 44, 255}};
    const char* horseNames[horseCount] = {"Bramble", "Cinder", "Ash", "Mire", "Thistle", "black steed"};

    for (int i = 0; i < horseCount; i++) {
        horses[i].model = i == 0 ? LoadModel("models/horse.glb") : cloneModel(horses[0].model);
        horses[i].tint = coats[i];
        useShader(horses[i].model, lit);
    }

    Skeleton hsk;
    hsk.count = (int)horses[0].model.skeleton.boneCount;
    hsk.bones = horses[0].model.skeleton.bones;
    hsk.upperMask.assign(hsk.count, 0.0f);

    // the rider sits on the back, carried along by the chest bone

    int saddleBone = 0;

    for (int i = 0; i < hsk.count; i++) {
        if (strcmp(hsk.bones[i].name, "chest") == 0) saddleBone = i;
    }

    const Vector3 saddleSpot = {0, 1.69f, 0.15f};
    int riding = -1;
    int taming = -1;

    // taming minigame: trust fills while you keep your balance inside the zone

    float trust = 0, bal = 0, balVel = 0, push = 0, pushTimer = 0, grip = 0, tameAge = 0;
    char toastBuf[64] = "";

    auto resetFighter = [&](Fighter& f) {
        f.hp = f.maxHp;
        f.stamina = f.maxStamina;
        f.vel = {0, 0, 0};
        f.knock = {0, 0, 0};
        f.action = NONE;
        f.comboStep = 0;
        f.comboLeft = 0;
        f.blocking = false;
        f.blockWeight = 0;
        f.flashTime = 0;
        f.dropped = false;
        f.lastPose.clear();
        f.fadeTime = 1;
        f.poise = 0;
        f.holdLeft = 0;
        f.aggro = false;
        f.phase = 1;
        f.mSwing = 0;
        f.fp = f.maxFp;
        f.hidden = false;
        f.bleed = 0;
        f.poison = 0;
        f.poisonTime = 0;
    };

    // pickups lying around the forest, and what you're carrying

    std::vector<Item> items;
    int maxFlasks = 4;
    int flasks = 4;
    int embers = 0;
    float healLeft = 0;

    // levels: vigor (health), endurance (stamina), strength (damage), mind (focus)

    int vigor = 10, endurance = 10, strength = 10, mind = 10;

    // sword upgrades (+0 to +5) bought with smithing stones; the peddler sells stones and golden seeds

    int weaponLevel = 0;
    int stones = 0;
    int stonesBought = 0;
    int seedsBought = 0;
    const int maxWeapon = 5;

    // the map: the world split into 64 x 64 squares, each revealed once you've been near it

    const int mapN = 64;
    const float mapHalf = 90.0f;
    const float mapCell = mapHalf * 2.0f / mapN;
    std::array<std::array<bool, 64>, 64> explored{};

    auto mapCellOf = [&](Vector3 p, int& cx, int& cz) {
        cx = (int)((p.x + mapHalf) / mapCell);
        cz = (int)((p.z + mapHalf) / mapCell);
        return cx >= 0 && cz >= 0 && cx < mapN && cz < mapN;
    };

    // what each map square shows: 0 open ground, 1 a few trees, 2 thick woods, 3 rocks, 4 ruins

    std::array<std::array<unsigned char, 64>, 64> terrain{};

    {
        std::array<std::array<int, 64>, 64> treeCount{};
        int cx, cz;

        for (const auto& t : trees) {
            if (mapCellOf(t.pos, cx, cz)) treeCount[cz][cx]++;
        }

        for (int z = 0; z < mapN; z++) {
            for (int x = 0; x < mapN; x++) terrain[z][x] = treeCount[z][x] >= 2 ? 2 : treeCount[z][x] == 1 ? 1 : 0;
        }

        for (const auto& pr : props) {
            if (pr.kind == 0 && mapCellOf(pr.pos, cx, cz) && terrain[cz][cx] == 0) terrain[cz][cx] = 3;
            if ((pr.kind == colliderKind || pr.kind == gateKind) && mapCellOf(pr.pos, cx, cz)) terrain[cz][cx] = 4;
        }

        // walls of the huts, cabins and ruins

        for (const auto& st : gPlaced) {
            float r = gShapes[st.kind].reach;

            for (float ly = -r; ly <= r; ly += 0.5f) {
                for (float lx = -r; lx <= r; lx += 0.5f) {
                    Vector3 w = worldOf(st.pos, st.yaw, lx, ly);

                    if (structSolid(w, 0.0f) && mapCellOf(w, cx, cz)) terrain[cz][cx] = 4;
                }
            }
        }

        // the chapel walls, sampled across its footprint

        for (float ly = -19.0f; ly <= 19.0f; ly += 0.5f) {
            for (float lx = -10.5f; lx <= 10.5f; lx += 0.5f) {
                Vector3 w = ruinPoint(chapelPos, chapelYaw, lx, ly);

                if (chapelSolid(w, 0.0f) && mapCellOf(w, cx, cz)) terrain[cz][cx] = 4;
            }
        }
    }

    int mapSel = 0;

    auto runeLevel = [&]() { return vigor + endurance + strength + mind - 39; };
    auto levelCost = [&]() { return 6 + 2 * runeLevel(); };

    // weapons you own (bit per weapon), the one in hand, and the incantations you know

    int ownedWeapons = 1;
    int curWeapon = 0;
    int knownSpells = 1;
    int curSpell = 0;
    AttackData pAttacks[3] = {attacks[0], attacks[1], attacks[2]};

    // spells scale with mind, not with the blade

    auto spellScale = [&]() { return 1.0f + (mind - 10) * 0.08f; };

    auto equipWeapon = [&](int w) {
        curWeapon = Clamp(w, 0, weaponCount - 1);
        const WeaponInfo& wi = weapons[curWeapon];

        for (int i = 0; i < 3; i++) {
            pAttacks[i] = attacks[i];
            pAttacks[i].damage = attacks[i].damage * wi.dmgMul;
            pAttacks[i].stamina = attacks[i].stamina * wi.staminaMul;
            pAttacks[i].knock = attacks[i].knock * (0.7f + 0.3f * wi.poiseMul);
        }

        player.swingRate = wi.rate;
        player.reachMul = wi.reach;
        player.poiseMul = wi.poiseMul;
        player.bleedBuild = wi.bleed;
        player.poisonBuild = wi.poison;
    };

    auto applyStats = [&]() {
        player.maxHp = 100.0f + (vigor - 10) * 10.0f;
        player.maxStamina = 100.0f + (endurance - 10) * 8.0f;
        player.damageScale = (1.0f + (strength - 10) * 0.07f) * (1.0f + weaponLevel * 0.08f);
        player.maxFp = 50.0f + (mind - 10) * 8.0f;
        equipWeapon(curWeapon);
    };

    // lock-on target, and spell bolts in flight

    Fighter* lockOn = nullptr;

    struct Bolt {
        Vector3 pos;
        Vector3 vel;
        float life;
        float damage;
    };

    std::vector<Bolt> bolts;

    // what sir aldric says, one line at a time

    const char* talkLines[8] = {};
    int talkCount = 0;
    int talkIdx = 0;
    int talkUnnamed = 0;

    // embers you dropped when you died, waiting where you fell

    bool stainActive = false;
    Vector3 stainPos = {0, 0, 0};
    int stainEmbers = 0;

    // the warden and the rider stay dead once beaten; the rider only rides at night

    bool bossDead = false;
    bool riderDead = false;

    // the warden kneels at the altar until you come through the fog; its intro plays once

    bool bossAwake = false;
    bool bossSeen = false;
    bool riderActive = false;

    // time of day: a full day takes eight minutes, starting in the grey morning

    const float dayLength = 480.0f;
    float worldTime = 0.05f * dayLength;

    auto spawnItems = [&]() {
        items.clear();

        for (int kind = 0; kind < 2; kind++) {
            int want = kind == 0 ? 8 : 24;

            for (int placed = 0, tries = 0; placed < want && tries < 4000; tries++) {
                Vector3 p = {randf(-60, 60), 0, randf(-60, 60)};

                if (Vector2Length({p.x, p.z}) < 6.0f || blockedAt(p, trees, props)) continue;

                items.push_back({p, {0, 0, 0}, kind, randf(0, 10), false});
                placed++;
            }
        }
    };

    // where each foe stands guard, picked once per playthrough

    auto placeEnemies = [&]() {
        for (int i = 0; i < enemyCount; i++) {
            Fighter& e = enemies[i];

            if (i == bossIdx) {
                e.home = ruinPoint(chapelPos, chapelYaw, 0.0f, 2.0f);
                continue;
            }

            if (e.kind == 5) {
                e.home = ruinPoint(chapelPos, chapelYaw, i == phantomStart ? -3.0f : 3.0f, -2.0f);
                continue;
            }

            if (i == riderIdx) {
                e.home = {0, 0, 0};
                continue;
            }

            // the first brute guards the chest in the stone circle

            if (e.kind == 2 && i == knightCount + banditCount) {
                e.home = ruinPoint(circlePos, circleYaw, 0.0f, -4.0f);
                continue;
            }

            for (int tries = 0; tries < 200; tries++) {
                float a = (i + randf(0.0f, 0.8f)) / (enemyCount - 2) * 2 * PI;

                // far enough out that the clearing starts quiet

                float r = e.kind == 2 ? randf(40.0f, 70.0f) : randf(32.0f, 60.0f);
                Vector3 p = {cosf(a) * r, 0, sinf(a) * r};

                if (!blockedAt(p, trees, props) && Vector3Distance(p, chapelPos) > 30.0f && Vector3Distance(p, hamletPos) > 18.0f && !nearStruct(p.x, p.z, 3.0f)) {
                    e.home = p;
                    break;
                }
            }
        }
    };

    // everyone back on their feet at their posts (resting or dying does this)

    auto resetEnemies = [&]() {
        for (int i = 0; i < enemyCount; i++) {
            Fighter& e = enemies[i];
            resetFighter(e);
            e.pos = e.home;
            e.facing = i == bossIdx ? chapelYaw : atan2f(-e.pos.x, -e.pos.z) * RAD2DEG;
            e.cooldown = randf(0.5f, 1.5f);
            e.animRate = e.kind == 3 ? 0.75f : e.animRate;
            e.speedMul = e.kind == 3 ? 0.9f : e.speedMul;
            e.lungeMul = 1.0f;

            // a beaten warden stays down

            if (i == bossIdx && bossDead) {
                e.hp = 0;
                e.action = DEAD;
                e.actionFrame = 999;
                e.dropped = true;
            }

            // the rider and the phantoms wait unseen until they're called

            if (i == riderIdx || e.kind == 5) {
                e.hidden = true;
                e.action = DEAD;
                e.dropped = true;
            }

            // a sleeping warden notices nobody

            if (i == bossIdx) e.aggroRange = bossAwake ? 40.0f : 0.0f;
        }

        riderActive = false;
        lockOn = nullptr;
        bolts.clear();

        // a summoned aldric goes back to waiting by the chapel

        aldricSummoned = false;
        aldric.hidden = true;
        aldric.action = DEAD;
        aldric.dropped = true;
    };

    auto newGame = [&]() {
        spawnItems();
        embers = 0;
        maxFlasks = 4;
        flasks = maxFlasks;
        healLeft = 0;
        vigor = endurance = strength = mind = 10;
        weaponLevel = 0;
        stones = 0;
        stonesBought = 0;
        seedsBought = 0;
        ownedWeapons = 1;
        curWeapon = 0;
        knownSpells = 1;
        curSpell = 0;
        questStage = 0;
        hasLocket = false;
        aldricSummoned = false;
        lockOn = nullptr;
        bolts.clear();

        for (auto& row : explored) row.fill(false);

        applyStats();
        resetFighter(player);
        player.pos = Vector3Add(graces[0].pos, {-1.5f, 0, 1.5f});
        player.facing = 0;
        stainActive = false;
        bossDead = false;
        riderDead = false;
        chestOpen = false;
        lidAngle = 0;
        bossAwake = false;
        bossSeen = false;

        for (size_t g = 0; g < graces.size(); g++) graces[g].found = g == 0;

        lastGrace = 0;
        worldTime = 0.05f * dayLength;
        placeEnemies();
        resetEnemies();
    };

    // resting: full health, flasks and focus back, and the woods fill up again

    auto restAtGrace = [&](int g) {
        bossAwake = false;
        lastGrace = g;
        player.hp = player.maxHp;
        player.stamina = player.maxStamina;
        player.fp = player.maxFp;
        flasks = maxFlasks;
        healLeft = 0;

        // resting washes out bleed and poison

        player.bleed = 0;
        player.poison = 0;
        player.poisonTime = 0;
        resetEnemies();
    };

    // dying: your embers stay where you fell, you wake at the last grace you rested at

    auto riseAgain = [&]() {
        bossAwake = false;
        if (embers > 0) {
            stainActive = true;
            stainPos = player.pos;
            stainEmbers = embers;
        } else {
            stainActive = false;
        }

        embers = 0;
        resetFighter(player);
        player.pos = Vector3Add(graces[lastGrace].pos, {-1.5f, 0, 1.5f});
        flasks = maxFlasks;
        healLeft = 0;
        resetEnemies();
    };

    newGame();

    // horses graze in the open meadows, well apart from each other

    auto resetHorses = [&]() {
        riding = -1;
        taming = -1;

        for (int i = 0; i < horseCount; i++) {
            Horse& h = horses[i];

            for (int tries = 0; tries < 3000; tries++) {
                Vector3 p = {randf(-75, 75), 0, randf(-75, 75)};
                float d = Vector2Length({p.x, p.z});

                if (d < 16.0f || d > 78.0f || nearestTree(p.x, p.z) < 5.0f || nearStruct(p.x, p.z, 3.0f)) continue;

                bool crowded = false;

                for (int j = 0; j < i; j++) {
                    if (Vector3Distance(p, horses[j].pos) < 18.0f) crowded = true;
                }

                if (crowded && tries < 2500) continue;

                h.pos = p;
                break;
            }

            h.home = h.pos;
            h.vel = {0, 0, 0};
            h.facing = randf(0, 360);
            h.state = H_GRAZE;
            h.tamed = false;
            h.called = false;
            h.timer = randf(2, 10);
            h.fear = 0;
            h.stamina = 100;
            h.name = "wild horse";
        }

        // your own horse waits by the first grace, already yours

        Horse& mine = horses[0];
        mine.pos = Vector3Add(graces[0].pos, {3.5f, 0, 2.5f});
        mine.home = mine.pos;
        mine.facing = 200.0f;
        mine.tamed = true;
        mine.state = H_TAME;
        mine.grazing = true;
        mine.timer = randf(3, 6);
        mine.name = horseNames[0];
    };

    resetHorses();

    // story: an opening cutscene after NEW GAME, and an ending once the warden falls

    const float introLen = 44.0f;
    const float endLen = 17.0f;
    float cutTime = 0;
    float fadeIn = 0;
    float rainAmount = 1.0f;
    float bossFellTimer = 0;
    bool endingSeen = false;
    Vector3 walkFrom = {1.5f, 0, 16.0f};
    Vector3 walkTo = Vector3Add(graces[0].pos, {-1.5f, 0, 1.8f});

    // save file: levels, embers, graces, what's been beaten and opened, which horses are yours
    // you always wake at your last grace, like dying, so positions aren't stored

    // saves go in application support on mac (appdata on windows) so rebuilding never wipes them

    static char savePathBuf[512] = "crimson_wood.sav";
    char saveDir[400] = "";

    if (const char* appData = getenv("APPDATA")) {
        snprintf(saveDir, sizeof(saveDir), "%s/Crimson Wood", appData);
    } else if (const char* home = getenv("HOME")) {
        if (DirectoryExists(TextFormat("%s/Library/Application Support", home))) snprintf(saveDir, sizeof(saveDir), "%s/Library/Application Support/Crimson Wood", home);
    }

    {
        const char* dir = saveDir;

        if (dir[0]) {
            MakeDirectory(dir);
            snprintf(savePathBuf, sizeof(savePathBuf), "%s/crimson_wood.sav", dir);

            // carry over an old save that sat next to the program

            if (!FileExists(savePathBuf) && FileExists("crimson_wood.sav")) {
                int n = 0;
                unsigned char* data = LoadFileData("crimson_wood.sav", &n);
                SaveFileData(savePathBuf, data, n);
                UnloadFileData(data);
            }
        }
    }

    const char* savePath = savePathBuf;
    bool endingDone = false;

    auto saveGame = [&]() {
        FILE* f = fopen(savePath, "w");

        if (!f) return;

        int tamedMask = 0;

        for (int i = 0; i < horseCount; i++) {
            if (horses[i].tamed) tamedMask |= 1 << i;
        }

        fprintf(f, "crimsonwood 1\n");
        fprintf(f, "%d %d %d %d\n", vigor, endurance, strength, mind);
        fprintf(f, "%d %d\n", embers, maxFlasks);
        fprintf(f, "%d %d %d %d\n", lastGrace, graces[0].found ? 1 : 0, graces[1].found ? 1 : 0, graces[2].found ? 1 : 0);
        fprintf(f, "%d %d %d %d %d\n", bossDead ? 1 : 0, riderDead ? 1 : 0, chestOpen ? 1 : 0, endingDone ? 1 : 0, bossSeen ? 1 : 0);
        fprintf(f, "%d %f\n", tamedMask, worldTime);
        fprintf(f, "%d %f %f %d\n", stainActive ? 1 : 0, stainPos.x, stainPos.z, stainEmbers);
        fprintf(f, "%d %d %d %d\n", weaponLevel, stones, stonesBought, seedsBought);
        fprintf(f, "%d %d %d %d %d %d\n", ownedWeapons, curWeapon, knownSpells, curSpell, questStage, hasLocket ? 1 : 0);

        // explored map squares as one long line of 0s and 1s

        for (int z = 0; z < mapN; z++) {
            for (int x = 0; x < mapN; x++) fputc(explored[z][x] ? '1' : '0', f);
        }

        fputc('\n', f);
        fclose(f);
    };

    // returns false if there's no save (or it's unreadable)

    auto loadGame = [&]() {
        FILE* f = fopen(savePath, "r");

        if (!f) return false;

        int version = 0;
        int v[4], em, mf, lg, gf[3], flags[5], tamedMask, stain, stainE;
        float wt, sx, sz;
        bool ok = fscanf(f, "crimsonwood %d", &version) == 1 && fscanf(f, "%d %d %d %d", &v[0], &v[1], &v[2], &v[3]) == 4 &&
                  fscanf(f, "%d %d", &em, &mf) == 2 && fscanf(f, "%d %d %d %d", &lg, &gf[0], &gf[1], &gf[2]) == 4 &&
                  fscanf(f, "%d %d %d %d %d", &flags[0], &flags[1], &flags[2], &flags[3], &flags[4]) == 5 &&
                  fscanf(f, "%d %f", &tamedMask, &wt) == 2 && fscanf(f, "%d %f %f %d", &stain, &sx, &sz, &stainE) == 4;

        // newer saves also carry the sword, stones and the map (older ones just start those fresh)

        int wl = 0, st = 0, sb = 0, gb = 0;
        bool hasGear = ok && fscanf(f, "%d %d %d %d", &wl, &st, &sb, &gb) == 4;
        // newest saves also carry weapons, spells and aldric's quest

        int ow = 1, cw = 0, ks = 1, cs = 0, qs = 0, hl = 0;
        long mark = ftell(f);
        bool hasQuest = hasGear && fscanf(f, "%d %d %d %d %d %d", &ow, &cw, &ks, &cs, &qs, &hl) == 6;

        if (hasGear && !hasQuest) fseek(f, mark, SEEK_SET);

        static char mapBits[64 * 64 + 2];
        bool hasMap = hasGear && fscanf(f, "%4097s", mapBits) == 1 && strlen(mapBits) == 64 * 64;
        fclose(f);

        if (!ok) return false;

        // start from a fresh world, then lay the save over it

        newGame();
        resetHorses();
        vigor = v[0];
        endurance = v[1];
        strength = v[2];
        mind = v[3];
        applyStats();
        resetFighter(player);
        embers = em;
        maxFlasks = mf;
        flasks = maxFlasks;
        lastGrace = Clamp(lg, 0, (int)graces.size() - 1);

        for (int g = 0; g < 3; g++) graces[g].found = gf[g] != 0 || g == 0;

        bossDead = flags[0] != 0;
        riderDead = flags[1] != 0;
        chestOpen = flags[2] != 0;
        lidAngle = chestOpen ? 1.9f : 0.0f;
        endingDone = flags[3] != 0;
        endingSeen = endingDone || bossDead;
        bossSeen = flags[4] != 0;
        rainAmount = endingDone ? 0.0f : 1.0f;
        worldTime = wt;

        if (hasGear) {
            weaponLevel = Clamp(wl, 0, maxWeapon);
            stones = st;
            stonesBought = sb;
            seedsBought = gb;
            applyStats();
        }

        if (hasQuest) {
            ownedWeapons = ow | 1;
            curWeapon = (ownedWeapons >> cw) & 1 ? Clamp(cw, 0, weaponCount - 1) : 0;
            knownSpells = ks | 1;
            curSpell = (knownSpells >> cs) & 1 ? Clamp(cs, 0, spellCount - 1) : 0;
            questStage = Clamp(qs, 0, 3);
            hasLocket = hl != 0;
            applyStats();
        }

        if (hasMap) {
            for (int z = 0; z < mapN; z++) {
                for (int x = 0; x < mapN; x++) explored[z][x] = mapBits[z * mapN + x] == '1';
            }
        }
        stainActive = stain != 0;
        stainPos = {sx, 0, sz};
        stainEmbers = stainE;

        // your horses wait by the grace you wake at

        for (int i = 0; i < horseCount; i++) {
            Horse& h = horses[i];
            h.tamed = (tamedMask >> i) & 1;

            if (h.tamed) {
                h.name = horseNames[i];
                h.state = H_TAME;
                h.pos = Vector3Add(graces[lastGrace].pos, {3.5f + i * 0.5f, 0, 2.5f + i * 1.5f});
                h.home = h.pos;
            }
        }

        resetEnemies();
        player.pos = Vector3Add(graces[lastGrace].pos, {-1.5f, 0, 1.5f});
        player.facing = 0;
        return true;
    };

    bool saveExists = FileExists(savePath);
    float autosave = 60.0f;

    // title screen state: the game opens on the menu, ESC brings it back

    enum Screen { TITLE, PLAYING, INVENTORY, GRACE, CUTSCENE, ENDING, FOGWALK, BOSSINTRO, PHASE2, SHOP, MAP, DIALOG };
    Screen screen = TITLE;
    bool started = false;
    bool showControls = false;
    bool quit = false;
    int menuSel = 0;
    float titleAge = 0;
    float orbit = 0.6f;
    float camBlend = 1.0f;

    // heavy rain

    std::vector<Drop> rain(1400);

    for (auto& d : rain) {
        d.pos = {randf(-30, 30), randf(0, 25), randf(-30, 30)};
        d.speed = randf(22, 32);
    }

    Vector3 wind = {3.0f, 0, 1.5f};

    // grass is drawn as thin lines over the ascii instead of meshes (false brings the meshes back)

    bool lineGrass = true;

    // layered fog: soft cards standing between the groves, and a thin mist sheet hugging the ground

    Image fogImg = GenImageGradientRadial(128, 128, 0.0f, WHITE, BLANK);
    Texture2D fogTex = LoadTextureFromImage(fogImg);
    UnloadImage(fogImg);
    SetTextureFilter(fogTex, TEXTURE_FILTER_BILINEAR);

    struct FogCard {
        Vector3 pos;
        float size;
        unsigned char alpha;
    };

    std::vector<FogCard> fogCards;

    for (int i = 0; i < 90; i++) {
        float x = randf(-90, 90);
        float z = randf(-90, 90);

        if (Vector2Length({x, z}) < 10.0f) continue;

        fogCards.push_back({{x, randf(1.2f, 3.0f), z}, randf(9.0f, 18.0f), (unsigned char)GetRandomValue(22, 45)});
    }

    Camera3D cam = {};
    cam.up = {0, 1, 0};
    cam.fovy = 50.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    Vector3 camFocus = player.pos;
    float mountCam = 0.0f;

    // camera views, cycled with P: the usual follow cam, a close one over the shoulder, high and overhead, and through your own eyes
    // the arrow keys swing the camera round you (the mouse does it too in first person)

    enum CamMode { CAM_FOLLOW, CAM_CLOSE, CAM_HIGH, CAM_FIRST, CAM_MODES };
    const char* camNames[CAM_MODES] = {"view: follow", "view: over the shoulder", "view: overhead", "view: first person"};
    int camMode = CAM_FOLLOW;
    float camYaw = 0.0f;
    float camYawSm = 0.0f;
    float camPitch = -8.0f;
    bool cursorLocked = false;
    int playerInside = -1;
    Vector3 camPosSm = {0, 0, 0}, camTgtSm = {0, 0, 0};
    bool camSmInit = false;

    // the scene renders into two buffers at once: colour, and the material buffer the ascii pass reads

    RenderTexture2D scene = {};
    Texture2D matTex = {};
    scene.id = rlLoadFramebuffer();
    rlEnableFramebuffer(scene.id);
    scene.texture = {rlLoadTexture(nullptr, screenW, screenH, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 1), screenW, screenH, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    matTex = {rlLoadTexture(nullptr, screenW, screenH, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 1), screenW, screenH, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    scene.depth = {rlLoadTextureDepth(screenW, screenH, true), screenW, screenH, 1, 19};
    rlFramebufferAttach(scene.id, scene.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    rlFramebufferAttach(scene.id, matTex.id, RL_ATTACHMENT_COLOR_CHANNEL1, RL_ATTACHMENT_TEXTURE2D, 0);
    rlFramebufferAttach(scene.id, scene.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);

    if (!rlFramebufferComplete(scene.id)) TraceLog(LOG_WARNING, "scene framebuffer incomplete");

    rlDisableFramebuffer();

    // line grass draws into its own colour buffer but shares the scene's depth, so trees and figures still hide blades behind them

    RenderTexture2D grassRT = {};
    grassRT.id = rlLoadFramebuffer();
    rlEnableFramebuffer(grassRT.id);
    grassRT.texture = {rlLoadTexture(nullptr, screenW, screenH, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 1), screenW, screenH, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    grassRT.depth = scene.depth;
    rlFramebufferAttach(grassRT.id, grassRT.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    rlFramebufferAttach(grassRT.id, scene.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);

    if (!rlFramebufferComplete(grassRT.id)) TraceLog(LOG_WARNING, "grass framebuffer incomplete");

    rlDisableFramebuffer();

    // reflections: the world seen from under the ground, at half size; the ground model carries it in its emission slot
    // so it gets bound whenever the ground draws

    bool reflections = true;
    RenderTexture2D reflRT = LoadRenderTexture(screenW / 2, screenH / 2);
    SetTextureFilter(reflRT.texture, TEXTURE_FILTER_BILINEAR);
    ground.materials[0].maps[MATERIAL_MAP_EMISSION].texture = reflRT.texture;
    lit.locs[SHADER_LOC_MAP_EMISSION] = GetShaderLocation(lit, "reflTex");
    int reflOnLoc = GetShaderLocation(lit, "reflOn");
    int timeNowLoc = GetShaderLocation(lit, "timeNow");
    int rainNowLoc = GetShaderLocation(lit, "rainNow");

    // quarter-size buffers for the glow and the haze that sit on top of the ascii

    const int glowW = screenW / 4;
    const int glowH = screenH / 4;
    RenderTexture2D glowA = LoadRenderTexture(glowW, glowH);
    RenderTexture2D glowB = LoadRenderTexture(glowW, glowH);
    RenderTexture2D hazeA = LoadRenderTexture(glowW, glowH);
    RenderTexture2D hazeB = LoadRenderTexture(glowW, glowH);
    SetTextureFilter(scene.texture, TEXTURE_FILTER_BILINEAR);

    for (RenderTexture2D* rt : {&glowA, &glowB, &hazeA, &hazeB}) SetTextureFilter(rt->texture, TEXTURE_FILTER_BILINEAR);

    Shader downShader = LoadShaderFromMemory(nullptr, downFs);
    Shader blurShader = LoadShaderFromMemory(nullptr, blurFs);
    int downTexelLoc = GetShaderLocation(downShader, "srcTexel");
    int downThreshLoc = GetShaderLocation(downShader, "threshold");
    int downGainLoc = GetShaderLocation(downShader, "gain");
    int blurDirLoc = GetShaderLocation(blurShader, "dir");

    // fireflies drift around you, mostly at night, drawn crisp over the ascii

    struct Firefly {
        Vector3 pos, vel;
        float phase;
    };

    std::vector<Firefly> fireflies(70);

    for (auto& ff : fireflies) ff = {{randf(-18, 18), randf(0.3f, 2.2f), randf(-18, 18)}, {0, 0, 0}, randf(0, 6.28f)};

    Juice juice;
    std::vector<Spark> sparks;
    int playerSwingId = 0;

    // lightning timing

    float flash = 0.0f;
    float nextStrike = randf(6, 14);
    float flicker = 0.0f;

    // live renders of the knight (drawn separately, then put through the ascii pass):
    // a small headshot for the player plate, and a full body turntable for the inventory

    const int headCells = 10;
    const int viewW = 38;
    const int viewH = 48;
    RenderTexture2D portrait = LoadRenderTexture(headCells * hudCell, headCells * hudCell);
    RenderTexture2D charView = LoadRenderTexture(viewW * hudCell, viewH * hudCell);
    float invSpin = 0.0f;

    // inventory cursor: section 0 bag grid, 1 equipment, 2 hotbar

    const int bagCols = 5;
    const int bagRows = 4;
    int invSection = 0;

    // grace menu: rest is automatic, then level up or leave

    int graceIdx = 0;

    // resting: 0 sitting down, 1 seated (menu open), 2 getting back up

    int restStage = 0;
    float restFrame = 0;
    int graceSel = 0;
    bool levelMode = false;
    bool upgradeMode = false;
    int levelSel = 0;
    float steedFlee = 0;

    // shockwaves from the warden's slam

    struct Shock {
        Vector3 pos;
        float age;
    };

    std::vector<Shock> shocks;
    int invIndex = 0;

    // what sits in each bag slot, -1 for empty

    // the bag fills from the front: flasks, embers, stones, then weapons, the locket, and incantations

    auto bagList = [&](int* its, int* cts) {
        int n = 0;

        auto add = [&](int it, int ct) {
            its[n] = it;
            cts[n] = ct;
            n++;
        };

        if (flasks > 0) add(IT_FLASK, flasks);
        if (embers > 0) add(IT_EMBER, embers);
        if (stones > 0) add(IT_STONE, stones);

        for (int w = 0; w < weaponCount; w++) {
            if ((ownedWeapons >> w) & 1) add(weapons[w].item, 1);
        }

        if (hasLocket) add(IT_LOCKET, 1);

        for (int k = 0; k < spellCount; k++) {
            if ((knownSpells >> k) & 1) add(spells[k].item, 1);
        }

        return n;
    };

    auto bagItem = [&](int i) {
        int its[20], cts[20];
        int n = bagList(its, cts);
        return i < n ? its[i] : -1;
    };

    auto bagCount = [&](int i) {
        int its[20], cts[20];
        int n = bagList(its, cts);
        return i < n ? cts[i] : 0;
    };

    auto weaponOf = [&](int item) {
        for (int w = 0; w < weaponCount; w++) {
            if (weapons[w].item == item) return w;
        }

        return -1;
    };

    auto spellOf = [&](int item) {
        for (int k = 0; k < spellCount; k++) {
            if (spells[k].item == item) return k;
        }

        return -1;
    };

    // equipment slots, left column then right column

    const char* equipLabels[8] = {"HEAD", "BODY", "HANDS", "LEGS", "MAIN", "OFF", "ASH", "SPELL"};

    auto equipItem = [&](int i) {
        const int fixed[8] = {IT_HELM, IT_CHEST, IT_HANDS, IT_LEGS, IT_SWORD, IT_SHIELD, IT_ASH, -1};

        if (i == 4) return weapons[curWeapon].item;
        if (i == 7) return spells[curSpell].item;

        return fixed[i];
    };

    // hotbar, keys 1-6

    auto hotItem = [&](int i) {
        const int fixed[6] = {IT_SWORD, IT_SHIELD, IT_FLASK, IT_ASH, -1, -1};

        if (i == 0) return weapons[curWeapon].item;
        if (i == 4) return spells[curSpell].item;

        return fixed[i];
    };

    auto drinkFlask = [&]() {
        if (player.action != NONE || flasks <= 0 || player.hp >= player.maxHp || healLeft > 0) return false;

        flasks--;

        // in the saddle there's no room for the full motion, so it's a quick swig

        if (riding >= 0 || taming >= 0) {
            healLeft = 45.0f;
            sfxUi(S_DRINK);
        } else {
            startAction(player, DRINK, 0.12f);
            player.blocking = false;
        }

        return true;
    };

    // ENTER or a click on something in the inventory: drink it, wield it, or ready it

    auto useItem = [&](int item) {
        if (item == IT_FLASK) {
            if (!drinkFlask()) {
                juice.toast = flasks <= 0 ? "no flasks left" : "you're already at full health";
                juice.toastTime = 1.2f;
            }

            return;
        }

        int w = weaponOf(item);

        if (w >= 0 && w != curWeapon) {
            equipWeapon(w);
            sfx(S_CLANK, player.pos, 0.9f, 0.9f);
            snprintf(toastBuf, sizeof toastBuf, "you take up the %s", weapons[w].name);
            juice.toast = toastBuf;
            juice.toastTime = 1.4f;
            return;
        }

        int k = spellOf(item);

        if (k >= 0 && k != curSpell) {
            curSpell = k;
            sfxUi(S_MENU_SELECT);
            snprintf(toastBuf, sizeof toastBuf, "%s readied", spells[k].name);
            juice.toast = toastBuf;
            juice.toastTime = 1.4f;
        }
    };

    // the flask reaches the helm about half a second in: that's when it heals

    auto sipCheck = [&]() {
        if (player.action == DRINK && !player.swingLanded && player.actionFrame >= 26.0f) {
            player.swingLanded = true;
            healLeft = 45.0f;
            sfxUi(S_DRINK);
        }
    };

    // the warden gets up and the fight is on

    auto wakeBoss = [&]() {
        Fighter& b = enemies[bossIdx];
        bossAwake = true;
        b.aggroRange = 40.0f;
        b.aggro = true;
        b.fadeFrom = b.lastPose;
        b.fadeTime = 0;
        b.fadeLen = 0.3f;
    };

    // seated on a horse: the riding pose, with a sword sweep laid over the upper body mid-swing

    auto seatedPose = [&](Fighter& f) {
        Pose seat;
        sampleLocal(sk, clips.anims[clips.ride], 0, seat);

        if (f.mSwing > 0) {
            float t = Clamp((0.6f - f.mSwing) / 0.6f, 0.0f, 1.0f);
            Pose swing;
            sampleLocal(sk, clips.anims[attacks[1].clip], Lerp(4.0f, 30.0f, t), swing);
            layerPose(seat, swing, sk.upperMask, Clamp(sinf(t * PI) * 2.5f, 0.0f, 1.0f));
        }

        f.lastPose = seat;
        applyPose(sk, seat, f.model, f.out);
    };

    // a swing from the saddle cuts whoever is on that side (or just ahead) during its middle stretch

    auto saddleSwing = [&](Fighter& a, float dt) {
        if (a.mSwing <= 0) return;

        float before = 0.6f - a.mSwing;
        a.mSwing -= dt;
        float t = 0.6f - a.mSwing;

        if (before < 0.14f && t >= 0.14f) sfx(S_SWING, a.pos, 0.9f);

        if (t < 0.18f || t > 0.42f) return;

        Vector3 fwd = forwardOf(a.facing);
        Vector3 right = {fwd.z, 0, -fwd.x};

        for (size_t i = 0; i < everyone.size(); i++) {
            Fighter* t2 = everyone[i];

            if (t2 == &a || t2->action == DEAD || t2->hidden || team(*t2) == team(a)) continue;
            if ((a.hitMask & (1u << i)) || invulnerable(*t2)) continue;

            Vector3 to = Vector3Subtract(t2->pos, a.pos);
            to.y = 0;
            float d = Vector3Length(to);

            if (d > 3.4f + (t2->scale - 1.0f) * 0.6f) continue;

            Vector3 dir = d > 0.01f ? Vector3Scale(to, 1.0f / d) : fwd;

            if (Vector3DotProduct(dir, right) * a.mSide < -0.2f && Vector3DotProduct(dir, fwd) < 0.5f) continue;

            a.hitMask |= 1u << i;
            float damage = (a.isPlayer ? 34.0f : 30.0f) * a.damageScale;

            // a raised shield facing the rider soaks it for stamina

            bool facing = Vector3DotProduct(forwardOf(t2->facing), Vector3Negate(dir)) > 0.3f;

            if (t2->blockWeight > 0.5f && facing && t2->stamina > damage * 0.8f) {
                t2->stamina -= damage * 1.2f;
                t2->staminaDelay = 0.8f;
                t2->knock = Vector3Scale(dir, 2.0f);
                sfx(S_BLOCK, t2->pos, 0.9f);
                burst(sparks, Vector3Add(t2->pos, {0, 1.3f, 0}), 12, 1.0f);
                juice.shake = fmaxf(juice.shake, 0.12f);
                continue;
            }

            landHit(*t2, dir, damage, 5.0f, 40, juice);
            addStatus(*t2, a.bleedBuild, a.poisonBuild, juice, sparks);
            burst(sparks, Vector3Add(t2->pos, {0, 1.2f * t2->scale, 0}), 10, 0.8f);

            if (a.isPlayer) a.fp = fminf(a.maxFp, a.fp + 2.0f);
        }
    };

    // where a rider sits: the saddle spot carried by the horse's chest bone, then lowered by hip height

    auto riderXform = [&](const Horse& h, float lean, Vector3& pos, Quaternion& rot) {
        if ((int)h.out.global.size() <= saddleBone) return false;

        const Transform& g = h.out.global[saddleBone];
        const Transform& b = h.model.skeleton.bindPose[saddleBone];
        Quaternion q = QuaternionMultiply(g.rotation, QuaternionInvert(b.rotation));
        Vector3 seat = Vector3Add(g.translation, Vector3RotateByQuaternion(Vector3Subtract(saddleSpot, b.translation), q));
        Quaternion yaw = QuaternionFromAxisAngle({0, 1, 0}, h.facing * DEG2RAD);
        seat = Vector3Add(h.pos, Vector3RotateByQuaternion(Vector3Scale(seat, horseScale), yaw));
        rot = QuaternionMultiply(yaw, q);

        if (lean != 0) rot = QuaternionMultiply(rot, QuaternionFromAxisAngle({0, 0, 1}, lean));

        pos = Vector3Subtract(seat, Vector3RotateByQuaternion({0, 0.83f, 0}, rot));
        return true;
    };

    while (!WindowShouldClose() && !quit) {
        float realDt = fminf(GetFrameTime(), 0.05f);
        bool closedMenu = false;
        gGateSolid = !bossDead;

        // hitstop: the whole fight freezes for a few frames when a blow lands

        float dt = realDt;

        if (juice.hitstop > 0) {
            juice.hitstop -= realDt;
            dt = 0.0f;
        }

        juice.shake = fmaxf(0.0f, juice.shake - realDt);
        juice.impact = fmaxf(0.0f, juice.impact - realDt);
        juice.bannerTime = fmaxf(0.0f, juice.bannerTime - realDt);
        juice.toastTime = fmaxf(0.0f, juice.toastTime - realDt);

        // title menu: W/S or arrows or mouse to choose, enter/space/click to pick

        const char* menuItems[4];
        int menuCount = 0;

        if ((started && player.action != DEAD) || (!started && saveExists)) menuItems[menuCount++] = "CONTINUE";

        menuItems[menuCount++] = "NEW GAME";
        menuItems[menuCount++] = "CONTROLS";
        menuItems[menuCount++] = "QUIT";

        const int menuTop = screenH / hudCell / 2 + 3;

        if (screen == TITLE) {
            titleAge += realDt;
            orbit += realDt * 0.12f;
            menuSel = Clamp(menuSel, 0, menuCount - 1);
            bool confirm = false;

            if (showControls) {
                if (GetKeyPressed() != 0 || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) showControls = false;
            } else {
                if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) {
                    menuSel = (menuSel + menuCount - 1) % menuCount;
                    sfxUi(S_MENU_MOVE);
                }

                if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) {
                    menuSel = (menuSel + 1) % menuCount;
                    sfxUi(S_MENU_MOVE);
                }
                if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) confirm = true;

                // hovering a menu row selects it, clicking picks it

                Vector2 m = GetMousePosition();
                int row = (int)(m.y / hudCell);

                for (int i = 0; i < menuCount; i++) {
                    if (row == menuTop + i * 2 && fabsf(m.x - screenW / 2.0f) < 120.0f) {
                        if (Vector2Length(GetMouseDelta()) > 0) menuSel = i;
                        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                            menuSel = i;
                            confirm = true;
                        }
                    }
                }
            }

            if (confirm) {
                const char* pick = menuItems[menuSel];
                sfxUi(S_MENU_SELECT);

                if (strcmp(pick, "NEW GAME") == 0) {
                    newGame();
                    resetHorses();
                    started = true;
                    screen = CUTSCENE;
                    cutTime = 0;
                    rainAmount = 1.0f;
                    bossFellTimer = 0;
                    endingSeen = false;
                    player.pos = walkFrom;
                    player.facing = 180.0f;
                    camBlend = 1.0f;
                    camFocus = player.pos;
                } else if (strcmp(pick, "CONTINUE") == 0) {
                    // first continue after launching loads the save; otherwise just unpause

                    if (!started) {
                        if (loadGame()) {
                            started = true;
                            screen = PLAYING;
                            camBlend = 1.0f;
                            camFocus = player.pos;
                            fadeIn = 1.5f;
                        } else {
                            saveExists = false;
                        }
                    } else {
                        screen = PLAYING;
                        camBlend = 0.0f;
                    }
                } else if (strcmp(pick, "CONTROLS") == 0) {
                    showControls = true;
                } else {
                    if (started) saveGame();

                    quit = true;
                }
            }

            // knight idles while the menu is up

            player.vel = {0, 0, 0};

            if (riding < 0 && taming < 0) animateFighter(player, sk, clips, attacks, realDt);
        } else if (screen == INVENTORY) {
            // inventory pauses the fight: WASD/arrows move through the bag, ENTER uses, I/TAB/ESC closes

            if (IsKeyPressed(KEY_I) || IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_ESCAPE)) {
                sfxUi(S_INV_CLOSE);
                screen = PLAYING;
            } else {
                int dx = (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) - (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT));
                int dy = (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) - (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP));

                // the keyboard always drives the bag grid

                if (dx != 0 || dy != 0) {
                    sfxUi(S_MENU_MOVE);

                    if (invSection != 0) invIndex = 0;

                    invSection = 0;
                    int cx = (invIndex % bagCols + dx + bagCols) % bagCols;
                    int cy = (invIndex / bagCols + dy + bagRows) % bagRows;
                    invIndex = cy * bagCols + cx;
                }

                // using a flask from the bag or the hotbar

                int picked = invSection == 0 ? bagItem(invIndex) : invSection == 2 ? hotItem(invIndex) : -1;

                if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) && picked >= 0) useItem(picked);

                // A/D are taken by the grid, so Q/E turn the knight on the stand

                if (IsKeyDown(KEY_Q)) invSpin -= realDt * 2.0f;
                if (IsKeyDown(KEY_E)) invSpin += realDt * 2.0f;
            }

            // slow turntable, and the knight idles while you look

            invSpin += realDt * 0.35f;
            player.vel = {0, 0, 0};
            animateFighter(player, sk, clips, attacks, realDt);
            sipCheck();

            // drinking still heals while the inventory is open

            if (healLeft > 0) {
                float h = fminf(healLeft, 38.0f * realDt);
                healLeft -= h;
                player.hp = fminf(player.maxHp, player.hp + h);
            }
        } else if (screen == FOGWALK) {
            // stepping through the fog wall into the chapel

            cutTime += realDt;
            float u = Clamp(cutTime / 1.3f, 0.0f, 1.0f);
            Vector3 dir = Vector3Normalize(Vector3Subtract(gateInside, gateOutside));
            player.pos = Vector3Lerp(gateOutside, gateInside, u);
            player.facing = atan2f(dir.x, dir.z) * RAD2DEG;
            player.vel = u < 1.0f ? Vector3Scale(dir, 2.6f) : Vector3{0, 0, 0};
            animateFighter(player, sk, clips, attacks, realDt);

            if (u >= 1.0f && aldricSummoned && !aldric.hidden) {
                Vector3 side = {cosf(chapelYaw * DEG2RAD), 0, -sinf(chapelYaw * DEG2RAD)};
                aldric.pos = Vector3Add(gateInside, Vector3Scale(side, 1.6f));
                aldric.vel = {0, 0, 0};
                aldric.facing = player.facing;
            }

            if (u >= 1.0f) {
                if (!bossSeen) {
                    screen = BOSSINTRO;
                    cutTime = 0;
                } else {
                    wakeBoss();
                    screen = PLAYING;
                    closedMenu = true;
                }
            }
        } else if (screen == BOSSINTRO) {
            // the warden rises from its knees at the altar, roars, and its name comes up

            float prev = cutTime;
            cutTime += realDt;
            Fighter& b = enemies[bossIdx];
            player.vel = {0, 0, 0};
            animateFighter(player, sk, clips, attacks, realDt);

            if (cutTime < 4.4f) {
                float rise = Clamp((cutTime - 2.2f) / 2.2f, 0.0f, 1.0f);
                Pose p;
                sampleLocal(sk, clips.anims[clips.sitDown], 32.0f * (1.0f - rise), p);
                b.lastPose = p;
                applyPose(sk, p, b.model, b.out);
            } else {
                if (prev < 4.4f) {
                    b.fadeFrom = b.lastPose;
                    b.fadeTime = 0;
                    b.fadeLen = 0.3f;
                }

                b.vel = {0, 0, 0};
                animateFighter(b, sk, clips, attacks, realDt);
            }

            if (prev < 1.0f && cutTime >= 1.0f) {
                flash = 1.0f;
                flicker = 0.18f;
            }

            if (prev < 4.6f && cutTime >= 4.6f) {
                sfxUi(S_WARDEN_ROAR);
                juice.shake = 0.6f;
                flash = 0.8f;
            }

            bool skip = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ESCAPE);

            if (skip || cutTime >= 7.5f) {
                bossSeen = true;
                wakeBoss();
                screen = PLAYING;
                closedMenu = true;
                saveGame();
            }
        } else if (screen == PHASE2) {
            // half dead, the warden calls up phantom knights from the chapel floor

            float prev = cutTime;
            cutTime += realDt;
            Fighter& b = enemies[bossIdx];
            b.vel = {0, 0, 0};
            animateFighter(b, sk, clips, attacks, realDt);
            player.vel = {0, 0, 0};
            animateFighter(player, sk, clips, attacks, realDt);

            for (float at : {0.3f, 1.7f}) {
                if (prev < at && cutTime >= at) {
                    flash = 1.0f;
                    flicker = 0.18f;
                }
            }

            if (prev < 0.2f && cutTime >= 0.2f) sfxUi(S_WARDEN_ROAR, 0.9f, 0.9f);

            if (prev < 1.6f && cutTime >= 1.6f) {
                sfxUi(S_SUMMON);
                for (int i = phantomStart; i < phantomStart + phantomCount; i++) {
                    Fighter& ph = enemies[i];
                    resetFighter(ph);
                    ph.pos = ph.home;
                    ph.facing = atan2f(player.pos.x - ph.pos.x, player.pos.z - ph.pos.z) * RAD2DEG;
                    ph.aggro = true;
                    ph.cooldown = 1.0f;
                    burst(sparks, Vector3Add(ph.pos, {0, 1.0f, 0}), 30, 1.2f);
                }

                juice.shake = 0.4f;
            }

            for (auto& e : enemies) {
                if (e.kind == 5 && !e.hidden) {
                    e.vel = {0, 0, 0};
                    animateFighter(e, sk, clips, attacks, realDt);
                }
            }

            bool skip = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ESCAPE);

            if ((skip && cutTime > 1.7f) || cutTime >= 3.6f) {
                screen = PLAYING;
                closedMenu = true;
            }
        } else if (screen == CUTSCENE || screen == ENDING) {
            // cutscenes: the world keeps breathing, the camera follows a script; ENTER, SPACE or ESC skips

            float prev = cutTime;
            cutTime += realDt;
            bool skip = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ESCAPE);

            if (screen == CUTSCENE) {
                // the wanderer walks in from the south, then kneels at the first grace

                const float walkStart = 23.0f;
                float walkDist = Vector3Distance(walkFrom, walkTo);
                float walked = Clamp((cutTime - walkStart) * 2.6f, 0.0f, walkDist);
                Vector3 dir = Vector3Normalize(Vector3Subtract(walkTo, walkFrom));

                if (cutTime < 31.0f) {
                    player.pos = Vector3Add(walkFrom, Vector3Scale(dir, walked));
                    player.facing = atan2f(dir.x, dir.z) * RAD2DEG;
                    player.vel = (cutTime > walkStart && walked < walkDist) ? Vector3Scale(dir, 2.6f) : Vector3{0, 0, 0};
                    animateFighter(player, sk, clips, attacks, realDt);
                } else {
                    Vector3 toG = Vector3Subtract(graces[0].pos, player.pos);
                    player.facing = atan2f(toG.x, toG.z) * RAD2DEG;
                    player.vel = {0, 0, 0};

                    float sitLen = (float)(clips.anims[clips.sitDown].keyframeCount - 1);
                    float f = (cutTime - 31.0f) * 60.0f;
                    Pose rest;

                    if (f < sitLen) sampleLocal(sk, clips.anims[clips.sitDown], f, rest);
                    else sampleLocal(sk, clips.anims[clips.sit], fmodf(f - sitLen, (float)(clips.anims[clips.sit].keyframeCount - 1)), rest);

                    if (prev < 31.0f) {
                        player.fadeFrom = player.lastPose;
                        player.fadeTime = 0;
                        player.fadeLen = 0.3f;
                    }

                    if (player.fadeTime < player.fadeLen && player.fadeFrom.size() == rest.size()) {
                        player.fadeTime += realDt;
                        Pose mixed;
                        blendPose(player.fadeFrom, rest, Clamp(player.fadeTime / player.fadeLen, 0.0f, 1.0f), mixed);
                        rest = mixed;
                    }

                    player.lastPose = rest;
                    applyPose(sk, rest, player.model, player.out);
                }

                // the warden stirs in its chapel, lightning on cue, and your horse grazes nearby

                enemies[bossIdx].vel = {0, 0, 0};
                animateFighter(enemies[bossIdx], sk, clips, attacks, realDt);
                animateHorse(horses[0], hsk, hclips, realDt);

                if (prev < 18.5f && cutTime >= 18.5f) {
                    flash = 1.0f;
                    flicker = 0.18f;
                    nextStrike = randf(7, 18);
                }

                if (skip || cutTime >= introLen) {
                    // into the game, standing beside the grace

                    screen = PLAYING;
                    closedMenu = true;
                    player.pos = Vector3Add(graces[0].pos, {-1.5f, 0, 1.5f});
                    player.facing = 0;
                    player.vel = {0, 0, 0};
                    player.fadeFrom = player.lastPose;
                    player.fadeTime = 0;
                    player.fadeLen = 0.3f;
                    camFocus = player.pos;
                    camBlend = 1.0f;
                    fadeIn = 1.5f;
                    juice.toast = "the ruined chapel lies to the east";
                    juice.toastTime = 4.0f;
                }
            } else {
                // ending: the rain thins out and stops

                player.vel = {0, 0, 0};

                if (riding < 0 && taming < 0) animateFighter(player, sk, clips, attacks, realDt);

                rainAmount = Clamp(1.0f - (cutTime - 7.0f) / 4.0f, 0.0f, 1.0f);

                if (skip || cutTime >= endLen) {
                    screen = PLAYING;
                    closedMenu = true;
                    rainAmount = 0;
                    fadeIn = 1.5f;
                    camBlend = 1.0f;
                    juice.toast = "the wood is yours to wander";
                    endingDone = true;
                    saveGame();
                    juice.toastTime = 4.0f;
                }
            }
        } else if (screen == DIALOG) {
            // sir aldric talking: ENTER, SPACE or E for the next line

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_E) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                talkIdx++;
                sfxUi(S_MENU_MOVE, 0.7f);

                if (talkIdx >= talkCount) {
                    screen = PLAYING;
                    closedMenu = true;
                }
            }

            if (IsKeyPressed(KEY_ESCAPE)) {
                screen = PLAYING;
                closedMenu = true;
            }

            player.vel = {0, 0, 0};
            animateFighter(player, sk, clips, attacks, realDt);
        } else if (screen == MAP) {
            // W/S picks a grace you've found, ENTER travels there, M or ESC closes

            std::vector<int> found;

            for (size_t g = 0; g < graces.size(); g++) {
                if (graces[g].found) found.push_back((int)g);
            }

            int n = (int)found.size();

            if (n > 0 && (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))) {
                mapSel = (mapSel + n - 1) % n;
                sfxUi(S_MENU_MOVE);
            }

            if (n > 0 && (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))) {
                mapSel = (mapSel + 1) % n;
                sfxUi(S_MENU_MOVE);
            }

            if (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE)) {
                sfxUi(S_INV_CLOSE);
                screen = PLAYING;
                closedMenu = true;
            } else if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) && n > 0) {
                // you can't travel out of a fight, off a horse, or out through the fog

                bool foesNear = false;

                for (auto& e : enemies) {
                    if (e.action != DEAD && !e.hidden && e.aggro && Vector3Distance(e.pos, player.pos) < 25.0f) foesNear = true;
                }

                if (riding >= 0 || taming >= 0) {
                    juice.toast = "climb down before you travel";
                } else if (bossAwake) {
                    juice.toast = "the fog holds you here";
                } else if (foesNear) {
                    juice.toast = "you can't travel with foes nearby";
                } else {
                    const Grace& g = graces[found[mapSel % n]];
                    player.pos = Vector3Add(g.pos, {-1.5f, 0, 1.5f});
                    player.vel = {0, 0, 0};
                    player.facing = 0;
                    camFocus = player.pos;
                    fadeIn = 1.2f;
                    screen = PLAYING;
                    closedMenu = true;
                    sfxUi(S_FOG, 0.8f);

                    // your horse follows you through

                    for (auto& h : horses) {
                        if (!h.tamed) continue;

                        h.pos = Vector3Add(g.pos, {3.5f, 0, 2.5f});
                        h.vel = {0, 0, 0};
                        h.called = false;
                        h.state = H_TAME;
                        break;
                    }

                    snprintf(toastBuf, sizeof toastBuf, "%s", g.name);
                    juice.toast = toastBuf;
                }

                juice.toastTime = 2.0f;
            }

            animateFighter(player, sk, clips, attacks, realDt);
        } else if (screen == SHOP) {
            // the peddler's wares: W/S to choose, ENTER to buy, ESC or E to leave

            int stonePrice = 10 + 4 * stonesBought;
            int seedPrice = 45 + 25 * seedsBought;

            const int daggerPrice = 60;

            if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) {
                shopSel = (shopSel + 3) % 4;
                sfxUi(S_MENU_MOVE);
            }

            if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) {
                shopSel = (shopSel + 1) % 4;
                sfxUi(S_MENU_MOVE);
            }

            bool leave = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_E) || IsKeyPressed(KEY_BACKSPACE);

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                if (shopSel == 0) {
                    if (embers >= stonePrice) {
                        embers -= stonePrice;
                        stones++;
                        stonesBought++;
                        sfxUi(S_PICK_EMBER, 1.0f, 0.8f);
                        juice.toast = "a smithing stone, cold in the hand";
                        saveGame();
                    } else {
                        juice.toast = "not enough embers";
                    }
                } else if (shopSel == 1) {
                    if (seedsBought >= 2) {
                        juice.toast = "the peddler has no more seeds";
                    } else if (embers >= seedPrice) {
                        embers -= seedPrice;
                        seedsBought++;
                        maxFlasks++;
                        flasks++;
                        sfxUi(S_PICK_FLASK);
                        juice.toast = "golden seed: one more flask";
                        saveGame();
                    } else {
                        juice.toast = "not enough embers";
                    }
                } else if (shopSel == 2) {
                    if (ownedWeapons & 8) {
                        juice.toast = "you already carry the dagger";
                    } else if (embers >= daggerPrice) {
                        embers -= daggerPrice;
                        ownedWeapons |= 8;
                        sfx(S_CLANK, player.pos, 0.9f, 1.3f);
                        juice.toast = "Bloodfang Dagger  (equip it in your bag)";
                        saveGame();
                    } else {
                        juice.toast = "not enough embers";
                    }
                } else {
                    leave = true;
                }

                juice.toastTime = 1.6f;
            }

            if (leave) {
                sfxUi(S_INV_CLOSE);
                screen = PLAYING;
                closedMenu = true;
            }

            player.vel = {0, 0, 0};
            animateFighter(player, sk, clips, attacks, realDt);
        } else if (screen == GRACE) {
            // at a grace: W/S to choose, ENTER to pick; in level up, ENTER spends embers on the chosen stat

            bool up = IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP);
            bool down = IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN);
            bool pick = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
            bool back = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_E) || IsKeyPressed(KEY_BACKSPACE);

            // no menu until you've finished sitting down, none while you get up

            if (restStage != 1) {
                up = down = pick = back = false;
            }

            if (up || down) sfxUi(S_MENU_MOVE);

            if (pick && restStage == 1) sfxUi(S_MENU_SELECT);

            if (back && (levelMode || upgradeMode)) sfxUi(S_MENU_BACK);

            if (upgradeMode) {
                // reinforce the sword: +N needs N stones

                if (pick) {
                    int need = weaponLevel + 1;

                    if (weaponLevel >= maxWeapon) {
                        juice.toast = "the blade can be pushed no further";
                    } else if (stones < need) {
                        juice.toast = "not enough smithing stones";
                    } else {
                        stones -= need;
                        weaponLevel++;
                        applyStats();
                        sfxUi(S_LEVEL, 0.8f, 1.2f);
                        sfx(S_CLANK, player.pos, 1.0f, 0.8f);
                        snprintf(toastBuf, sizeof toastBuf, "weapons +%d", weaponLevel);
                        juice.toast = toastBuf;
                        saveGame();
                    }

                    juice.toastTime = 1.4f;
                }

                if (back) upgradeMode = false;
            } else if (!levelMode) {
                if (up) graceSel = (graceSel + 2) % 3;
                if (down) graceSel = (graceSel + 1) % 3;

                if (pick && graceSel == 0) {
                    levelMode = true;
                    levelSel = 0;
                } else if (pick && graceSel == 1) {
                    upgradeMode = true;
                } else if ((pick && graceSel == 2) || back) {
                    restStage = 2;
                    sfxUi(S_STAND);
                    restFrame = (float)(clips.anims[clips.sitDown].keyframeCount - 1);
                }
            } else {
                if (up) levelSel = (levelSel + 3) % 4;
                if (down) levelSel = (levelSel + 1) % 4;

                if (pick || IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) {
                    int cost = levelCost();

                    if (embers >= cost) {
                        embers -= cost;
                        int* stat[4] = {&vigor, &endurance, &strength, &mind};
                        (*stat[levelSel])++;
                        sfxUi(S_LEVEL);
                        applyStats();
                        player.hp = player.maxHp;
                        player.stamina = player.maxStamina;
                        player.fp = player.maxFp;
                        juice.toast = "you feel stronger";
                        saveGame();
                        juice.toastTime = 1.2f;
                    } else {
                        juice.toast = "not enough embers";
                        juice.toastTime = 1.2f;
                    }
                }

                if (back) levelMode = false;
            }

            // sit down beside the grace, rest there, then get up the same way in reverse

            player.vel = {0, 0, 0};
            float sitLen = (float)(clips.anims[clips.sitDown].keyframeCount - 1);
            float loopLen = (float)(clips.anims[clips.sit].keyframeCount - 1);

            if (restStage == 0) {
                restFrame += realDt * 60.0f;

                if (restFrame >= sitLen) {
                    restStage = 1;
                    restFrame = 0;
                }
            } else if (restStage == 1) {
                restFrame = fmodf(restFrame + realDt * 60.0f, fmaxf(loopLen, 1.0f));
            } else {
                restFrame -= realDt * 60.0f * 1.3f;
            }

            Pose rest;

            if (restStage == 1) sampleLocal(sk, clips.anims[clips.sit], restFrame, rest);
            else sampleLocal(sk, clips.anims[clips.sitDown], Clamp(restFrame, 0.0f, sitLen), rest);

            if (player.fadeTime < player.fadeLen && player.fadeFrom.size() == rest.size()) {
                player.fadeTime += realDt;
                float w = Clamp(player.fadeTime / player.fadeLen, 0.0f, 1.0f);
                Pose mixed;
                blendPose(player.fadeFrom, rest, w * w * (3 - 2 * w), mixed);
                rest = mixed;
            }

            player.lastPose = rest;
            applyPose(sk, rest, player.model, player.out);

            // back on your feet: hand control back, easing into the idle

            if (restStage == 2 && restFrame <= 0) {
                screen = PLAYING;
                closedMenu = true;
                player.fadeFrom = player.lastPose;
                player.fadeTime = 0;
                player.fadeLen = 0.25f;
            }
        } else if (IsKeyPressed(KEY_ESCAPE)) {
            if (started) saveGame();

            screen = TITLE;
            menuSel = 0;
            showControls = false;
        } else if (IsKeyPressed(KEY_M) && player.action != DEAD) {
            screen = MAP;
            mapSel = 0;
            player.vel = {0, 0, 0};
            sfxUi(S_INV_OPEN);
        } else if ((IsKeyPressed(KEY_I) || IsKeyPressed(KEY_TAB)) && player.action == NONE && riding < 0 && taming < 0) {
            screen = INVENTORY;
            sfxUi(S_INV_OPEN);
            invSection = 0;
            invIndex = 0;
            invSpin = 0.0f;
        }

        if (screen == PLAYING && !closedMenu) {
            if (player.action == DEAD && IsKeyPressed(KEY_R)) {
                riseAgain();
                saveGame();
            }

            // autosave every minute of play

            autosave -= dt;

            if (autosave <= 0) {
                autosave = 60.0f;
                saveGame();
            }

            // input: direction relative to the camera (which always looks down -z)

            Vector3 input = {0, 0, 0};

            if (IsKeyDown(KEY_W)) input.z -= 1;
            if (IsKeyDown(KEY_S)) input.z += 1;
            if (IsKeyDown(KEY_A)) input.x -= 1;
            if (IsKeyDown(KEY_D)) input.x += 1;

            bool hasInput = Vector3Length(input) > 0;

            if (hasInput) input = Vector3Normalize(input);

            // P changes the view; arrows (or the mouse, in first person) turn it

            if (IsKeyPressed(KEY_P) && dt > 0) {
                camMode = (camMode + 1) % CAM_MODES;
                juice.toast = camNames[camMode];
                sfxUi(S_MENU_MOVE);

                if (camMode == CAM_FIRST) camPitch = -8.0f;
            }

            if (dt > 0) {
                if (IsKeyDown(KEY_LEFT)) camYaw -= 110.0f * realDt;
                if (IsKeyDown(KEY_RIGHT)) camYaw += 110.0f * realDt;

                if (camMode == CAM_FIRST) {
                    if (IsKeyDown(KEY_UP)) camPitch += 70.0f * realDt;
                    if (IsKeyDown(KEY_DOWN)) camPitch -= 70.0f * realDt;

                    Vector2 md = GetMouseDelta();
                    camYaw += md.x * 0.15f;
                    camPitch -= md.y * 0.12f;
                    camPitch = Clamp(camPitch, -65.0f, 55.0f);
                }
            }

            // so W always means "away from the camera", whichever way it's turned

            {
                float c = camYaw * DEG2RAD;
                input = {input.x * cosf(c) + input.z * sinf(c), 0, -input.x * sinf(c) + input.z * cosf(c)};
            }

            bool attackPressed = IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
            bool dodgePressed = IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_LEFT_CONTROL);
            bool blockHeld = IsKeyDown(KEY_F) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
            bool runHeld = IsKeyDown(KEY_LEFT_SHIFT);
            bool drinkPressed = (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_THREE)) && player.action != DEAD;
            bool castPressed = IsKeyPressed(KEY_C) || IsKeyPressed(KEY_FIVE);
            bool lockPressed = (IsKeyPressed(KEY_Z) || IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) && dt > 0;
            float wheel = GetMouseWheelMove();

            // V switches between the incantations you know

            if (IsKeyPressed(KEY_V) && dt > 0) {
                int next = curSpell;

                for (int k = 1; k <= spellCount; k++) {
                    int c = (curSpell + k) % spellCount;

                    if ((knownSpells >> c) & 1) {
                        next = c;
                        break;
                    }
                }

                if (next != curSpell) {
                    curSpell = next;
                    sfxUi(S_MENU_MOVE);
                    juice.toast = spells[curSpell].name;
                } else {
                    juice.toast = "you know no other incantation";
                }

                juice.toastTime = 1.2f;
            }

            // lock-on: Z or middle click picks the foe nearest the middle of the screen, again to let go,
            // the mouse wheel moves it to the next foe left or right

            auto lockable = [&](const Fighter& e) {
                return e.action != DEAD && !e.hidden && Vector3Distance(e.pos, player.pos) < 22.0f;
            };

            auto screenX = [&](const Fighter& e) { return GetWorldToScreen(Vector3Add(e.pos, {0, 1.2f * e.scale, 0}), cam).x; };

            if (lockPressed) {
                if (lockOn) {
                    lockOn = nullptr;
                } else {
                    float best = 1e9f;

                    for (auto& e : enemies) {
                        if (!lockable(e)) continue;

                        float score = Vector3Distance(e.pos, player.pos) + fabsf(screenX(e) - screenW * 0.5f) / 60.0f;

                        if (score < best) {
                            best = score;
                            lockOn = &e;
                        }
                    }

                    if (!lockOn) {
                        juice.toast = "nothing to lock on to";
                        juice.toastTime = 1.0f;
                    }
                }

                sfxUi(S_MENU_MOVE, 0.6f, lockOn ? 1.2f : 0.9f);
            }

            if (lockOn && wheel != 0 && dt > 0) {
                float cx = screenX(*lockOn);
                Fighter* pick = nullptr;
                float bestGap = 1e9f;

                for (auto& e : enemies) {
                    if (&e == lockOn || !lockable(e)) continue;

                    float gap = (screenX(e) - cx) * (wheel > 0 ? 1.0f : -1.0f);

                    if (gap > 0 && gap < bestGap) {
                        bestGap = gap;
                        pick = &e;
                    }
                }

                if (pick) lockOn = pick;
            }

            // a fallen or far-off target lets go, hopping to another close one if there is one

            if (lockOn && (lockOn->action == DEAD || lockOn->hidden || Vector3Distance(lockOn->pos, player.pos) > 28.0f)) {
                bool died = lockOn->action == DEAD;
                lockOn = nullptr;

                if (died) {
                    float best = 10.0f;

                    for (auto& e : enemies) {
                        float d = Vector3Distance(e.pos, player.pos);

                        if (lockable(e) && e.aggro && d < best) {
                            best = d;
                            lockOn = &e;
                        }
                    }
                }
            }

            // drink a flask: heals over a second or so, not while swinging or rolling

            if (drinkPressed) drinkFlask();

            sipCheck();

            if (healLeft > 0 && player.action != DEAD) {
                float h = fminf(healLeft, 38.0f * dt);
                healLeft -= h;
                player.hp = fminf(player.maxHp, player.hp + h);
            }

            // horses: E to tame a wild one or climb onto your own, E again to get off, G to whistle

            bool mounted = riding >= 0 || taming >= 0;

            auto dismount = [&](bool thrown) {
                int i = riding >= 0 ? riding : taming;
                Horse& h = horses[i];
                Vector3 right = {cosf(h.facing * DEG2RAD), 0, -sinf(h.facing * DEG2RAD)};
                Vector3 spot = h.pos;

                // step off to whichever side is clear

                for (int side = 0; side < 2; side++) {
                    Vector3 p = Vector3Add(h.pos, Vector3Scale(right, side == 0 ? -1.3f : 1.3f));

                    if (!blockedAt(p, trees, props)) {
                        spot = p;
                        break;
                    }
                }

                spot.y = 0;
                player.pos = spot;
                player.vel = {0, 0, 0};
                player.facing = h.facing;
                player.mSwing = 0;
                h.pos.y = 0;
                h.vy = 0;
                h.jumps = 0;
                player.fadeFrom = player.lastPose;
                player.fadeTime = 0;
                player.fadeLen = 0.3f;

                if (riding >= 0) {
                    h.state = H_TAME;
                    h.vel = {0, 0, 0};
                    h.timer = 4.0f;
                } else {
                    h.state = H_FLEE;
                    h.fear = 100.0f;
                    h.timer = randf(4, 6);
                }

                riding = -1;
                taming = -1;

                if (thrown) {
                    Vector3 off = Vector3Subtract(spot, h.pos);
                    Vector3 dir = Vector3Length(off) > 0.01f ? Vector3Normalize(off) : forwardOf(h.facing);
                    stagger(player, dir, 4.0f, 50);
                    sfx(S_LAND, player.pos, 1.0f, 0.85f);
                    player.hp -= 8.0f;
                    player.flashTime = 0.12f;
                    juice.shake = 0.3f;
                    juice.banner = "THROWN";
                    juice.bannerTime = 0.9f;

                    if (player.hp <= 0) startAction(player, DEAD, 0.05f);
                }
            };

            // graces: found by walking near, E to rest at one (not with foes on you)

            bool ePressed = IsKeyPressed(KEY_E) && dt > 0;
            bool usedE = false;

            for (size_t g = 0; g < graces.size(); g++) {
                float d = Vector2Distance({player.pos.x, player.pos.z}, {graces[g].pos.x, graces[g].pos.z});

                if (!graces[g].found && d < 7.0f) {
                    graces[g].found = true;
                    juice.banner = "GRACE DISCOVERED";
                    sfxUi(S_GRACE_FOUND);
                    juice.bannerTime = 1.6f;
                }

                if (ePressed && !usedE && !mounted && player.action == NONE && graces[g].found && d < 2.2f) {
                    usedE = true;
                    bool foesNear = false;

                    for (auto& e : enemies) {
                        if (e.action != DEAD && !e.hidden && e.aggro && Vector3Distance(e.pos, player.pos) < 18.0f) foesNear = true;
                    }

                    if (foesNear) {
                        juice.toast = "you can't rest with foes nearby";
                        juice.toastTime = 1.4f;
                    } else {
                        restAtGrace((int)g);
                        sfxUi(S_SIT);
                        sfxUi(S_REST, 0.8f);
                        saveGame();
                        saveExists = true;
                        screen = GRACE;
                        restStage = 0;
                        restFrame = 0;
                        player.facing = atan2f(graces[g].pos.x - player.pos.x, graces[g].pos.z - player.pos.z) * RAD2DEG;
                        player.fadeFrom = player.lastPose;
                        player.fadeTime = 0;
                        player.fadeLen = 0.3f;
                        graceIdx = (int)g;
                        graceSel = 0;
                        upgradeMode = false;
                        levelMode = false;
                        player.vel = {0, 0, 0};
                        player.blocking = false;
                    }
                }
            }

            // the fog wall at the chapel: E walks you through, and the warden's grace becomes your respawn

            if (ePressed && !usedE && !mounted && !bossDead && player.action == NONE && Vector3Distance(player.pos, gateOutside) < 2.6f) {
                usedE = true;
                screen = FOGWALK;
                sfxUi(S_FOG);
                cutTime = 0;
                graces[1].found = true;
                lastGrace = 1;
                player.blocking = false;
                player.pos = gateOutside;
            }

            // the peddler

            if (ePressed && !usedE && !mounted && player.action == NONE && Vector3Distance(player.pos, peddlerPos) < 2.3f) {
                usedE = true;
                screen = SHOP;
                shopSel = 0;
                player.vel = {0, 0, 0};
                player.blocking = false;
                player.facing = atan2f(peddlerPos.x - player.pos.x, peddlerPos.z - player.pos.z) * RAD2DEG;
                sfxUi(S_INV_OPEN);
            }

            // villagers: a word or two each time you ask

            for (auto& v : villagers) {
                if (ePressed && !usedE && !mounted && player.action == NONE && Vector3Distance(player.pos, v.pos) < 2.3f) {
                    usedE = true;
                    v.talkT = 5.0f;
                    v.line = (v.line + 1) % (int)v.lines.size();
                    v.walking = false;
                    v.wait = 6.0f;
                    player.facing = atan2f(v.pos.x - player.pos.x, v.pos.z - player.pos.z) * RAD2DEG;
                    sfxUi(S_MENU_SELECT);
                }
            }

            // sir aldric: talk to him where he sits

            Vector3 aldricAt = aldricSpots[questStage >= 2 ? 1 : 0];
            bool aldricSeated = !aldricSummoned && !(questStage == 2 && bossAwake);

            if (ePressed && !usedE && !mounted && aldricSeated && player.action == NONE && Vector3Distance(player.pos, aldricAt) < 2.3f) {
                usedE = true;
                talkIdx = 0;
                talkCount = 0;
                talkUnnamed = questStage == 0 ? 1 : 0;

                auto say = [&](const char* line) {
                    if (talkCount < 8) talkLines[talkCount++] = line;
                };

                if (questStage == 0) {
                    say("...another knight? I thought the order was gone.");
                    say("I am Aldric. I came to end the Warden. a bandit's knife ended me first.");
                    say("they took my locket. it is all I have left of her.");
                    say("the one who wears it lurks in the woods. it catches the light, you'll see.");
                    say("bring it back, and I will stand with you against the Warden.");
                    questStage = 1;
                } else if (questStage == 1 && !hasLocket) {
                    say("the bandit with my locket still roams the woods.");
                    say("look for a glint of gold among the leather.");
                } else if (questStage == 1) {
                    say("you found it... thank you, wanderer.");
                    say("take this prayer. Blood Flame. my order burned the rot with it.");
                    say("I'll wait by the chapel. touch my sign beside the fog,");
                    say("and I will fight at your side.");
                    questStage = 2;
                    hasLocket = false;
                    knownSpells |= 2;
                    sfxUi(S_LEVEL, 0.8f, 1.1f);
                } else if (questStage == 2) {
                    say("my sign glows beside the fog. call me when you're ready.");
                } else {
                    say("the rain has stopped. I never thought I would see it.");
                    say("rest, wanderer. you have earned it.");
                }

                screen = DIALOG;
                player.vel = {0, 0, 0};
                player.blocking = false;
                player.facing = atan2f(aldricAt.x - player.pos.x, aldricAt.z - player.pos.z) * RAD2DEG;
                saveGame();
            }

            // his summon sign by the fog

            if (ePressed && !usedE && !mounted && questStage == 2 && !bossDead && !aldricSummoned && player.action == NONE &&
                Vector3Distance(player.pos, signPos) < 1.8f) {
                usedE = true;
                aldricSummoned = true;
                resetFighter(aldric);
                aldric.pos = signPos;
                aldric.home = signPos;
                aldric.facing = player.facing;
                aldric.aggro = false;
                sfx(S_SUMMON, signPos, 1.0f, 1.15f);
                burst(sparks, Vector3Add(signPos, {0, 1.0f, 0}), 30, 1.1f);
                juice.toast = "Sir Aldric answers your call";
                juice.toastTime = 2.5f;
            }

            // the chest in the stone circle: a golden seed (one more flask) and a pile of embers

            if (ePressed && !usedE && !mounted && !chestOpen && player.action == NONE && Vector3Distance(player.pos, chestPos) < 1.9f) {
                usedE = true;
                chestOpen = true;
                sfx(S_CHEST, chestPos);
                saveGame();
                maxFlasks++;
                flasks++;
                embers += 25;
                ownedWeapons |= 2;
                juice.toast = "Ashen Greatsword, a golden seed, +25 embers";
                juice.toastTime = 3.5f;
                juice.banner = "GREATSWORD";
                juice.bannerTime = 1.4f;
                burst(sparks, Vector3Add(chestPos, {0, 0.8f, 0}), 24, 0.9f);
            }

            lidAngle = approach(lidAngle, chestOpen ? 1.9f : 0.0f, 4.0f, dt);

            // walk over your bloodstain to take back the embers you dropped

            if (stainActive && player.action != DEAD && Vector2Distance({player.pos.x, player.pos.z}, {stainPos.x, stainPos.z}) < 1.3f) {
                embers += stainEmbers;
                stainActive = false;
                sfxUi(S_STAIN);
                snprintf(toastBuf, sizeof toastBuf, "recovered %d embers", stainEmbers);
                juice.toast = toastBuf;
                juice.toastTime = 2.0f;
                burst(sparks, Vector3Add(stainPos, {0, 0.6f, 0}), 20, 0.8f);
            }

            // mushroom spores: linger by a patch and the poison creeps in

            if (!mounted && player.action != DEAD && player.poisonTime <= 0 && dt > 0) {
                for (const auto& pr : props) {
                    if (pr.kind != 5) continue;
                    if (Vector2Distance({pr.pos.x, pr.pos.z}, {player.pos.x, player.pos.z}) > 0.35f + 0.35f * pr.scale) continue;

                    if (player.poison < 1.0f) {
                        juice.toast = "spores... the mushrooms are poisonous";
                        juice.toastTime = 1.6f;
                    }

                    addStatus(player, 0, 28.0f * dt, juice, sparks);
                    break;
                }
            }

            bool interact = ePressed && !usedE;

            if (mounted && player.action == HIT && riding >= 0) {
                // in the saddle you ride through a blow instead of flinching

                player.action = NONE;
                player.knock = {0, 0, 0};
            } else if (mounted && (player.action == HIT || player.action == DEAD)) {
                // a blow knocks you out of the saddle

                dismount(false);
                mounted = false;
                juice.toast = "knocked from the saddle";
                juice.toastTime = 1.4f;
            } else if (mounted && interact) {
                bool wasTaming = taming >= 0;
                dismount(false);
                mounted = false;
                juice.toast = wasTaming ? "you let go, and it bolts" : "you climb down";
                juice.toastTime = 1.4f;
            } else if (!mounted && interact && player.action == NONE) {
                int best = -1;
                float bestD = 1.6f;

                for (int i = 0; i < horseCount; i++) {
                    if (horses[i].state == H_FLEE || i == steedIdx) continue;

                    float d = Vector3Distance(player.pos, closestOnHorse(horses[i], player.pos));

                    if (d < bestD) {
                        bestD = d;
                        best = i;
                    }
                }

                if (best >= 0) {
                    Horse& h = horses[best];
                    h.vel = {0, 0, 0};
                    h.called = false;
                    player.vel = {0, 0, 0};
                    player.blocking = false;
                    mounted = true;

                    if (h.tamed) {
                        riding = best;
                        h.state = H_RIDDEN;
                        snprintf(toastBuf, sizeof toastBuf, "you mount %s", h.name);
                        juice.toast = toastBuf;
                        juice.toastTime = 1.4f;
                    } else {
                        // swing up onto a wild one: the minigame starts

                        taming = best;
                        h.state = H_TAMING;
                        sfx(S_WHINNY, h.pos, 1.0f, 1.05f);
                        h.buckFrame = 0;
                        trust = 0;
                        bal = randf(-0.1f, 0.1f);
                        balVel = 0;
                        push = 0;
                        pushTimer = 0.8f;
                        grip = 0;
                        tameAge = 0;
                        juice.banner = "HOLD ON";
                        juice.bannerTime = 1.0f;
                    }
                }
            }

            // whistle: your nearest horse comes trotting over

            if (IsKeyPressed(KEY_G) && !mounted && player.action != DEAD && dt > 0) {
                sfxUi(S_WHISTLE);
                int best = -1;
                float bestD = 1e9f;

                for (int i = 0; i < horseCount; i++) {
                    float d = Vector3Distance(horses[i].pos, player.pos);

                    if (horses[i].tamed && d < bestD) {
                        bestD = d;
                        best = i;
                    }
                }

                if (best >= 0) {
                    horses[best].called = true;
                    sfx(S_WHINNY, horses[best].pos, 1.0f);
                    horses[best].state = H_TAME;
                    snprintf(toastBuf, sizeof toastBuf, "you whistle for %s", horses[best].name);
                    juice.toast = toastBuf;
                } else {
                    juice.toast = "you whistle, but nothing answers";
                }

                juice.toastTime = 1.4f;
            }

            // nearest living enemy in front, for aim assist and facing while blocking

            Fighter* target = nullptr;
            float bestDist = 1e9f;

            for (auto& e : enemies) {
                if (e.action == DEAD) continue;

                float d = Vector3Distance(e.pos, player.pos);

                if (d < bestDist) {
                    bestDist = d;
                    target = &e;
                }
            }

            auto aimAttack = [&]() {
                if (lockOn) {
                    turnToward(player, Vector3Subtract(lockOn->pos, player.pos), 1000.0f, 1.0f);
                } else if (hasInput) {
                    turnToward(player, input, 1000.0f, 1.0f);
                } else if (target && bestDist < 4.5f) {
                    Vector3 to = Vector3Subtract(target->pos, player.pos);

                    if (Vector3DotProduct(Vector3Normalize(to), forwardOf(player.facing)) > -0.35f) turnToward(player, to, 1000.0f, 1.0f);
                }
            };

            if (!mounted && player.action != DEAD && dt > 0) {
                // attack: start the combo, or buffer the next hit if already swinging

                if (attackPressed) {
                    bool rollRecovered = player.action == ROLL && player.actionFrame >= 34;

                    if ((player.action == NONE || rollRecovered) && spendStamina(player, pAttacks[0].stamina)) {
                        aimAttack();
                        startAction(player, ATTACK, 0.08f);
                        player.comboStep = 0;
                        player.blocking = false;
                        playerSwingId++;
                    } else if (player.action == ATTACK) {
                        player.queued = 0.35f;
                    }
                }

                // ash of war: a whirling slash that hits everything around you, costs focus

                if (IsKeyPressed(KEY_X)) {
                    bool can = player.action == NONE || (player.action == ATTACK && player.actionFrame >= attacks[player.comboStep].cancel);
                    float cost = weapons[curWeapon].ashFp;

                    if (can && player.fp >= cost && spendStamina(player, 20)) {
                        player.fp -= cost;
                        aimAttack();
                        player.blocking = false;
                        player.skillKind = curWeapon;

                        // each weapon's ash borrows a different swing: spin, overhead chop, thrust, sweep

                        const int ashClips[weaponCount] = {-1, clips.slash, clips.slash3, clips.slash2};
                        player.skillClip = ashClips[curWeapon];
                        startAction(player, SKILL, 0.06f);
                        player.comboStep = 0;
                    } else if (can && player.fp < cost) {
                        juice.toast = "not enough focus";
                        juice.toastTime = 1.0f;
                    }
                }

                // incantation: C casts whichever one is readied

                if (castPressed) {
                    bool can = player.action == NONE || (player.action == ATTACK && player.actionFrame >= attacks[player.comboStep].cancel);
                    const SpellInfo& sp = spells[curSpell];

                    if (can && player.fp >= sp.fp && spendStamina(player, 10)) {
                        player.fp -= sp.fp;
                        aimAttack();
                        player.blocking = false;
                        player.skillKind = curSpell;
                        player.skillClip = curSpell == 0 ? clips.slash3 : clips.slash;
                        startAction(player, CAST, 0.08f);
                        sfx(S_SKILL, player.pos, 0.6f, curSpell == 0 ? 1.3f : 0.8f);
                    } else if (can) {
                        juice.toast = "not enough focus";
                        juice.toastTime = 1.0f;
                    }
                }

                // dodge roll: also cancels the end of an attack or a stagger

                if (dodgePressed) {
                    bool canRoll = player.action == NONE;

                    if (player.action == ATTACK && player.actionFrame >= attacks[player.comboStep].cancel) canRoll = true;
                    if (player.action == HIT && player.actionFrame >= 18) canRoll = true;
                    if (player.action == ROLL && player.actionFrame >= 36) canRoll = true;
                    if (player.action == CAST && player.actionFrame >= 30) canRoll = true;

                    if (canRoll && spendStamina(player, 24)) {
                        player.rollDir = hasInput ? input : forwardOf(player.facing);
                        turnToward(player, player.rollDir, 1000.0f, 1.0f);
                        player.blocking = false;
                        startAction(player, ROLL, 0.06f);
                    }
                }

                // block: hold to keep the shield up, the first moment of raising it is a parry

                bool wasBlocking = player.blocking;
                player.blocking = blockHeld && player.action == NONE;
                player.blockHeld = player.blocking && wasBlocking ? player.blockHeld + dt : 0.0f;
            }

            // movement: accelerate toward the wanted velocity instead of snapping to it

            if (mounted && riding >= 0) {
                // riding: the horse turns toward where you steer, SHIFT to gallop

                Horse& h = horses[riding];
                bool gallop = runHeld && hasInput && h.stamina > 1.0f;
                float want = hasInput ? (gallop ? horseGallop : horseWalk) : 0.0f;
                float cur = Vector3Length(h.vel);
                float sp = approach(cur, want, want > cur ? 1.4f : 2.6f, dt);

                if (hasInput) {
                    float nf = turnAngle(h.facing, input, gallop ? 2.6f : 4.5f, dt);

                    if (!horseBlocked(h.pos, nf, trees, props) || horseBlocked(h.pos, h.facing, trees, props)) h.facing = nf;
                }

                h.vel = Vector3Scale(forwardOf(h.facing), sp);

                if (!moveHorse(h, Vector3Scale(h.vel, dt), trees, props)) {
                    if (sp > 6.0f) juice.shake = fmaxf(juice.shake, 0.2f);

                    h.vel = Vector3Scale(h.vel, 0.2f);
                }

                // galloping tires the horse, walking lets it recover

                if (gallop && sp > horseWalk + 0.5f) h.stamina = fmaxf(0.0f, h.stamina - 11.0f * dt);
                else h.stamina = fminf(100.0f, h.stamina + 16.0f * dt);

                // ride an enemy down at a gallop

                if (sp > 7.0f) {
                    Vector3 chest = Vector3Add(h.pos, Vector3Scale(forwardOf(h.facing), 1.1f));

                    for (auto& e : enemies) {
                        if (e.action == DEAD || e.action == HIT) continue;
                        if (Vector3Distance(e.pos, chest) > 1.3f) continue;

                        Vector3 side = Vector3Subtract(e.pos, h.pos);
                        side.y = 0;
                        Vector3 dir = Vector3Normalize(Vector3Add(forwardOf(h.facing), Vector3Scale(Vector3Normalize(side), 0.6f)));
                        e.hp -= 25.0f;
                        e.flashTime = 0.12f;

                        if (e.hp <= 0) {
                            e.knock = Vector3Scale(dir, 9.0f);
                            e.blocking = false;
                            startAction(e, DEAD, 0.05f);
                        } else {
                            stagger(e, dir, 8.0f, 50);
                        }

                        juice.hitstop = fmaxf(juice.hitstop, 0.08f);
                        juice.shake = fmaxf(juice.shake, 0.25f);
                        juice.impact = 0.05f;
                        burst(sparks, Vector3Add(e.pos, {0, 1.2f, 0}), 10, 0.8f);
                        h.vel = Vector3Scale(h.vel, 0.75f);
                    }
                }

                // swing at whatever is beside you as you ride past

                if ((IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) && player.mSwing <= 0 && spendStamina(player, 12)) {
                    player.mSwing = 0.6f;
                    player.hitMask = 0;
                    player.mSide = -player.mSide;
                    float bestE = 5.0f;
                    Vector3 fwd = forwardOf(h.facing);
                    Vector3 right = {fwd.z, 0, -fwd.x};

                    for (auto& e : enemies) {
                        if (e.action == DEAD || e.hidden) continue;

                        Vector3 to = Vector3Subtract(e.pos, h.pos);
                        to.y = 0;
                        float d = Vector3Length(to);

                        if (d < bestE) {
                            bestE = d;
                            player.mSide = Vector3DotProduct(to, right) >= 0 ? 1.0f : -1.0f;
                        }
                    }
                }

                // F to jump, and again in the air to jump off nothing at all

                if (IsKeyPressed(KEY_F)) {
                    if (h.pos.y <= 0.001f) {
                        h.vy = 7.5f;
                        h.jumps = 1;
                        sfx(S_HJUMP, h.pos);
                    } else if (h.jumps == 1) {
                        h.vy = 7.0f;
                        h.jumps = 2;
                        sfx(S_FOG, h.pos, 0.5f, 1.6f);
                        burst(sparks, Vector3Add(h.pos, {0, 0.4f, 0}), 22, 0.9f);
                    }
                }

                h.vy -= 24.0f * dt;
                h.pos.y += h.vy * dt;

                if (h.pos.y <= 0) {
                    if (h.jumps > 0) {
                        juice.shake = fmaxf(juice.shake, 0.08f);
                        sfx(S_LAND, h.pos, 1.0f, 0.7f);
                    }

                    h.pos.y = 0;
                    h.vy = 0;
                    h.jumps = 0;
                }

                player.pos = h.pos;
                player.facing = h.facing;
                player.vel = h.vel;
            } else if (mounted) {
                // taming: the horse bucks and spins, you lean against it with A/D

                Horse& h = horses[taming];
                tameAge += dt;

                // the buck speeds up as it tires of you

                float prevBuck = h.buckFrame;
                float buckLen = (float)(hclips.anims[hclips.buck].keyframeCount - 1);
                h.buckFrame += dt * 60.0f * (1.0f + trust / 160.0f);
                bool wrapped = h.buckFrame >= buckLen;

                if (wrapped) h.buckFrame -= buckLen;

                auto crossed = [&](float f) { return wrapped ? (prevBuck < f || h.buckFrame >= f) : (prevBuck < f && h.buckFrame >= f); };

                // jolts at the top of the rear and on the back kick, harder as trust grows

                float hard = 0.6f + trust / 100.0f;
                float gripK = grip > 0 ? 0.35f : 1.0f;

                if (crossed(22.0f)) balVel += (GetRandomValue(0, 1) ? 1.0f : -1.0f) * 0.9f * hard * gripK;

                if (crossed(22.0f)) sfx(S_BUCK, h.pos, 0.9f, randf(0.95f, 1.08f));

                if (crossed(52.0f)) {
                    balVel += (GetRandomValue(0, 1) ? 1.0f : -1.0f) * 1.5f * hard * gripK;
                    juice.shake = fmaxf(juice.shake, 0.15f);
                }

                // a steady shove that keeps changing sides

                pushTimer -= dt;

                if (pushTimer <= 0) {
                    push = randf(0.5f, 1.0f) * (GetRandomValue(0, 1) ? 1.0f : -1.0f) * (1.2f + trust / 60.0f);
                    pushTimer = randf(0.4f, 1.0f);
                }

                // lean, and SPACE to grip the mane for a moment (costs stamina)

                float lean = (IsKeyDown(KEY_D) ? 1.0f : 0.0f) - (IsKeyDown(KEY_A) ? 1.0f : 0.0f);

                if (IsKeyPressed(KEY_SPACE) && grip <= 0 && spendStamina(player, 22)) grip = 0.8f;

                grip = fmaxf(0.0f, grip - dt);
                balVel += (push * gripK + lean * 4.2f) * dt;
                balVel *= expf(-2.2f * dt);
                bal += balVel * dt;

                // trust grows while you stay centred, slips away when you don't

                float zone = 0.4f - 0.14f * trust / 100.0f;

                if (fabsf(bal) < zone) trust = fminf(100.0f, trust + 12.0f * dt);
                else trust = fmaxf(0.0f, trust - 6.0f * dt);

                float nf = h.facing + sinf(tameAge * 1.3f) * 50.0f * dt;

                if (!horseBlocked(h.pos, nf, trees, props)) h.facing = nf;

                h.vel = {0, 0, 0};
                player.pos = h.pos;
                player.facing = h.facing;
                player.vel = {0, 0, 0};

                if (fabsf(bal) >= 1.0f) {
                    dismount(true);
                    mounted = false;
                } else if (trust >= 100.0f) {
                    h.tamed = true;
                    h.name = horseNames[taming];
                    saveGame();
                    h.state = H_RIDDEN;
                    h.fear = 0;
                    riding = taming;
                    taming = -1;
                    juice.banner = "TAMED";
                    sfx(S_SNORT, h.pos);
                    juice.bannerTime = 1.2f;
                    snprintf(toastBuf, sizeof toastBuf, "%s is yours now", h.name);
                    juice.toast = toastBuf;
                    juice.toastTime = 3.0f;
                }
            } else if (player.action == NONE) {
                bool running = runHeld && hasInput && !player.blocking && player.stamina > 1.0f;
                float speed = player.blocking ? 1.4f : (running ? runSpeed : walkSpeed);
                Vector3 want = Vector3Scale(input, hasInput ? speed : 0.0f);
                float rate = hasInput ? 9.0f : 12.0f;
                player.vel.x = approach(player.vel.x, want.x, rate, dt);
                player.vel.z = approach(player.vel.z, want.z, rate, dt);

                if (running && dt > 0) {
                    player.stamina = fmaxf(0.0f, player.stamina - 10.0f * dt);
                    player.staminaDelay = 0.5f;
                }

                moveFighter(player, Vector3Scale(player.vel, dt), trees, props, everyone);

                // face where you're going, or keep the shield toward the nearest enemy; locked on you face your target
                // and circle it, unless you break into a run

                if (lockOn && !running) {
                    turnToward(player, Vector3Subtract(lockOn->pos, player.pos), 12.0f, dt);
                } else if (player.blocking && target && bestDist < 7.0f) {
                    turnToward(player, Vector3Subtract(target->pos, player.pos), 10.0f, dt);
                } else if (Vector3Length(player.vel) > 0.2f) {
                    turnToward(player, player.vel, 10.0f, dt);
                }
            } else if (player.action == ROLL) {
                // roll speed rises and falls over the tumble

                float t = Clamp(player.actionFrame / 45.0f, 0.0f, 1.0f);
                float v = 4.4f * PI / (2.0f * 0.75f) * sinf(PI * t);
                player.vel = Vector3Scale(player.rollDir, v);
                moveFighter(player, Vector3Scale(player.vel, dt), trees, props, everyone);
            } else {
                player.vel.x = approach(player.vel.x, 0, 14.0f, dt);
                player.vel.z = approach(player.vel.z, 0, 14.0f, dt);

                // you can still steer the opening of a swing a little

                if (player.action == ATTACK && player.actionFrame < 10 && hasInput) turnToward(player, input, 6.0f, dt);
            }

            // on foot you walk around horses, not through them

            if (!mounted) {
                for (int hi = 0; hi < horseCount; hi++) {
                    Horse& h = horses[hi];

                    if (hi == steedIdx && !riderActive && steedFlee <= 0) continue;

                    Vector3 c = closestOnHorse(h, player.pos);
                    Vector3 off = Vector3Subtract(player.pos, c);
                    off.y = 0;
                    float d = Vector3Length(off);

                    if (d < 0.8f && d > 0.001f) {
                        Vector3 np = Vector3Add(c, Vector3Scale(off, 0.8f / d));

                        if (!blockedAt(np, trees, props)) player.pos = np;
                    }
                }
            }

            // horses: wild ones graze, wander and spook; tame ones wait for you or come when called

            float playerSpeed = Vector3Length({player.vel.x, 0, player.vel.z});

            for (int i = 0; i < horseCount; i++) {
                Horse& h = horses[i];

                if (i == riding || i == taming || i == steedIdx) continue;

                float d = Vector3Distance(h.pos, player.pos);
                Vector3 away = Vector3Subtract(h.pos, player.pos);
                away.y = 0;

                // fear: rushing in, swinging a sword or a fight nearby spooks it, standing still calms it

                if (!h.tamed && player.action != DEAD) {
                    float scare = 0;

                    if (playerSpeed > 3.6f && d < 15.0f) scare += 70.0f;
                    else if (playerSpeed > 0.3f && d < 5.0f) scare += 12.0f;

                    if (player.action == ATTACK && d < 9.0f) scare += 60.0f;

                    for (auto& e : enemies) {
                        if (e.action != DEAD && Vector3Distance(e.pos, h.pos) < 5.0f) scare += 25.0f;
                    }

                    h.fear = Clamp(h.fear + (scare > 0 ? scare : -12.0f) * dt, 0.0f, 100.0f);

                    if (h.fear >= 100.0f && h.state != H_FLEE) {
                        sfx(S_WHINNY, h.pos, 1.0f, randf(0.95f, 1.08f));
                        h.state = H_FLEE;
                        h.timer = randf(4, 6);
                    }
                }

                float want = 0;
                float turnRate = 3.0f;
                Vector3 dir = forwardOf(h.facing);

                if (h.state == H_GRAZE) {
                    h.timer -= dt;

                    if (h.timer <= 0) {
                        // wander off to another patch of grass near home

                        h.state = H_WANDER;
                        h.timer = 9.0f;
                        h.target = h.pos;

                        for (int t = 0; t < 20; t++) {
                            Vector3 p = Vector3Add(h.home, {randf(-10, 10), 0, randf(-10, 10)});

                            if (!blockedAt(p, trees, props)) {
                                h.target = p;
                                break;
                            }
                        }
                    }
                } else if (h.state == H_WANDER) {
                    Vector3 to = Vector3Subtract(h.target, h.pos);
                    to.y = 0;
                    h.timer -= dt;

                    if (Vector3Length(to) < 1.0f || h.timer <= 0) {
                        h.state = H_GRAZE;
                        h.timer = randf(5, 12);
                    } else {
                        dir = to;
                        want = 1.3f;
                        turnRate = 2.0f;
                    }
                } else if (h.state == H_FLEE) {
                    h.timer -= dt;
                    dir = Vector3Length(away) > 0.1f ? away : dir;

                    // don't run off the edge of the world

                    if (Vector2Length({h.pos.x, h.pos.z}) > 80.0f) dir = {-h.pos.x, 0, -h.pos.z};

                    want = 9.0f;
                    turnRate = 3.5f;

                    if (h.timer <= 0) {
                        h.state = h.tamed ? H_TAME : H_GRAZE;
                        h.timer = randf(3, 6);
                        h.fear = 50.0f;
                        h.home = h.pos;
                    }
                } else if (h.state == H_TAME) {
                    h.timer -= dt;

                    if (h.timer <= 0) {
                        h.grazing = !h.grazing;
                        h.timer = randf(4, 9);
                    }

                    if (h.called) {
                        Vector3 to = Vector3Subtract(player.pos, h.pos);
                        to.y = 0;
                        float dl = Vector3Length(to);

                        if (dl < 3.2f) {
                            h.called = false;
                        } else {
                            dir = to;
                            want = dl > 10.0f ? 8.0f : 3.0f;
                            turnRate = 4.0f;
                            h.grazing = false;
                        }
                    }
                }

                float cur = Vector3Length(h.vel);
                float sp = approach(cur, want, want > cur ? 2.0f : 3.0f, dt);

                if (want > 0) {
                    float nf = turnAngle(h.facing, dir, turnRate, dt);

                    if (!horseBlocked(h.pos, nf, trees, props) || horseBlocked(h.pos, h.facing, trees, props)) h.facing = nf;
                }

                h.vel = Vector3Scale(forwardOf(h.facing), sp);

                if (sp > 0.01f && !moveHorse(h, Vector3Scale(h.vel, dt), trees, props)) {
                    // nose around whatever is in the way

                    h.vel = {0, 0, 0};
                    h.facing += (i % 2 ? 1.0f : -1.0f) * 120.0f * dt;

                    if (h.state == H_WANDER) {
                        h.state = H_GRAZE;
                        h.timer = randf(3, 6);
                    }
                }
            }

            // grazing horses snort now and then

            for (int i = 0; i < horseCount; i++) {
                Horse& h = horses[i];

                if (i == steedIdx || h.grazeW < 0.5f || Vector3Distance(h.pos, player.pos) > 22.0f) continue;

                if (randf(0, 1) < 0.12f * dt) sfx(S_SNORT, h.pos, 0.8f, randf(0.92f, 1.1f));
            }

            // villagers wander near home, and stop to face you when you come close

            for (auto& v : villagers) {
                float pd = Vector3Distance(v.pos, player.pos);
                v.talkT = fmaxf(0.0f, v.talkT - dt);

                if (pd < 3.2f && riding < 0) {
                    v.walking = false;
                    float want = atan2f(player.pos.x - v.pos.x, player.pos.z - v.pos.z) * RAD2DEG;
                    float diff = fmodf(want - v.yaw + 540.0f, 360.0f) - 180.0f;
                    v.yaw += diff * fminf(1.0f, dt * 5.0f);
                } else if (v.walking) {
                    Vector3 to = Vector3Subtract(v.target, v.pos);
                    to.y = 0;
                    float d = Vector3Length(to);

                    if (d < 0.3f) {
                        v.walking = false;
                        v.wait = randf(3, 9);
                    } else {
                        Vector3 step = Vector3Scale(to, 1.15f * dt / d);
                        Vector3 next = Vector3Add(v.pos, step);

                        if (blockedAt(next, trees, props)) {
                            v.walking = false;
                            v.wait = randf(1, 3);
                        } else {
                            v.pos = next;
                        }

                        float want = atan2f(to.x, to.z) * RAD2DEG;
                        float diff = fmodf(want - v.yaw + 540.0f, 360.0f) - 180.0f;
                        v.yaw += diff * fminf(1.0f, dt * 6.0f);
                    }
                } else {
                    v.wait -= dt;

                    if (v.wait <= 0) {
                        float a = randf(0, 2 * PI);
                        float r = randf(1.5f, v.roam);
                        v.target = Vector3Add(v.home, {cosf(a) * r, 0, sinf(a) * r});
                        v.walking = !blockedAt(v.target, trees, props);
                        v.wait = 1.0f;
                    }
                }

                // pose: walking or standing about

                if (pd < 60.0f) {
                    int clip = v.walking ? clips.walk : clips.idle;
                    int frames = clips.anims[clip].keyframeCount;
                    v.frame = fmodf(v.frame + dt * 60.0f * (v.walking ? 0.75f : 1.0f), fmaxf(1.0f, (float)(frames - 1)));
                    Pose pose;
                    sampleLocal(sk, clips.anims[clip], v.frame, pose);
                    applyPose(sk, pose, v.model, v.out);
                }
            }

            // wildlife

            {
                Vector3 me = player.pos;
                float meSpeed = riding >= 0 ? Vector3Length({horses[riding].vel.x, 0, horses[riding].vel.z}) : Vector3Length({player.vel.x, 0, player.vel.z});

                for (auto& c : critters) {
                    float pd = Vector2Distance({c.pos.x, c.pos.z}, {me.x, me.z});

                    if (pd > 90.0f) continue;

                    // try a step; if something's in the way, turn and try again

                    auto stepTo = [&](Vector3 dir, float dist) {
                        for (int k = 0; k < 4; k++) {
                            float a = (k == 0 ? 0.0f : (k % 2 ? 1.0f : -1.0f) * 0.7f * ((k + 1) / 2)) ;
                            Vector3 d = {dir.x * cosf(a) - dir.z * sinf(a), 0, dir.x * sinf(a) + dir.z * cosf(a)};
                            Vector3 next = Vector3Add(c.pos, Vector3Scale(d, dist));

                            if (fabsf(next.x) < 88 && fabsf(next.z) < 88 && !blockedAt(next, trees, props)) {
                                c.pos = next;
                                c.dir = d;
                                return true;
                            }
                        }

                        return false;
                    };

                    auto faceDir = [&](float rate) {
                        float want = atan2f(c.dir.x, c.dir.z) * RAD2DEG;
                        float diff = fmodf(want - c.yaw + 540.0f, 360.0f) - 180.0f;
                        c.yaw += diff * fminf(1.0f, dt * rate);
                    };

                    Vector3 away = Vector3Normalize({c.pos.x - me.x, 0, c.pos.z - me.z});

                    if (c.kind == CR_DEER) {
                        // deer: graze, amble about, bolt when you get close (sooner if you're running)

                        float spook = meSpeed > 3.6f ? 15.0f : 8.0f;

                        if (pd < spook && c.state != 2) {
                            c.state = 2;
                            c.timer = randf(3.0f, 4.5f);
                            c.dir = away;
                        }

                        float want = c.state == 2 ? 8.5f : (c.state == 1 ? 1.3f : 0.0f);
                        c.speed += (want - c.speed) * fminf(1.0f, dt * 3.0f);
                        c.timer -= dt;

                        if (c.state == 2) {
                            c.dir = Vector3Normalize(Vector3Lerp(c.dir, away, dt * 1.5f));

                            if (c.timer <= 0) {
                                c.state = 0;
                                c.timer = randf(2, 5);
                                c.home = c.pos;
                            }
                        } else if (c.state == 1) {
                            Vector3 to = Vector3Subtract(c.home, c.pos);
                            to.y = 0;

                            if (c.timer <= 0) {
                                c.state = 0;
                                c.timer = randf(3, 9);
                            } else if (Vector3Length(to) > 9.0f) {
                                c.dir = Vector3Normalize(Vector3Lerp(c.dir, Vector3Normalize(to), dt));
                            }
                        } else if (c.timer <= 0) {
                            c.state = 1;
                            c.timer = randf(2, 5);
                            float a = randf(0, 2 * PI);
                            c.dir = {cosf(a), 0, sinf(a)};
                        }

                        if (c.speed > 0.05f && !stepTo(c.dir, c.speed * dt)) {
                            float a = randf(0, 2 * PI);
                            c.dir = {cosf(a), 0, sinf(a)};
                        }

                        faceDir(c.state == 2 ? 8.0f : 3.0f);
                        c.phase += c.speed * dt * 2.4f;
                    } else if (c.kind == CR_RABBIT) {
                        // rabbits: sit, hop a little, dart off in a string of quick hops if you come near

                        bool scared = pd < (meSpeed > 3.6f ? 9.0f : 5.0f);

                        if (c.hopT > 0) {
                            float len = c.state == 2 ? 0.28f : 0.4f;
                            float sp = c.state == 2 ? 6.5f : 2.2f;
                            stepTo(c.dir, sp * dt);
                            c.hopT -= dt;
                            c.alt = sinf(PI * Clamp(1.0f - c.hopT / len, 0.0f, 1.0f)) * (c.state == 2 ? 0.35f : 0.18f);

                            if (c.hopT <= 0) c.alt = 0;
                        } else {
                            c.timer -= dt;

                            if (scared) {
                                c.state = 2;
                                c.timer = 0;
                            }

                            if (c.timer <= 0) {
                                if (c.state == 2) {
                                    c.dir = Vector3Normalize(Vector3Add(away, {randf(-0.4f, 0.4f), 0, randf(-0.4f, 0.4f)}));
                                    c.hopT = 0.28f;
                                    c.timer = 0.04f;

                                    if (!scared && randf(0, 1) < 0.15f) c.state = 0;
                                } else {
                                    float a = randf(0, 2 * PI);
                                    Vector3 home = Vector3Subtract(c.home, c.pos);
                                    c.dir = Vector3Length(home) > 8.0f ? Vector3Normalize(home) : Vector3{cosf(a), 0, sinf(a)};
                                    c.hopT = 0.4f;
                                    c.timer = randf(0.8f, 5.0f);
                                }
                            }
                        }

                        faceDir(14.0f);
                    } else {
                        // crows: peck about on the ground, burst up and wheel overhead when disturbed, settle again once you've gone

                        c.phase += dt;

                        if (c.state == 0) {
                            c.alt = 0;
                            c.timer -= dt;

                            if (c.hopT > 0) {
                                stepTo(c.dir, 1.2f * dt);
                                c.hopT -= dt;
                                c.alt = sinf(PI * Clamp(1.0f - c.hopT / 0.2f, 0.0f, 1.0f)) * 0.08f;
                            } else if (c.timer <= 0) {
                                float a = randf(0, 2 * PI);
                                Vector3 home = Vector3Subtract(c.home, c.pos);
                                c.dir = Vector3Length(home) > 3.0f ? Vector3Normalize(home) : Vector3{cosf(a), 0, sinf(a)};
                                c.hopT = 0.2f;
                                c.timer = randf(0.4f, 2.2f);
                            }

                            faceDir(10.0f);

                            if (pd < (meSpeed > 3.6f ? 11.0f : 6.5f)) {
                                c.state = 1;
                                c.timer = randf(7, 12);
                                c.dir = Vector3Normalize(Vector3Add(away, {randf(-0.5f, 0.5f), 0, randf(-0.5f, 0.5f)}));
                                c.speed = 4.0f;

                            }
                        } else {
                            // flying: climb, then circle the roost until it's quiet

                            float ang = c.phase * 0.55f + c.home.x;
                            Vector3 circ = Vector3Add(c.home, {cosf(ang) * 9.0f, 0, sinf(ang) * 9.0f});
                            Vector3 to = Vector3Subtract(circ, c.pos);
                            to.y = 0;
                            float d = Vector3Length(to);
                            c.timer -= dt;
                            bool settle = c.timer <= 0 && Vector2Distance({c.home.x, c.home.z}, {me.x, me.z}) > 13.0f;

                            if (settle) {
                                Vector3 land = Vector3Subtract(c.home, c.pos);
                                land.y = 0;
                                float ld = Vector3Length(land);
                                c.alt = fmaxf(0.0f, c.alt - dt * 2.5f);

                                if (ld > 0.5f) c.pos = Vector3Add(c.pos, Vector3Scale(land, fminf(ld, 5.0f * dt) / ld));

                                if (ld > 0.01f) c.dir = Vector3Scale(land, 1.0f / ld);

                                if (c.alt <= 0.0f && ld < 1.5f) {
                                    c.state = 0;
                                    c.timer = randf(0.5f, 2.0f);
                                }
                            } else {
                                c.alt = fminf(c.alt + dt * 3.5f, 9.0f + 2.0f * sinf(c.phase * 0.7f + c.home.z));

                                if (d > 0.01f) c.dir = Vector3Normalize(Vector3Lerp(c.dir, Vector3Scale(to, 1.0f / d), fminf(1.0f, dt * 1.5f)));

                                c.pos = Vector3Add(c.pos, Vector3Scale(c.dir, 6.0f * dt));
                            }

                            faceDir(5.0f);
                        }
                    }
                }
            }

            // animate horses close enough to see

            for (int i = 0; i < horseCount; i++) {
                if (i == steedIdx && !riderActive && steedFlee <= 0) continue;

                if (i == riding || i == taming || Vector3Distance(horses[i].pos, player.pos) < 60.0f) animateHorse(horses[i], hsk, hclips, dt);
            }

            // the map fills in around you, about 20m in every direction

            {
                int cx, cz;

                if (mapCellOf(player.pos, cx, cz)) {
                    for (int dz = -7; dz <= 7; dz++) {
                        for (int dx = -7; dx <= 7; dx++) {
                            int x = cx + dx;
                            int z = cz + dz;

                            if (x >= 0 && z >= 0 && x < mapN && z < mapN && dx * dx + dz * dz <= 49) explored[z][x] = true;
                        }
                    }
                }
            }

            // the warden is dead: give it a moment, then roll the ending

            if (bossDead && !endingSeen && player.action != DEAD) {
                bossFellTimer += dt;

                if (bossFellTimer > 4.0f) {
                    endingSeen = true;
                    screen = ENDING;
                    cutTime = 0;
                }
            }

            // the day turns; at night a rider on a black horse hunts the woods

            worldTime += dt;
            float dayT = fmodf(worldTime / dayLength, 1.0f);
            float sunUp = Clamp((cosf(2 * PI * (dayT - 0.25f)) + 0.25f) / 0.6f, 0.0f, 1.0f);
            bool isNight = sunUp < 0.25f;
            Fighter& rider = enemies[riderIdx];
            Horse& steed = horses[steedIdx];

            if (isNight && !riderActive && !riderDead && player.action != DEAD) {
                for (int tries = 0; tries < 200; tries++) {
                    float a = randf(0, 2 * PI);
                    float r = randf(40.0f, 55.0f);
                    Vector3 p = {player.pos.x + cosf(a) * r, 0, player.pos.z + sinf(a) * r};

                    if (fabsf(p.x) > 85 || fabsf(p.z) > 85 || horseBlocked(p, 0, trees, props)) continue;

                    riderActive = true;
                    resetFighter(rider);
                    rider.pos = p;
                    steed.pos = p;
                    steed.vel = {0, 0, 0};
                    steed.state = H_RIDDEN;
                    steed.facing = atan2f(player.pos.x - p.x, player.pos.z - p.z) * RAD2DEG;
                    juice.toast = "hoofbeats in the dark...";
                    sfxUi(S_HORN, 0.8f);
                    sfxUi(S_RIDER_APPROACH, 0.7f);
                    juice.toastTime = 2.5f;
                    break;
                }
            }

            // dawn: the rider turns away into the trees

            if (riderActive && rider.action != DEAD && sunUp > 0.5f) {
                riderActive = false;
                rider.hidden = true;
                rider.action = DEAD;
                rider.dropped = true;
            }

            if (riderActive && rider.action != DEAD) {
                // gallop at you, aiming just to one side so it can cut as it passes, then wheel around

                Vector3 to = Vector3Subtract(player.pos, steed.pos);
                to.y = 0;
                float dist = Vector3Length(to);
                Vector3 sideOff = dist > 0.1f ? Vector3Scale(Vector3Normalize({to.z, 0, -to.x}), 1.8f * rider.mSide) : Vector3{0, 0, 0};
                Vector3 aim = Vector3Add(to, sideOff);
                float want = player.action == DEAD ? 0.0f : (dist > 12.0f ? 9.5f : 7.5f);
                float nf = turnAngle(steed.facing, aim, dist < 10.0f ? 1.6f : 2.4f, dt);

                if (!horseBlocked(steed.pos, nf, trees, props) || horseBlocked(steed.pos, steed.facing, trees, props)) steed.facing = nf;

                float sp = approach(Vector3Length(steed.vel), want, 2.0f, dt);
                steed.vel = Vector3Scale(forwardOf(steed.facing), sp);

                if (!moveHorse(steed, Vector3Scale(steed.vel, dt), trees, props)) {
                    steed.vel = {0, 0, 0};
                    steed.facing += 140.0f * dt;
                }

                rider.pos = steed.pos;
                rider.facing = steed.facing;
                rider.vel = steed.vel;
                rider.cooldown -= dt;

                if (rider.mSwing <= 0 && rider.cooldown <= 0 && dist < 4.2f && player.action != DEAD) {
                    Vector3 fwd = forwardOf(steed.facing);
                    rider.mSide = Vector3DotProduct(to, {fwd.z, 0, -fwd.x}) >= 0 ? 1.0f : -1.0f;
                    rider.mSwing = 0.6f;
                    rider.hitMask = 0;
                    rider.cooldown = 1.4f;
                } else if (rider.cooldown <= -3.0f) {
                    rider.mSide = -rider.mSide;
                    rider.cooldown = 0;
                }
            }

            // a riderless steed bolts and is gone

            if (riderActive && rider.action == DEAD && steedFlee <= 0 && steed.state != H_FLEE) {
                steed.state = H_FLEE;
                steedFlee = 6.0f;
            }

            if (steedFlee > 0) {
                steedFlee -= dt;
                Vector3 away = Vector3Subtract(steed.pos, player.pos);
                away.y = 0;
                steed.facing = turnAngle(steed.facing, away, 3.0f, dt);
                steed.vel = Vector3Scale(forwardOf(steed.facing), 9.0f);
                moveHorse(steed, Vector3Scale(steed.vel, dt), trees, props);
            }

            // enemies decide what to do (the rider has its own brain above)

            bool aldricUp = !aldric.hidden && aldric.action != DEAD;

            for (auto& e : enemies) {
                if (e.kind == 4 || e.hidden) continue;

                // a foe already fighting turns on aldric if he's the closer one

                Fighter* tgt = &player;

                if (aldricUp && e.aggro && Vector3Distance(e.pos, aldric.pos) < Vector3Distance(e.pos, player.pos) * 0.85f) tgt = &aldric;

                thinkEnemy(e, *tgt, playerSwingId, dt, trees, props, everyone);
            }

            // sir aldric: goes for whatever is fighting nearby, otherwise keeps close behind you

            if (aldricUp) {
                Fighter* foe = nullptr;
                float fd = 16.0f;

                for (auto& e : enemies) {
                    if (e.action == DEAD || e.hidden || e.kind == 4) continue;
                    if (!e.aggro && !(e.kind == 3 && bossAwake)) continue;

                    float d = Vector3Distance(e.pos, aldric.pos);

                    if (d < fd) {
                        fd = d;
                        foe = &e;
                    }
                }

                if (foe) {
                    aldric.aggro = true;
                    thinkEnemy(aldric, *foe, -1, dt, trees, props, everyone);
                } else {
                    Vector3 spot = Vector3Add(player.pos, Vector3Scale(forwardOf(player.facing + 140.0f), 2.2f));
                    Vector3 to = Vector3Subtract(spot, aldric.pos);
                    to.y = 0;
                    float d = Vector3Length(to);
                    Vector3 want = {0, 0, 0};

                    if (d > 1.0f) want = Vector3Scale(Vector3Normalize(to), d > 6.0f ? 5.0f : 2.4f);

                    aldric.vel.x = approach(aldric.vel.x, want.x, 8.0f, dt);
                    aldric.vel.z = approach(aldric.vel.z, want.z, 8.0f, dt);

                    if (aldric.action == NONE) {
                        moveFighter(aldric, Vector3Scale(aldric.vel, dt), trees, props, everyone);

                        if (Vector3Length(aldric.vel) > 0.3f) turnToward(aldric, aldric.vel, 8.0f, dt);
                    }

                    // left far behind (you galloped off): he catches up through the trees

                    if (d > 30.0f) aldric.pos = spot;
                }
            }

            // attack timelines, knockback, stamina, flashes

            updateAttack(player, pAttacks, 3, dt);

            if (aldricUp) {
                int before = aldric.comboStep;
                updateAttack(aldric, attacks, 2, dt);

                if (aldric.comboStep != before && aldric.comboLeft > 0) aldric.comboLeft--;
            }

            for (auto& e : enemies) {
                int before = e.comboStep;
                updateAttack(e, attacks, 2, dt);

                if (e.comboStep != before && e.comboLeft > 0) e.comboLeft--;
            }

            for (Fighter* f : everyone) {
                if (Vector3Length(f->knock) > 0.01f) {
                    moveFighter(*f, Vector3Scale(f->knock, dt), trees, props, everyone);
                    f->knock = Vector3Scale(f->knock, expf(-9.0f * dt));
                }

                f->flashTime = fmaxf(0.0f, f->flashTime - realDt);
                f->staminaDelay -= dt;

                if (f->staminaDelay <= 0 && f->action != DEAD) {
                    f->stamina = fminf(f->maxStamina, f->stamina + (f->blocking ? 12.0f : 32.0f) * dt);
                }
            }

            // animate (enemies only when near enough to see), then check blades against bodies

            if (riding >= 0 || taming >= 0) {
                seatedPose(player);
            } else {
                animateFighter(player, sk, clips, attacks, dt);
            }

            for (auto& e : enemies) {
                if (e.hidden) continue;

                if (e.kind == 4 && e.action != DEAD) {
                    seatedPose(e);
                } else if (e.kind == 3 && !bossAwake && e.action != DEAD) {
                    Pose kneel;
                    sampleLocal(sk, clips.anims[clips.sitDown], 32.0f, kneel);
                    e.lastPose = kneel;
                    applyPose(sk, kneel, e.model, e.out);
                }
                else if (Vector3Distance(e.pos, player.pos) < 40.0f) animateFighter(e, sk, clips, attacks, dt);
            }

            if (!aldric.hidden) animateFighter(aldric, sk, clips, attacks, dt);

            for (Fighter* f : everyone) resolveSwing(*f, f == &player ? pAttacks : attacks, everyone, juice, sparks);

            // bleed drains, poison eats

            for (Fighter* f : everyone) tickStatus(*f, dt);

            // swings from the saddle, yours and the rider's

            if (riding >= 0) saddleSwing(player, dt);

            if (riderActive && rider.action != DEAD) saddleSwing(rider, dt);

            // ashes of war: spinning slash (longsword), ground slam (greatsword), piercing lunge (spear), bloody flurry (dagger)

            auto ashHit = [&](Fighter& e, Vector3 dir, float dmg, float knock, float poiseMul, float bleedAmt, float poisonAmt) {
                landHit(e, dir, dmg, knock, 40, juice, dmg * poiseMul);
                addStatus(e, bleedAmt, poisonAmt, juice, sparks);
                burst(sparks, Vector3Add(e.pos, {0, 1.2f * e.scale, 0}), 8, 0.7f);
                player.fp = fminf(player.maxFp, player.fp + 1.0f);
            };

            if (player.action == SKILL && player.skillKind == 1) {
                // the greatsword comes down and the ground splits in a ring

                if (!player.slammed && player.actionFrame >= 29) {
                    player.slammed = true;
                    Vector3 c = Vector3Add(player.pos, Vector3Scale(forwardOf(player.facing), 2.6f));
                    shocks.push_back({c, 0});
                    sfx(S_SLAM, c, 1.0f, 1.1f);
                    sfx(S_SHOCK, c, 0.9f, 1.2f);
                    burst(sparks, Vector3Add(c, {0, 0.3f, 0}), 30, 1.3f);
                    juice.shake = fmaxf(juice.shake, 0.4f);
                    juice.impact = 0.05f;

                    for (auto& e : enemies) {
                        if (e.action == DEAD || e.hidden) continue;

                        float d = Vector2Distance({e.pos.x, e.pos.z}, {c.x, c.z});

                        if (d > 4.2f + (e.scale - 1.0f) * 0.6f) continue;

                        Vector3 dir = d > 0.01f ? Vector3Normalize(Vector3Subtract({e.pos.x, 0, e.pos.z}, {c.x, 0, c.z})) : forwardOf(player.facing);
                        ashHit(e, dir, 50.0f * player.damageScale * weapons[1].dmgMul, 7.0f, 2.5f, 0, 0);
                    }
                }
            } else if (player.action == SKILL && player.skillKind == 2) {
                // the spear: a long dash forward that runs through everything in a line

                Vector3 fwd = forwardOf(player.facing);

                if (!player.lunged && player.actionFrame >= 10) {
                    player.lunged = true;
                    player.knock = Vector3Add(player.knock, Vector3Scale(fwd, 22.0f));
                    sfx(S_SWING, player.pos, 1.0f, 0.8f);
                }

                if (player.actionFrame > 12 && player.actionFrame < 30) {
                    for (int i = 0; i < enemyCount; i++) {
                        Fighter& e = enemies[i];

                        if (e.action == DEAD || e.hidden || (player.hitMask & (1u << i))) continue;

                        Vector3 to = Vector3Subtract(e.pos, player.pos);
                        to.y = 0;
                        float along = Vector3DotProduct(to, fwd);
                        float side = Vector3Length(Vector3Subtract(to, Vector3Scale(fwd, along)));

                        if (along < -0.3f || along > 3.4f * weapons[2].reach || side > 0.9f * e.scale) continue;

                        player.hitMask |= 1u << i;
                        ashHit(e, fwd, 44.0f * player.damageScale * weapons[2].dmgMul, 5.0f, 1.2f, 0, 45.0f);
                    }
                }
            } else if (player.action == SKILL && player.skillKind == 3) {
                // the dagger: three quick cuts, each opening the wound wider

                const float cuts[3] = {9.0f, 15.0f, 21.0f};

                while (player.comboStep < 3 && player.actionFrame >= cuts[player.comboStep]) {
                    player.comboStep++;
                    sfx(S_SWING, player.pos, 0.8f, 1.3f + 0.1f * player.comboStep);
                    Vector3 fwd = forwardOf(player.facing);
                    player.knock = Vector3Add(player.knock, Vector3Scale(fwd, 2.5f));

                    for (auto& e : enemies) {
                        if (e.action == DEAD || e.hidden) continue;

                        Vector3 to = Vector3Subtract(e.pos, player.pos);
                        to.y = 0;
                        float d = Vector3Length(to);

                        if (d > 2.4f + (e.scale - 1.0f) * 0.6f) continue;

                        Vector3 dir = d > 0.01f ? Vector3Scale(to, 1.0f / d) : fwd;

                        if (Vector3DotProduct(dir, fwd) < 0.2f) continue;

                        ashHit(e, dir, 17.0f * player.damageScale, 2.0f, 0.4f, 38.0f, 0);
                    }
                }
            }

            // incantations: a bolt leaves the hand on the thrust, or flame bursts out on the chop

            if (player.action == CAST && !player.swingLanded) {
                Vector3 fwd = forwardOf(player.facing);

                if (player.skillKind == 0 && player.actionFrame >= 17) {
                    player.swingLanded = true;
                    Vector3 from = Vector3Add(player.pos, Vector3Add(Vector3Scale(fwd, 0.9f), {0, 1.3f, 0}));
                    bolts.push_back({from, Vector3Scale(fwd, 20.0f), 1.3f, 40.0f * spellScale()});
                    sfx(S_SUMMON, from, 0.5f, 1.6f);
                    sfx(S_SWING, from, 0.8f, 1.5f);
                    burst(sparks, from, 8, 0.6f);
                } else if (player.skillKind == 1 && player.actionFrame >= 27) {
                    player.swingLanded = true;
                    Vector3 c = Vector3Add(player.pos, Vector3Scale(fwd, 2.0f));
                    sfx(S_SHOCK, c, 0.9f, 1.4f);
                    sfx(S_SLAM, c, 0.6f, 1.5f);
                    juice.shake = fmaxf(juice.shake, 0.3f);
                    juice.impact = 0.04f;

                    for (int k = 0; k < 5; k++) burst(sparks, Vector3Add(player.pos, Vector3Add(Vector3Scale(forwardOf(player.facing + (k - 2) * 18.0f), 1.2f + k % 2 * 1.4f), {0, 0.8f, 0})), 14, 1.2f);

                    for (auto& e : enemies) {
                        if (e.action == DEAD || e.hidden) continue;

                        Vector3 to = Vector3Subtract(e.pos, player.pos);
                        to.y = 0;
                        float d = Vector3Length(to);

                        if (d > 4.6f + (e.scale - 1.0f) * 0.6f) continue;

                        Vector3 dir = d > 0.01f ? Vector3Scale(to, 1.0f / d) : fwd;

                        if (Vector3DotProduct(dir, fwd) < 0.35f) continue;

                        landHit(e, dir, 52.0f * spellScale(), 5.5f, 40, juice);
                        addStatus(e, 55.0f, 0, juice, sparks);
                    }
                }
            }

            // bolts fly straight, bending a little toward your lock-on target, and burst on the first foe they reach

            for (auto& b : bolts) {
                b.life -= dt;

                if (lockOn && lockOn->action != DEAD) {
                    Vector3 aim = Vector3Subtract(Vector3Add(lockOn->pos, {0, 1.2f * lockOn->scale, 0}), b.pos);
                    float sp = Vector3Length(b.vel);
                    b.vel = Vector3Scale(Vector3Normalize(Vector3Lerp(b.vel, Vector3Scale(Vector3Normalize(aim), sp), fminf(1.0f, 4.0f * dt))), sp);
                }

                b.pos = Vector3Add(b.pos, Vector3Scale(b.vel, dt));

                if (blockedAt(b.pos, trees, props)) b.life = 0;

                for (auto& e : enemies) {
                    if (b.life <= 0) break;
                    if (e.action == DEAD || e.hidden) continue;
                    if (Vector2Distance({e.pos.x, e.pos.z}, {b.pos.x, b.pos.z}) > 0.75f * e.scale) continue;
                    if (b.pos.y > 2.4f * e.scale) continue;

                    Vector3 dir = Vector3Normalize({b.vel.x, 0, b.vel.z});
                    landHit(e, dir, b.damage, 3.0f, 30, juice);
                    addStatus(e, 30.0f, 0, juice, sparks);
                    b.life = 0;
                }

                if (b.life <= 0) burst(sparks, b.pos, 16, 1.0f);
            }

            bolts.erase(std::remove_if(bolts.begin(), bolts.end(), [](const Bolt& b) { return b.life <= 0; }), bolts.end());

            // spinning slash: whirl around, cutting everything in reach once

            if (player.action == SKILL && player.skillKind == 0) {
                float f = player.actionFrame;

                if (f > 16 && f < 55) player.facing += 1100.0f * dt;

                if (f > 18 && f < 55) {
                    for (int i = 0; i < enemyCount; i++) {
                        Fighter& e = enemies[i];

                        if (e.action == DEAD || e.hidden || (player.hitMask & (1u << i))) continue;

                        Vector3 to = Vector3Subtract(e.pos, player.pos);
                        to.y = 0;
                        float d = Vector3Length(to);

                        if (d > 3.0f + (e.scale - 1.0f) * 0.6f) continue;

                        player.hitMask |= 1u << i;
                        Vector3 dir = d > 0.01f ? Vector3Scale(to, 1.0f / d) : forwardOf(player.facing);
                        landHit(e, dir, 42.0f * player.damageScale, 4.5f, 40, juice);
                        burst(sparks, Vector3Add(e.pos, {0, 1.2f * e.scale, 0}), 8, 0.7f);
                    }
                }
            }

            // the warden: past half health it burns, speeds up, and its overhead chop sends out a shockwave

            Fighter& boss = enemies[bossIdx];

            if (boss.action != DEAD && boss.phase == 1 && boss.hp < boss.maxHp * 0.5f) {
                boss.phase = 2;
                boss.animRate = 1.0f;
                boss.speedMul = 1.25f;
                boss.lungeMul = 2.0f;
                boss.action = NONE;
                boss.vel = {0, 0, 0};
                juice.shake = 0.45f;
                screen = PHASE2;
                cutTime = 0;
            }

            if (boss.phase == 2 && boss.action == ATTACK && boss.comboStep == 0 && !boss.slammed && boss.actionFrame >= attacks[0].activeEnd - 2) {
                boss.slammed = true;
                sfx(S_SLAM, Vector3Add(boss.pos, Vector3Scale(forwardOf(boss.facing), 3.0f)));
                sfx(S_SHOCK, Vector3Add(boss.pos, Vector3Scale(forwardOf(boss.facing), 3.0f)));
                Vector3 c = Vector3Add(boss.pos, Vector3Scale(forwardOf(boss.facing), 3.0f));
                shocks.push_back({c, 0});
                burst(sparks, Vector3Add(c, {0, 0.3f, 0}), 30, 1.3f);
                juice.shake = fmaxf(juice.shake, 0.4f);
                juice.impact = 0.05f;

                float d = Vector2Distance({player.pos.x, player.pos.z}, {c.x, c.z});

                if (d < 4.5f && player.action != DEAD && !invulnerable(player) && player.pos.y < 0.6f) {
                    Vector3 dir = Vector3Normalize(Vector3Subtract({player.pos.x, 0, player.pos.z}, {c.x, 0, c.z}));
                    landHit(player, dir, 28.0f, 6.0f, 50, juice);
                }
            }

            for (auto& sh : shocks) sh.age += dt;

            shocks.erase(std::remove_if(shocks.begin(), shocks.end(), [](const Shock& sh) { return sh.age > 0.6f; }), shocks.end());

            // fallen knights drop embers, sometimes a flask, tossed out around the body

            for (auto& e : enemies) {
                if (e.action != DEAD || e.dropped) continue;

                e.dropped = true;
                player.fp = fminf(player.maxFp, player.fp + 6.0f);

                // the warden and the rider pay out straight to you

                if (e.kind >= 3) {
                    embers += e.emberDrop;
                    juice.banner = "ENEMY FELLED";
                    juice.bannerTime = 2.2f;
                    snprintf(toastBuf, sizeof toastBuf, "+%d embers", e.emberDrop);
                    juice.toast = toastBuf;
                    juice.toastTime = 2.5f;

                    if (e.kind == 3) {
                        bossDead = true;

                        if (questStage == 2) questStage = 3;

                        if (aldricSummoned && aldric.action != DEAD) aldricLeave = 5.0f;

                        for (auto& ph : enemies) {
                            if (ph.kind == 5 && !ph.hidden && ph.action != DEAD) {
                                ph.hp = 0;
                                ph.dropped = true;
                                startAction(ph, DEAD, 0.1f);
                            }
                        }
                    }

                    saveGame();
                    if (e.kind == 4) riderDead = true;

                    // big foes also leave smithing stones

                    stones += e.kind == 3 ? 3 : 2;

                    continue;
                }

                int n = GetRandomValue(std::max(1, e.emberDrop - 1), e.emberDrop + 1);
                int ei = (int)(&e - &enemies[0]);

                // the bandit with aldric's locket drops it (once, while you're looking for it)

                if (ei == locketBandit && questStage == 1 && !hasLocket) {
                    bool lying = false;

                    for (const auto& it : items) {
                        if (it.kind == 2 && !it.taken) lying = true;
                    }

                    if (!lying) items.push_back({Vector3Add(e.pos, {0, 1.0f, 0}), {0, 4.0f, 0}, 2, 0, false});
                }

                // the second brute carries a pilgrim's spear

                if (ei == knightCount + banditCount + 1 && !(ownedWeapons & 4)) {
                    ownedWeapons |= 4;
                    juice.banner = "PILGRIM'S SPEAR";
                    juice.bannerTime = 1.4f;
                    juice.toast = "a spear, venom on its tip  (equip it in your bag)";
                    juice.toastTime = 3.5f;
                    saveGame();
                }

                // brutes carry a smithing stone or two

                if (e.kind == 2) {
                    int got = GetRandomValue(1, 2);
                    stones += got;
                    snprintf(toastBuf, sizeof toastBuf, "+%d smithing stone%s", got, got > 1 ? "s" : "");
                    juice.toast = toastBuf;
                    juice.toastTime = 2.0f;
                }

                for (int i = 0; i < n + 1; i++) {
                    int kind = i == n ? 0 : 1;

                    if (kind == 0 && GetRandomValue(0, 99) >= 40) continue;

                    float a = randf(0, 2 * PI);
                    Vector3 v = {cosf(a) * randf(1.0f, 2.5f), randf(3.0f, 4.5f), sinf(a) * randf(1.0f, 2.5f)};
                    items.push_back({Vector3Add(e.pos, {0, 1.0f, 0}), v, kind, 0, false});
                }
            }

            // items: tossed ones arc down, then everything bobs; walk over them to pick up

            for (auto& it : items) {
                if (it.taken) continue;

                it.age += realDt;

                if (Vector3Length(it.vel) > 0.01f || it.pos.y > 0.001f) {
                    it.vel.y -= 14.0f * dt;
                    it.pos = Vector3Add(it.pos, Vector3Scale(it.vel, dt));

                    if (it.pos.y <= 0) {
                        it.pos.y = 0;
                        it.vel = {0, 0, 0};
                    }
                }

                if (player.action == DEAD || it.age < 0.4f) continue;
                if (Vector2Distance({it.pos.x, it.pos.z}, {player.pos.x, player.pos.z}) > 1.1f) continue;

                if (it.kind == 2) {
                    hasLocket = true;
                    juice.toast = "Aldric's Locket. take it back to him";
                    sfxUi(S_PICK_FLASK, 1.0f, 1.3f);
                    saveGame();
                } else if (it.kind == 0) {
                    if (flasks >= maxFlasks) continue;

                    flasks++;
                    juice.toast = "+1 flask  (R to drink)";
                    sfxUi(S_PICK_FLASK);
                } else {
                    embers++;
                    juice.toast = "+1 ember";
                    sfxUi(S_PICK_EMBER, 1.0f, randf(0.95f, 1.08f));
                }

                it.taken = true;
                juice.toastTime = 1.2f;
                burst(sparks, Vector3Add(it.pos, {0, 0.4f, 0}), 10, 0.6f);
            }

            // aldric falls, or once the warden is dead, bows out

            if (aldricSummoned && aldric.action == DEAD && aldricLeave <= 0) {
                aldricLeave = 3.0f;
                juice.toast = "Sir Aldric has fallen";
                juice.toastTime = 2.5f;
            }

            if (aldricLeave > 0) {
                aldricLeave -= dt;

                if (aldricLeave <= 0) {
                    if (aldric.action != DEAD) {
                        juice.toast = "Sir Aldric returns to the chapel's grace";
                        juice.toastTime = 2.5f;
                    }

                    burst(sparks, Vector3Add(aldric.pos, {0, 1.0f, 0}), 24, 1.0f);
                    aldricSummoned = false;
                    aldric.hidden = true;
                    aldric.action = DEAD;
                    aldric.dropped = true;
                }
            }

            // sparks fly and fall

            for (auto& s : sparks) {
                s.vel.y -= 12.0f * realDt;
                s.pos = Vector3Add(s.pos, Vector3Scale(s.vel, realDt));
                s.life -= realDt;
            }

            sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.life <= 0; }), sparks.end());
        }

        // camera trails the player smoothly and looks a little ahead of where you're moving

        Vector3 lookAhead = Vector3Scale(player.vel, 0.3f);

        // locked on, the camera leans toward the target so you both stay in frame

        if (lockOn && screen == PLAYING) {
            Vector3 toward = Vector3Scale(Vector3Subtract(lockOn->pos, player.pos), 0.4f);
            toward.y = 0;

            if (Vector3Length(toward) > 5.0f) toward = Vector3Scale(Vector3Normalize(toward), 5.0f);

            lookAhead = toward;
        }
        camFocus.x = approach(camFocus.x, player.pos.x + lookAhead.x, 5.0f, realDt);
        camFocus.z = approach(camFocus.z, player.pos.z + lookAhead.z, 5.0f, realDt);

        Vector3 shakeOff = {0, 0, 0};

        if (juice.shake > 0) {
            float s = juice.shake * 0.35f;
            shakeOff = {randf(-s, s), randf(-s, s), randf(-s, s)};
        }

        // the peddler sits by the grace, breathing slowly

        if (Vector3Distance(peddlerPos, player.pos) < 60.0f) {
            peddlerFrame = fmodf(peddlerFrame + realDt * 60.0f, fmaxf(1.0f, (float)(clips.anims[clips.sit].keyframeCount - 1)));
            Pose seated;
            sampleLocal(sk, clips.anims[clips.sit], peddlerFrame, seated);
            applyPose(sk, seated, peddler, peddlerOut);
        }

        // sir aldric slumped by his grace, when he isn't fighting beside you

        Vector3 aldricSeat = aldricSpots[questStage >= 2 ? 1 : 0];
        bool aldricSitting = !aldricSummoned && !(questStage == 2 && bossAwake) && started;
        float aldricYaw = 0;

        {
            const Vector3& gp = graces[questStage >= 2 ? 1 : 2].pos;
            aldricYaw = atan2f(gp.x - aldricSeat.x, gp.z - aldricSeat.z) * RAD2DEG;
        }

        if (aldricSitting && Vector3Distance(aldricSeat, player.pos) < 60.0f) {
            aldricFrame = fmodf(aldricFrame + realDt * 50.0f, fmaxf(1.0f, (float)(clips.anims[clips.sit].keyframeCount - 1)));
            Pose seated;
            sampleLocal(sk, clips.anims[clips.sit], aldricFrame, seated);
            applyPose(sk, seated, aldric.model, aldricSitOut);
        }

        // pull back a little in the saddle so you can see where you're galloping

        mountCam = approach(mountCam, riding >= 0 || taming >= 0 ? 1.0f : 0.0f, 2.5f, realDt);

        // where the camera sits for the chosen view (inside a tower the walls are too tall, so it goes overhead)

        playerInside = insideStruct(player.pos);
        int viewMode = camMode;

        if (viewMode != CAM_FIRST && playerInside >= 0 && gPlaced[playerInside].kind == ST_RUIN_TOWER) viewMode = CAM_HIGH;

        // in first person you look where you're locked on, if you are

        if (camMode == CAM_FIRST && lockOn && screen == PLAYING) {
            Vector3 to = Vector3Subtract(lockOn->pos, player.pos);
            camYaw = atan2f(-to.x, -to.z) * RAD2DEG;
        }

        // and you face where you look, so swings land where you're aiming

        if (camMode == CAM_FIRST && screen == PLAYING && riding < 0 && player.action != DEAD && player.action != ROLL) player.facing = camYaw + 180.0f;

        float yawDiff = fmodf(camYaw - camYawSm + 540.0f, 360.0f) - 180.0f;
        camYawSm = camMode == CAM_FIRST ? camYaw : camYawSm + yawDiff * fminf(1.0f, realDt * 8.0f);
        float cy = camYawSm * DEG2RAD;
        Vector3 back = {sinf(cy), 0, cosf(cy)};
        Vector3 playPos, playTarget;

        if (viewMode == CAM_FIRST) {
            // eyes in the helm, looking along the camera's heading and pitch

            float eye = riding >= 0 ? 2.75f : 1.62f;
            float pr = camPitch * DEG2RAD;
            Vector3 fwd = {-back.x * cosf(pr), sinf(pr), -back.z * cosf(pr)};
            playPos = Vector3Add(Vector3Add(player.pos, {0, eye, 0}), Vector3Scale(Vector3Negate(back), 0.22f));
            playTarget = Vector3Add(playPos, Vector3Scale(fwd, 10.0f));
            playPos = Vector3Add(playPos, Vector3Scale(shakeOff, 0.3f));
            camPosSm = playPos;
            camTgtSm = playTarget;
        } else {
            float dist = 7.5f + 2.5f * mountCam, height = 4.5f + 2.0f * mountCam, aim = 1.4f + 0.5f * mountCam;

            bool indoors = playerInside >= 0 && gPlaced[playerInside].kind != ST_RUIN_TOWER;

            if (indoors && viewMode != CAM_HIGH) {
                // indoors the walls would hide you, so look down over them

                dist = 3.6f;
                height = 8.0f;
                aim = 0.8f;
            } else if (viewMode == CAM_CLOSE) {
                dist = 3.6f + 1.8f * mountCam;
                height = 2.2f + 1.0f * mountCam;
                aim = 1.6f + 0.6f * mountCam;
            } else if (viewMode == CAM_HIGH) {
                dist = 3.5f;
                height = 12.5f + 2.0f * mountCam;
                aim = 0.5f;
            }

            Vector3 wantPos = {camFocus.x + back.x * dist, height, camFocus.z + back.z * dist};
            Vector3 wantTgt = {camFocus.x, aim, camFocus.z};

            // ease between views instead of jumping

            if (!camSmInit) {
                camPosSm = wantPos;
                camTgtSm = wantTgt;
                camSmInit = true;
            }

            float k = fminf(1.0f, realDt * 7.0f);
            camPosSm = Vector3Lerp(camPosSm, wantPos, k);
            camTgtSm = Vector3Lerp(camTgtSm, wantTgt, k);

            // stick to the knight sideways so the ease never feels like lag when you're just walking

            Vector3 lagFix = Vector3Subtract(wantTgt, camTgtSm);
            camPosSm = Vector3Add(camPosSm, Vector3Scale(lagFix, 0.8f));
            camTgtSm = Vector3Add(camTgtSm, Vector3Scale(lagFix, 0.8f));
            playPos = Vector3Add(camPosSm, shakeOff);
            playTarget = Vector3Add(camTgtSm, Vector3Scale(shakeOff, 0.5f));
        }

        // the mouse is captured only while you're looking through your own eyes

        bool wantLock = screen == PLAYING && camMode == CAM_FIRST;

        if (wantLock != cursorLocked) {
            if (wantLock) DisableCursor();
            else EnableCursor();

            cursorLocked = wantLock;
        }

        // title camera circles the knight slowly; starting a game glides it down into the follow camera

        Vector3 titlePos = {player.pos.x + sinf(orbit) * 6.0f, 2.4f, player.pos.z + cosf(orbit) * 6.0f};
        Vector3 titleTarget = {player.pos.x, 1.5f, player.pos.z};

        if (screen == TITLE) {
            cam.position = titlePos;
            cam.target = titleTarget;
            camFocus = player.pos;
        } else if (screen == CUTSCENE) {
            // shots: black, an aerial drift toward the chapel, the warden, the walk in, the grace

            auto ease = [](float t) {
                t = Clamp(t, 0.0f, 1.0f);
                return t * t * (3 - 2 * t);
            };

            Fighter& w = enemies[bossIdx];
            Vector3 wf = forwardOf(w.facing);
            float t = cutTime;

            if (t < 15.0f) {
                float u = ease((t - 6.0f) / 9.0f);
                cam.position = Vector3Lerp({-6.0f, 30.0f, 26.0f}, Vector3Add(chapelPos, {-16.0f, 12.0f, 30.0f}), u);
                cam.target = Vector3Lerp({18.0f, 0, -18.0f}, Vector3Add(chapelPos, {0, 2.0f, 0}), u);
            } else if (t < 23.0f) {
                float u = ease((t - 15.0f) / 8.0f);
                cam.position = Vector3Add(w.pos, Vector3Add(Vector3Scale(wf, Lerp(8.5f, 5.5f, u)), {0.8f, Lerp(1.4f, 0.8f, u), 0}));
                cam.target = Vector3Add(w.pos, {0, 2.9f, 0});
            } else if (t < 31.0f) {
                cam.position = Vector3Add(player.pos, {2.2f, 1.5f, -4.5f});
                cam.target = Vector3Add(player.pos, {0, 1.2f, 0});
            } else {
                float u = ease((t - 31.0f) / 9.0f);
                Vector3 g = graces[0].pos;
                cam.position = Vector3Add(g, {Lerp(-5.5f, -3.5f, u), Lerp(2.4f, 1.6f, u), Lerp(-1.0f, -4.0f, u)});
                cam.target = Vector3Lerp(Vector3Add(player.pos, {0, 0.8f, 0}), Vector3Add(g, {-0.6f, 0.8f, 0.6f}), 0.5f);
            }

            camFocus = player.pos;
        } else if (screen == BOSSINTRO || screen == PHASE2) {
            Fighter& b = enemies[bossIdx];
            Vector3 bf = forwardOf(b.facing);
            Vector3 br = {bf.z, 0, -bf.x};
            float t = cutTime;
            auto ease = [](float x) {
                x = Clamp(x, 0.0f, 1.0f);
                return x * x * (3 - 2 * x);
            };

            if (screen == BOSSINTRO && t < 2.2f) {
                // over your shoulder, down the nave at the kneeling shape

                Vector3 back = Vector3Normalize(Vector3Subtract(player.pos, b.pos));
                cam.position = Vector3Add(player.pos, Vector3Add(Vector3Scale(back, 3.2f), {0.6f, 2.1f, 0}));
                cam.target = Vector3Add(b.pos, {0, 1.2f, 0});
            } else if (screen == BOSSINTRO && t < 4.4f) {
                // low and close as it stands

                float u = ease((t - 2.2f) / 2.2f);
                cam.position = Vector3Add(b.pos, Vector3Add(Vector3Scale(bf, 4.2f), Vector3Add(Vector3Scale(br, 1.6f), {0, Lerp(0.5f, 0.9f, u), 0})));
                cam.target = Vector3Add(b.pos, {0, Lerp(1.4f, 2.8f, u), 0});
            } else if (screen == BOSSINTRO) {
                // pull back to take in the whole of it

                float u = ease((t - 4.4f) / 3.0f);
                cam.position = Vector3Add(b.pos, Vector3Add(Vector3Scale(bf, Lerp(5.5f, 8.5f, u)), {0, Lerp(1.2f, 2.2f, u), 0}));
                cam.target = Vector3Add(b.pos, {0, 2.3f, 0});
            } else if (t < 1.6f) {
                cam.position = Vector3Add(b.pos, Vector3Add(Vector3Scale(bf, 4.8f), Vector3Add(Vector3Scale(br, -1.4f), {0, 0.7f, 0})));
                cam.target = Vector3Add(b.pos, {0, 2.7f, 0});
            } else {
                // wide, so you see the phantoms rise either side

                cam.position = Vector3Add(b.pos, Vector3Add(Vector3Scale(bf, 9.5f), {0, 4.0f, 0}));
                cam.target = Vector3Add(b.pos, Vector3Add(Vector3Scale(bf, 3.0f), {0, 1.0f, 0}));
            }

            camFocus = player.pos;
        } else if (screen == ENDING) {
            // a slow orbit around the knight, rising to look up at the clearing sky

            float u = Clamp(cutTime / endLen, 0.0f, 1.0f);
            float a = 0.6f + cutTime * 0.12f;
            cam.position = {player.pos.x + sinf(a) * Lerp(6.0f, 9.0f, u), Lerp(2.2f, 5.5f, u), player.pos.z + cosf(a) * Lerp(6.0f, 9.0f, u)};
            cam.target = {player.pos.x, Lerp(1.5f, 6.0f, u * u), player.pos.z};
            camFocus = player.pos;
        } else {
            camBlend = fminf(1.0f, camBlend + realDt / 1.4f);
            float b = camBlend * camBlend * (3 - 2 * camBlend);
            cam.position = Vector3Lerp(titlePos, playPos, b);
            cam.target = Vector3Lerp(titleTarget, playTarget, b);
        }

        // lightning: a bright double flicker, then fade

        nextStrike -= realDt;

        if (nextStrike <= 0 && rainAmount > 0.5f) {
            flash = 1.0f;
            flicker = 0.18f;
            nextStrike = randf(7, 18);
        }

        if (flicker > 0) {
            flicker -= realDt;

            if (flicker <= 0) flash = 0.8f;
        }

        flash = fmaxf(0.0f, flash - realDt * 3.0f);

        // fireflies wander, and any that fall too far behind come back around you

        for (auto& ff : fireflies) {
            ff.vel = Vector3Add(Vector3Scale(ff.vel, 0.96f), {randf(-1, 1) * 2.0f * realDt, randf(-1, 1) * 1.2f * realDt, randf(-1, 1) * 2.0f * realDt});
            ff.pos = Vector3Add(ff.pos, Vector3Scale(ff.vel, realDt));
            ff.pos.y = Clamp(ff.pos.y, 0.3f, 2.6f);

            if (Vector2Distance({ff.pos.x, ff.pos.z}, {player.pos.x, player.pos.z}) > 20.0f) {
                ff.pos = {player.pos.x + randf(-16, 16), randf(0.3f, 2.2f), player.pos.z + randf(-16, 16)};
                ff.vel = {0, 0, 0};
            }
        }

        // rain keeps falling even during hitstop

        for (auto& d : rain) {
            d.pos.y -= d.speed * realDt;
            d.pos.x += wind.x * realDt;
            d.pos.z += wind.z * realDt;

            if (d.pos.y < 0) {
                Vector3 rc = (screen == CUTSCENE || screen == ENDING) ? cam.target : player.pos;
                d.pos.y = 25.0f;
                d.pos.x = rc.x + randf(-30, 30);
                d.pos.z = rc.z + randf(-30, 30);
            }
        }

        float camPos[3] = {cam.position.x, cam.position.y, cam.position.z};
        float noFlash = 0.0f;
        SetShaderValue(lit, viewPosLoc, camPos, SHADER_UNIFORM_VEC3);
        SetShaderValue(lit, flashLoc, &flash, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lit, hitFlashLoc, &noFlash, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lit, specLoc, &noFlash, SHADER_UNIFORM_FLOAT);

        float noEmit[3] = {0, 0, 0};
        SetShaderValue(lit, emissiveLoc, noEmit, SHADER_UNIFORM_VEC3);

        // what the camera is looking at: you, or wherever a cutscene has taken it (for culling and lights)

        Vector3 viewC = (screen == CUTSCENE || screen == ENDING) ? Vector3{cam.target.x, 0, cam.target.z} : player.pos;

        // sound: quieter with distance, panned by where it is on screen, a little pitch wobble so repeats don't drone

        Vector3 ear = (screen == CUTSCENE || screen == ENDING || screen == BOSSINTRO || screen == PHASE2) ? cam.target : player.pos;
        Vector3 camRight = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(cam.target, cam.position), {0, 1, 0}));

        auto play = [&](Bank& b, Vector3 at, float vol, float pitch, bool ui = false) {
            if (b.v.empty()) return;

            if (ui) at = ear;

            Vector3 to = Vector3Subtract(at, ear);
            to.y = 0;
            float d = Vector3Length(to);
            float fall = Clamp(1.0f - d / 34.0f, 0.0f, 1.0f);

            if (fall <= 0.01f) return;

            auto& group = b.v[GetRandomValue(0, (int)b.v.size() - 1)];
            Sound* pick = &group[0];

            for (auto& snd : group) {
                if (!IsSoundPlaying(snd)) {
                    pick = &snd;
                    break;
                }
            }

            float pan = d > 0.5f ? Clamp(Vector3DotProduct(Vector3Scale(to, 1.0f / d), camRight) * 0.6f, -1.0f, 1.0f) : 0.0f;
            SetSoundVolume(*pick, Clamp(b.vol * vol * fall * fall, 0.0f, 1.0f));
            SetSoundPitch(*pick, pitch * randf(0.94f, 1.06f));
            SetSoundPan(*pick, pan);
            PlaySound(*pick);
        };

        // footsteps: stone in the ruins, otherwise grass, with mud mixed in while it rains

        for (const auto& ev : gSfx) {
            switch (ev.id) {
            case S_STEP: {
                bool stone = insideChapel(ev.pos, 2.5f) || Vector3Distance(ev.pos, circlePos) < 6.5f;
                Bank& b = stone ? stepStone : ((inPool(player.pos.x, player.pos.z) || (rainAmount > 0.5f && GetRandomValue(0, 99) < 40)) ? stepMud : stepGrass);
                play(b, ev.pos, ev.vol, ev.pitch);
                break;
            }
            case S_CLANK: play(clank, ev.pos, ev.vol, ev.pitch); break;
            case S_SWING: play(swing, ev.pos, ev.vol, ev.pitch); break;
            case S_HIT_FLESH: play(hitFlesh, ev.pos, ev.vol, ev.pitch); break;
            case S_HIT_ARMOR: play(hitArmor, ev.pos, ev.vol, ev.pitch); break;
            case S_BLOCK: play(block, ev.pos, ev.vol, ev.pitch); break;
            case S_PARRY:
                // the parry ring if there is one, otherwise the block pitched up with a metal hit on top

                if (!banks[S_PARRY].v.empty()) {
                    play(banks[S_PARRY], ev.pos, ev.vol, 1.0f);
                } else {
                    play(block, ev.pos, ev.vol, 1.35f);
                    play(hitArmor, ev.pos, ev.vol, 1.6f);
                }

                break;
            case S_ROLL: play(rollS, ev.pos, ev.vol, ev.pitch); break;
            case S_LAND: play(landS, ev.pos, ev.vol, ev.pitch); break;
            case S_AGGRO:
                // one sting per fight, not one per foe

                if (aggroCooldown <= 0) {
                    play(banks[S_AGGRO], ev.pos, ev.vol, ev.pitch, true);
                    aggroCooldown = 12.0f;
                }

                break;
            case S_LOWSTAM:
                if (breathCooldown <= 0) {
                    play(banks[S_LOWSTAM], ev.pos, ev.vol, ev.pitch, true);
                    breathCooldown = 1.5f;
                }

                break;
            default:
                play(banks[ev.id], ev.pos, ev.vol, ev.pitch, ev.ui);
                break;
            }
        }

        gSfx.clear();
        aggroCooldown -= realDt;
        breathCooldown -= realDt;

        // the death sting, once as you fall

        if (player.action == DEAD && !wasDead) sfxUi(S_YOU_DIED);

        wasDead = player.action == DEAD;

        // music: fade toward whichever track fits the moment

        {
            Fighter& w = enemies[bossIdx];
            bool bossFight = bossAwake && w.action != DEAD && player.action != DEAD &&
                             (screen == PLAYING || screen == PHASE2 || screen == INVENTORY || (screen == BOSSINTRO && cutTime > 4.4f));
            float want[4] = {screen == TITLE ? 0.55f : 0.0f, screen == CUTSCENE ? 0.7f : 0.0f, bossFight ? 0.6f : 0.0f, screen == ENDING ? 0.7f : 0.0f};

            for (int i = 0; i < 4; i++) {
                if (!IsMusicValid(*tracks[i])) continue;

                trackVol[i] = approach(trackVol[i], want[i], want[i] > trackVol[i] ? 0.6f : 0.35f, realDt);

                if (want[i] > 0 && !IsMusicStreamPlaying(*tracks[i])) {
                    // one-shot tracks start from the top

                    if (i == 1 || i == 3) SeekMusicStream(*tracks[i], 0.0f);

                    PlayMusicStream(*tracks[i]);
                }

                if (trackVol[i] <= 0.001f && want[i] <= 0 && IsMusicStreamPlaying(*tracks[i])) StopMusicStream(*tracks[i]);

                SetMusicVolume(*tracks[i], trackVol[i]);
                UpdateMusicStream(*tracks[i]);
            }
        }

        // thunder follows each lightning strike after a moment

        if (flash > 0.95f && lastFlash < 0.9f) {
            thunderDelay = randf(0.5f, 2.2f);
            thunderVol = randf(0.55f, 1.0f);
        }

        lastFlash = flash;

        if (thunderDelay > 0) {
            thunderDelay -= realDt;

            if (thunderDelay <= 0 && !thunder.v.empty()) {
                Sound& t = thunder.v[0][IsSoundPlaying(thunder.v[0][0]) ? 1 : 0];
                SetSoundVolume(t, thunder.vol * thunderVol);
                SetSoundPitch(t, randf(0.85f, 1.1f));
                SetSoundPan(t, randf(-0.4f, 0.4f));
                PlaySound(t);
            }
        }

        // gallop: follows whichever galloping horse is loudest from where you are

        if (IsMusicValid(gallopLoop)) {
            float loudest = 0;
            float pace = 0;
            bool live = screen == PLAYING || screen == CUTSCENE || screen == ENDING;

            for (int i = 0; i < horseCount && live; i++) {
                const Horse& h = horses[i];

                if (i == steedIdx && !riderActive && steedFlee <= 0) continue;

                float sp = Vector3Length({h.vel.x, 0, h.vel.z});
                float run = Clamp((sp - 4.0f) / 4.0f, 0.0f, 1.0f);

                // in the air there are no hooves on the ground

                if (h.pos.y > 0.05f) run = 0;

                float near = Clamp(1.0f - Vector3Distance(h.pos, ear) / 38.0f, 0.0f, 1.0f);
                float l = run * near * near;

                if (l > loudest) {
                    loudest = l;
                    pace = Clamp((sp - 6.0f) / 5.0f, 0.0f, 1.0f);
                }
            }

            static float gallopVol = 0;
            gallopVol = approach(gallopVol, loudest * 0.8f, 3.0f, realDt);
            UpdateMusicStream(gallopLoop);
            SetMusicVolume(gallopLoop, gallopVol);
            SetMusicPitch(gallopLoop, 0.96f + 0.06f * pace);
        }

        // ambience: rain (heavier at night), birds by day, insects by night, wind, drips in the chapel

        {
            float dn = fmodf(worldTime / dayLength, 1.0f);
            float sun = Clamp((cosf(2 * PI * (dn - 0.25f)) + 0.25f) / 0.6f, 0.0f, 1.0f);
            float riding01 = riding >= 0 ? Clamp(Vector3Length(horses[riding].vel) / horseGallop, 0.0f, 1.0f) : 0.0f;
            float inChapel = insideChapel(ear, -1.0f) ? 1.0f : (insideChapel(ear, 2.0f) ? 0.5f : 0.0f);
            float nearGrace = 99.0f;

            for (const auto& g : graces) nearGrace = fminf(nearGrace, Vector3Distance(ear, g.pos));

            float vols[7] = {
                0.5f * rainAmount * (1.0f - 0.5f * inChapel),
                0.45f * rainAmount * (1.0f - sun),
                0.32f * sun * (0.6f + 0.4f * (1.0f - rainAmount)),
                0.32f * (1.0f - sun),
                0.2f + 0.3f * riding01,
                0.6f * inChapel * (0.5f + 0.5f * rainAmount),
                0.35f * Clamp(1.0f - nearGrace / 12.0f, 0.0f, 1.0f),
            };

            for (int i = 0; i < 7; i++) {
                if (!IsMusicValid(*loops[i])) continue;

                UpdateMusicStream(*loops[i]);
                SetMusicVolume(*loops[i], vols[i]);
            }
        }

        // up to 16 nearest pickups light up their surroundings

        float lights[16 * 4];
        int lightCount = 0;
        std::vector<std::pair<float, const Item*>> near;

        // hollowmere's door lanterns

        for (int i = 1; i <= 4 && lightCount < 12; i++) {
            const Placed& st = gPlaced[i];

            if (Vector3Distance(st.pos, viewC) > 40.0f) continue;

            Vector3 l = worldOf(st.pos, st.yaw, -1.2f, -2.75f);
            lights[lightCount * 4 + 0] = l.x;
            lights[lightCount * 4 + 1] = 1.9f - 0.45f;
            lights[lightCount * 4 + 2] = l.z;
            lights[lightCount * 4 + 3] = 2.0f;
            lightCount++;
        }

        // the chapel's candles: the six closest stands get a light, flickering a little

        if (Vector3Distance(viewC, chapelPos) < 45.0f) {
            std::vector<std::pair<float, int>> stands;

            for (int i = 0; i < 8; i++) {
                Vector3 c = ruinPoint(chapelPos, chapelYaw, candleStands[i].x, candleStands[i].y);
                stands.push_back({Vector3Distance(c, viewC), i});
            }

            std::sort(stands.begin(), stands.end());

            for (int k = 0; k < 6 && lightCount < 16; k++) {
                const Vector3& cs = candleStands[stands[k].second];
                Vector3 c = ruinPoint(chapelPos, chapelYaw, cs.x, cs.y);
                float t = (float)GetTime();
                lights[lightCount * 4 + 0] = c.x;
                lights[lightCount * 4 + 1] = cs.z - 0.45f + 0.05f * sinf(t * 9.0f + cs.x * 3.0f) * sinf(t * 5.3f + cs.y);
                lights[lightCount * 4 + 2] = c.z;
                lights[lightCount * 4 + 3] = 2.0f;
                lightCount++;
            }
        }

        for (const auto& it : items) {
            if (it.taken) continue;

            float d = Vector3Distance(it.pos, viewC);

            if (d < 35.0f) near.push_back({d, &it});
        }

        std::sort(near.begin(), near.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

        for (const auto& n : near) {
            if (lightCount >= 16) break;

            float pulse = 0.85f + 0.15f * sinf(n.second->age * 3.0f);
            lights[lightCount * 4 + 0] = n.second->pos.x;
            lights[lightCount * 4 + 1] = n.second->pos.y + 0.15f * pulse;
            lights[lightCount * 4 + 2] = n.second->pos.z;
            lights[lightCount * 4 + 3] = n.second->kind == 2 ? 2.0f : (float)n.second->kind;
            lightCount++;
        }

        for (const auto& g : graces) {
            if (lightCount >= 16 || Vector3Distance(g.pos, viewC) > 40.0f) continue;

            lights[lightCount * 4 + 0] = g.pos.x;
            lights[lightCount * 4 + 1] = g.pos.y + 0.3f;
            lights[lightCount * 4 + 2] = g.pos.z;
            lights[lightCount * 4 + 3] = 2.0f;
            lightCount++;
        }

        if (lightCount < 16 && Vector3Distance(peddlerPos, viewC) < 40.0f) {
            Vector3 side = {cosf(peddlerYaw * DEG2RAD), 0, -sinf(peddlerYaw * DEG2RAD)};
            Vector3 lp0 = Vector3Add(peddlerPos, Vector3Scale(side, 0.75f));
            lights[lightCount * 4 + 0] = lp0.x;
            lights[lightCount * 4 + 1] = 0.4f;
            lights[lightCount * 4 + 2] = lp0.z;
            lights[lightCount * 4 + 3] = 2.0f;
            lightCount++;
        }

        for (const auto& b : bolts) {
            if (lightCount >= 16) break;

            lights[lightCount * 4 + 0] = b.pos.x;
            lights[lightCount * 4 + 1] = b.pos.y;
            lights[lightCount * 4 + 2] = b.pos.z;
            lights[lightCount * 4 + 3] = 0.0f;
            lightCount++;
        }

        if (stainActive && lightCount < 16 && Vector3Distance(stainPos, viewC) < 40.0f) {
            lights[lightCount * 4 + 0] = stainPos.x;
            lights[lightCount * 4 + 1] = 0.1f;
            lights[lightCount * 4 + 2] = stainPos.z;
            lights[lightCount * 4 + 3] = 0.0f;
            lightCount++;
        }

        if (lightCount > 0) SetShaderValueV(lit, itemLightsLoc, lights, SHADER_UNIFORM_VEC4, lightCount);

        SetShaderValue(lit, itemLightCountLoc, &lightCount, SHADER_UNIFORM_INT);

        // pass 1: draw the 3d scene into a texture

        // where the knight is drawn: on its feet, or seated on the saddle and carried by the horse's chest bone

        Vector3 kPos = player.pos;
        Quaternion kRot = QuaternionFromAxisAngle({0, 1, 0}, player.facing * DEG2RAD);
        int mountIdx = riding >= 0 ? riding : taming;

        if (mountIdx >= 0) riderXform(horses[mountIdx], taming >= 0 ? -bal * 0.5f : 0.0f, kPos, kRot);

        Vector3 kAxis;
        float kAngle;
        QuaternionToAxisAngle(kRot, &kAxis, &kAngle);
        kAngle *= RAD2DEG;

        // daylight: 1 at a grey noon, 0 through the night, with a slow dusk and dawn between

        float dayNow = fmodf(worldTime / dayLength, 1.0f);
        float daylight = Clamp((cosf(2 * PI * (dayNow - 0.25f)) + 0.25f) / 0.6f, 0.0f, 1.0f);
        daylight = daylight * daylight * (3 - 2 * daylight);
        float fogNow[3] = {Lerp(fogCol[0], 0.085f, daylight), Lerp(fogCol[1], 0.095f, daylight), Lerp(fogCol[2], 0.105f, daylight)};
        SetShaderValue(lit, daylightLoc, &daylight, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lit, fogLoc, fogNow, SHADER_UNIFORM_VEC3);

        // reflection pass: mirror the camera through the ground and draw what would show in the water
        // (no ground, fog or effects, and only what's near enough to matter)

        {
            float reflFlag = reflections ? 1.0f : 0.0f;
            float tNow = (float)GetTime();
            SetShaderValue(lit, reflOnLoc, &reflFlag, SHADER_UNIFORM_FLOAT);
            SetShaderValue(lit, timeNowLoc, &tNow, SHADER_UNIFORM_FLOAT);
            SetShaderValue(lit, rainNowLoc, &rainAmount, SHADER_UNIFORM_FLOAT);
        }

        if (reflections) {
            Camera3D rc = cam;
            rc.position.y = -cam.position.y;
            rc.target.y = -cam.target.y;
            float rcPos[3] = {rc.position.x, rc.position.y, rc.position.z};
            float zeroR = 0.0f;
            float noEmitR[3] = {0, 0, 0};
            SetShaderValue(lit, viewPosLoc, rcPos, SHADER_UNIFORM_VEC3);

            BeginTextureMode(reflRT);
            ClearBackground({(unsigned char)(fogNow[0] * 255), (unsigned char)(fogNow[1] * 255), (unsigned char)(fogNow[2] * 255), 255});
            BeginMode3D(rc);

            for (const auto& t : trees) {
                if (Vector2Distance({t.pos.x, t.pos.z}, {viewC.x, viewC.z}) > 40.0f) continue;

                setMat(t.kind == 2 ? M_WOOD : M_FOLIAGE);
                DrawModelEx(treeModels[t.kind], t.pos, {0, 1, 0}, t.spin, {t.scale, t.scale, t.scale}, WHITE);
            }

            for (const auto& pr : props) {
                if (pr.kind >= propKinds || pr.kind == 2 || pr.kind == 6) continue;
                if (Vector2Distance({pr.pos.x, pr.pos.z}, {viewC.x, viewC.z}) > 25.0f) continue;

                DrawModelEx(propModels[pr.kind], pr.pos, {0, 1, 0}, pr.spin, {pr.scale, pr.scale, pr.scale}, WHITE);
            }

            if (Vector3Distance(chapelPos, viewC) < 70.0f) {
                DrawModelEx(chapelParts[CH_SHELL], chapelPos, {0, 1, 0}, chapelYaw, {1, 1, 1}, WHITE);
                DrawModelEx(chapelParts[CH_FACADE], chapelPos, {0, 1, 0}, chapelYaw, {1, 1, 1}, WHITE);
            }
            if (Vector3Distance(circlePos, viewC) < 50.0f) DrawModelEx(circleModel, circlePos, {0, 1, 0}, circleYaw, {1, 1, 1}, WHITE);

            // grace flames

            for (const auto& g : graces) {
                if (Vector3Distance(g.pos, viewC) > 40.0f) continue;

                float pulse = 0.85f + 0.15f * sinf((float)GetTime() * 2.3f + g.pos.x);
                float glow[3] = {1.6f * pulse, 1.15f * pulse, 0.45f * pulse};
                float whiten = 0.25f;
                SetShaderValue(lit, emissiveLoc, glow, SHADER_UNIFORM_VEC3);
                SetShaderValue(lit, hitFlashLoc, &whiten, SHADER_UNIFORM_FLOAT);
                DrawModelEx(itemModels[1], Vector3Add(g.pos, {0, 0.15f + 0.05f * sinf((float)GetTime() * 1.7f), 0}), {0, 1, 0}, (float)GetTime() * 25.0f, {2.6f, 3.4f, 2.6f}, {255, 210, 120, 255});
            }

            SetShaderValue(lit, emissiveLoc, noEmitR, SHADER_UNIFORM_VEC3);
            SetShaderValue(lit, hitFlashLoc, &zeroR, SHADER_UNIFORM_FLOAT);

            // you and everyone else (the night rider is left out, it lives on its horse), with the same rim light as above

            float rimR = 0.2f + 0.8f * daylight;
            SetShaderValue(lit, rimLoc, &rimR, SHADER_UNIFORM_FLOAT);

            for (Fighter* f : everyone) {
                if (f->hidden || f->kind == 4) continue;
                if (Vector2Distance({f->pos.x, f->pos.z}, {viewC.x, viewC.z}) > 30.0f) continue;

                if (f == &player) DrawModelEx(f->model, kPos, kAxis, kAngle, {1, 1, 1}, f->tint);
                else DrawModelEx(f->model, f->pos, {0, 1, 0}, f->facing, {f->scale, f->scale, f->scale}, f->tint);
            }

            for (int hi = 0; hi < horseCount; hi++) {
                Horse& hr = horses[hi];

                if (hi == steedIdx && !riderActive && steedFlee <= 0) continue;
                if (Vector3Distance(hr.pos, viewC) > 30.0f) continue;

                DrawModelEx(hr.model, hr.pos, {0, 1, 0}, hr.facing, {horseScale, horseScale, horseScale}, hr.tint);
            }

            SetShaderValue(lit, rimLoc, &zeroR, SHADER_UNIFORM_FLOAT);
            EndMode3D();
            EndTextureMode();
            SetShaderValue(lit, viewPosLoc, camPos, SHADER_UNIFORM_VEC3);
        }

        BeginTextureMode(scene);

        unsigned char boost = (unsigned char)(flash * 60);
        Color sky = {(unsigned char)Lerp(night.r, 20, daylight), (unsigned char)Lerp(night.g, 22, daylight), (unsigned char)Lerp(night.b, 25, daylight), 255};

        // both buffers start empty (material 0), then the sky colour is painted into the colour buffer only

        rlActiveDrawBuffers(2);
        ClearBackground({0, 0, 0, 0});
        BeginShaderMode(fxShader);
        DrawRectangle(0, 0, screenW, screenH, {(unsigned char)fminf(255, sky.r + boost), (unsigned char)fminf(255, sky.g + boost), (unsigned char)fminf(255, sky.b + boost), 255});
        rlDrawRenderBatchActive();

        BeginMode3D(cam);

        float one = 1.0f;
        float zero = 0.0f;
        setMat(M_GROUND);
        SetShaderValue(lit, groundModeLoc, &one, SHADER_UNIFORM_FLOAT);
        DrawModel(ground, {0, 0, 0}, 1.0f, WHITE);
        SetShaderValue(lit, groundModeLoc, &zero, SHADER_UNIFORM_FLOAT);

        // skip anything the fog has already swallowed

        for (const auto& t : trees) {
            if (Vector2Distance({t.pos.x, t.pos.z}, {viewC.x, viewC.z}) > 90.0f) continue;

            setMat(t.kind == 2 ? M_WOOD : M_FOLIAGE);
            DrawModelEx(treeModels[t.kind], t.pos, {0, 1, 0}, t.spin, {t.scale, t.scale, t.scale}, WHITE);
        }

        // the wall of trees at the edge, only once you're near enough to see it

        if (fmaxf(fabsf(viewC.x), fabsf(viewC.z)) > 35.0f) {
            for (const auto& t : edgeTrees) {
                if (fabsf(t.pos.x - viewC.x) > 75.0f || fabsf(t.pos.z - viewC.z) > 75.0f) continue;
                if (Vector2Distance({t.pos.x, t.pos.z}, {viewC.x, viewC.z}) > 75.0f) continue;

                setMat(t.kind == 2 ? M_WOOD : M_FOLIAGE);
                DrawModelEx(treeModels[t.kind], t.pos, {0, 1, 0}, t.spin, {t.scale, t.scale, t.scale}, WHITE);
            }
        }

        for (const auto& p : props) {
            if (p.kind == colliderKind || p.kind == gateKind) continue;
            if (lineGrass && (p.kind == 2 || p.kind == 6)) continue;
            if (Vector2Distance({p.pos.x, p.pos.z}, {viewC.x, viewC.z}) > propCull[p.kind]) continue;

            const int propMat[7] = {M_STONE, M_FOLIAGE, M_GRASS, M_FLOWER, M_FOLIAGE, M_FLOWER, M_GRASS};
            setMat(p.kind < 7 ? propMat[p.kind] : M_NONE);
            DrawModelEx(propModels[p.kind], p.pos, {0, 1, 0}, p.spin, {p.scale, p.scale, p.scale}, WHITE);
        }

        // the ruined chapel, the stone circle, and the chest (its lid swings up on the hinge)

        setMat(M_STONE);

        if (Vector3Distance(chapelPos, viewC) < 120.0f) {
            // from inside, the front wall would stand between the camera and you, so it steps aside

            bool fromInside = insideChapel(viewC, 0.5f);
            const int chapelMat[CH_PARTS] = {M_STONE, M_STONE, M_WOOD, M_METAL, M_CLOTH, M_STONE, M_GLOW};

            float one = 1.0f;
            SetShaderValue(lit, masonryLoc, &one, SHADER_UNIFORM_FLOAT);

            for (int i = 0; i < CH_GLASS; i++) {
                if (i == CH_FACADE && fromInside) continue;

                if (i == CH_WOOD) SetShaderValue(lit, masonryLoc, &zero, SHADER_UNIFORM_FLOAT);

                setMat(chapelMat[i]);
                DrawModelEx(chapelParts[i], chapelPos, {0, 1, 0}, chapelYaw, {1, 1, 1}, WHITE);
            }

            SetShaderValue(lit, masonryLoc, &zero, SHADER_UNIFORM_FLOAT);

            // stained glass and candle flames light themselves

            float glassLit = 0.75f;
            SetShaderValue(lit, selfLitLoc, &glassLit, SHADER_UNIFORM_FLOAT);
            setMat(M_GLOW);
            DrawModelEx(chapelParts[CH_GLASS], chapelPos, {0, 1, 0}, chapelYaw, {1, 1, 1}, WHITE);
            SetShaderValue(lit, selfLitLoc, &zero, SHADER_UNIFORM_FLOAT);
            setMat(M_STONE);
        }

        if (Vector3Distance(circlePos, viewC) < 100.0f) DrawModelEx(circleModel, circlePos, {0, 1, 0}, circleYaw, {1, 1, 1}, WHITE);

        if (Vector3Distance(chestPos, viewC) < 60.0f) {
            setMat(M_WOOD);
            DrawModelEx(chestBase, chestPos, {0, 1, 0}, chestYaw, {1, 1, 1}, WHITE);
            Quaternion lq = QuaternionMultiply(QuaternionFromAxisAngle({0, 1, 0}, chestYaw * DEG2RAD), QuaternionFromAxisAngle({1, 0, 0}, -lidAngle));
            Vector3 la;
            float lang;
            QuaternionToAxisAngle(lq, &la, &lang);
            DrawModelEx(chestLid, Vector3Add(lidHinge, {0, 0.44f, 0}), la, lang * RAD2DEG, {1, 1, 1}, WHITE);
        }

        // grace flames: an ember shape burning gold

        for (const auto& g : graces) {
            if (Vector3Distance(g.pos, viewC) > 70.0f) continue;

            float pulse = 0.85f + 0.15f * sinf((float)GetTime() * 2.3f + g.pos.x);
            float glow[3] = {1.6f * pulse, 1.15f * pulse, 0.45f * pulse};
            float whiten = 0.25f;
            SetShaderValue(lit, emissiveLoc, glow, SHADER_UNIFORM_VEC3);
            SetShaderValue(lit, hitFlashLoc, &whiten, SHADER_UNIFORM_FLOAT);
            setMat(M_GLOW);
            DrawModelEx(itemModels[1], Vector3Add(g.pos, {0, 0.15f + 0.05f * sinf((float)GetTime() * 1.7f), 0}), {0, 1, 0}, (float)GetTime() * 25.0f, {2.6f, 3.4f, 2.6f}, {255, 210, 120, 255});
        }

        {
            float noGlow[3] = {0, 0, 0};
            SetShaderValue(lit, emissiveLoc, noGlow, SHADER_UNIFORM_VEC3);
            SetShaderValue(lit, hitFlashLoc, &zero, SHADER_UNIFORM_FLOAT);
        }

        // pickups spin and bob a little above the ground, embers glow

        for (const auto& it : items) {
            if (it.taken || Vector3Distance(it.pos, viewC) > 50.0f) continue;

            // lit from inside: a strong colored glow plus a pulse, so they read as the brightest things around

            float pulse = 0.8f + 0.2f * sinf(it.age * 4.0f);
            // red reads darker than orange to the ascii pass, so the flask gets pushed harder

            float emit[3] = {it.kind == 0 ? 1.9f * pulse : 1.2f * pulse, it.kind == 0 ? 0.42f * pulse : 0.62f * pulse, it.kind == 0 ? 0.34f * pulse : 0.2f * pulse};

            if (it.kind == 2) {
                emit[0] = 1.5f * pulse;
                emit[1] = 1.2f * pulse;
                emit[2] = 0.45f * pulse;
            }

            float shine = 1.5f;
            float whiten = it.kind == 0 ? 0.28f : 0.15f;
            SetShaderValue(lit, emissiveLoc, emit, SHADER_UNIFORM_VEC3);
            SetShaderValue(lit, hitFlashLoc, &whiten, SHADER_UNIFORM_FLOAT);
            SetShaderValue(lit, specLoc, &shine, SHADER_UNIFORM_FLOAT);
            float bob = it.pos.y + 0.2f + 0.08f * sinf(it.age * 2.5f);
            float sc = it.kind == 0 ? 2.1f : 1.9f;
            setMat(M_GLOW);
            DrawModelEx(itemModels[it.kind == 0 ? 0 : 1], {it.pos.x, bob, it.pos.z}, {0, 1, 0}, it.age * 70.0f, {sc, sc, sc}, it.kind == 2 ? Color{255, 215, 120, 255} : WHITE);
        }

        SetShaderValue(lit, emissiveLoc, noEmit, SHADER_UNIFORM_VEC3);
        SetShaderValue(lit, hitFlashLoc, &zero, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lit, specLoc, &zero, SHADER_UNIFORM_FLOAT);

        // horses (matte coats, no armor glint)

        for (int hi = 0; hi < horseCount; hi++) {
            Horse& h = horses[hi];

            if (hi == steedIdx && !riderActive && steedFlee <= 0) continue;
            if (Vector3Distance(h.pos, viewC) > 85.0f) continue;

            setMat(M_FUR);
            DrawModelEx(h.model, h.pos, {0, 1, 0}, h.facing, {horseScale, horseScale, horseScale}, h.tint);
        }

        // huts, cabins, wells and ruins (stone gets the cut-block look)

        for (const auto& st : gPlaced) {
            if (Vector3Distance(st.pos, viewC) > 100.0f) continue;

            bool stone = st.kind == ST_RUIN_HOUSE || st.kind == ST_RUIN_TOWER || st.kind == ST_WELL;
            float m = stone && st.kind != ST_WELL ? 1.0f : 0.0f;
            SetShaderValue(lit, masonryLoc, &m, SHADER_UNIFORM_FLOAT);
            setMat(stone ? M_STONE : M_WOOD);
            DrawModelEx(structModels[st.kind], st.pos, {0, 1, 0}, st.yaw, {1, 1, 1}, WHITE);

            // roof: lifted away while you're inside, unless you're looking through your own eyes

            bool under = &st - &gPlaced[0] == playerInside && camMode != CAM_FIRST;

            if (st.kind == ST_HUT && !under) DrawModelEx(hutRoof, st.pos, {0, 1, 0}, st.yaw, {1, 1, 1}, WHITE);
            if (st.kind == ST_CABIN && !under) DrawModelEx(cabinRoof, st.pos, {0, 1, 0}, st.yaw, {1, 1, 1}, WHITE);
        }

        SetShaderValue(lit, masonryLoc, &zero, SHADER_UNIFORM_FLOAT);

        // hollowmere's lanterns, hung by the doors

        {
            float glow[3] = {1.6f, 0.9f, 0.3f};
            SetShaderValue(lit, emissiveLoc, glow, SHADER_UNIFORM_VEC3);
            setMat(M_GLOW);

            for (int i = 1; i <= 4; i++) {
                const Placed& st = gPlaced[i];

                if (Vector3Distance(st.pos, viewC) > 70.0f) continue;

                Vector3 l = worldOf(st.pos, st.yaw, -1.2f, st.kind == ST_CABIN ? -2.7f : -2.75f);
                l.y = 1.9f;
                DrawModelEx(itemModels[1], l, {0, 1, 0}, 0, {1.3f, 1.3f, 1.3f}, {255, 200, 120, 255});
            }

            SetShaderValue(lit, emissiveLoc, noEmit, SHADER_UNIFORM_VEC3);
        }

        // villagers, in plain dyed cloth

        for (auto& v : villagers) {
            if (Vector3Distance(v.pos, viewC) > 70.0f) continue;

            float rimNow = 0.2f + 0.8f * daylight;
            SetShaderValue(lit, rimLoc, &rimNow, SHADER_UNIFORM_FLOAT);
            setMat(M_CLOTH);
            DrawModelEx(v.model, v.pos, {0, 1, 0}, v.yaw, {1, 1, 1}, v.tint);
            SetShaderValue(lit, rimLoc, &noFlash, SHADER_UNIFORM_FLOAT);
        }

        // wildlife

        setMat(M_FUR);

        for (auto& c : critters) {
            if (Vector3Distance(c.pos, viewC) > 75.0f) continue;

            Vector3 at = {c.pos.x, c.alt, c.pos.z};

            if (c.kind == CR_DEER) {
                // body bobs at a run; legs swing in diagonal pairs from the hips

                float run = Clamp(c.speed / 8.5f, 0.0f, 1.0f);
                float bob = fabsf(sinf(c.phase * PI)) * 0.1f * run;
                DrawModelEx(deerModel, Vector3Add(at, {0, bob, 0}), {0, 1, 0}, c.yaw, {1, 1, 1}, WHITE);

                const Vector3 hips[4] = {{0.15f, 0.95f, 0.48f}, {-0.15f, 0.95f, 0.48f}, {0.15f, 0.95f, -0.48f}, {-0.15f, 0.95f, -0.48f}};
                float amp = c.speed > 0.05f ? 0.35f + 0.45f * run : 0.0f;
                float cy = cosf(c.yaw * DEG2RAD), sy = sinf(c.yaw * DEG2RAD);

                for (int k = 0; k < 4; k++) {
                    float swing = sinf(c.phase * PI + ((k == 0 || k == 3) ? 0.0f : PI)) * amp;
                    deerLeg.transform = MatrixRotateX(swing);
                    Vector3 h = hips[k];
                    Vector3 hw = {at.x + h.x * cy + h.z * sy, at.y + h.y + bob, at.z - h.x * sy + h.z * cy};
                    DrawModelEx(deerLeg, hw, {0, 1, 0}, c.yaw, {1, 1, 1}, WHITE);
                }

                deerLeg.transform = MatrixIdentity();
            } else if (c.kind == CR_RABBIT) {
                DrawModelEx(rabbitModel, at, {0, 1, 0}, c.yaw, {1.4f, 1.4f, 1.4f}, WHITE);
            } else {
                // crows: wings beat in flight, folded away on the ground (a bit oversized so they read)

                const float cs = 2.2f;

                DrawModelEx(crowModel, at, {0, 1, 0}, c.yaw, {cs, cs, cs}, WHITE);

                if (c.state != 0 || c.alt > 0.1f) {
                    float flap = sinf(c.phase * 15.0f) * 0.9f;
                    float cy = cosf(c.yaw * DEG2RAD), sy = sinf(c.yaw * DEG2RAD);
                    Vector3 sh = {at.x, at.y + 0.2f * cs, at.z};
                    Vector3 off = {0.06f * cs * cy, 0, -0.06f * cs * sy};
                    crowWing.transform = MatrixRotateZ(flap);
                    DrawModelEx(crowWing, Vector3Add(sh, off), {0, 1, 0}, c.yaw, {cs, cs, cs}, WHITE);
                    crowWing.transform = MatrixMultiply(MatrixRotateY(PI), MatrixRotateZ(-flap));
                    DrawModelEx(crowWing, Vector3Subtract(sh, off), {0, 1, 0}, c.yaw, {cs, cs, cs}, WHITE);
                    crowWing.transform = MatrixIdentity();
                }
            }
        }

        // the peddler, in ashen browns

        if (Vector3Distance(peddlerPos, viewC) < 70.0f) {
            float rimNow = 0.2f + 0.8f * daylight;
            SetShaderValue(lit, rimLoc, &rimNow, SHADER_UNIFORM_FLOAT);
            setMat(M_CLOTH);
            DrawModelEx(peddler, peddlerPos, {0, 1, 0}, peddlerYaw, {1, 1, 1}, {95, 78, 62, 255});
            SetShaderValue(lit, rimLoc, &noFlash, SHADER_UNIFORM_FLOAT);

            float glow[3] = {1.7f, 1.0f, 0.35f};
            SetShaderValue(lit, emissiveLoc, glow, SHADER_UNIFORM_VEC3);
            Vector3 side = {cosf(peddlerYaw * DEG2RAD), 0, -sinf(peddlerYaw * DEG2RAD)};
            setMat(M_GLOW);
            DrawModelEx(itemModels[1], Vector3Add(peddlerPos, Vector3Add(Vector3Scale(side, 0.75f), {0, 0.05f, 0})), {0, 1, 0}, 0, {1.6f, 1.6f, 1.6f}, {255, 200, 120, 255});
            SetShaderValue(lit, emissiveLoc, noEmit, SHADER_UNIFORM_VEC3);
        }

        if (aldricSitting && Vector3Distance(aldricSeat, viewC) < 70.0f) {
            float rimNow = 0.2f + 0.8f * daylight;
            SetShaderValue(lit, rimLoc, &rimNow, SHADER_UNIFORM_FLOAT);
            setMat(M_METAL);
            DrawModelEx(aldric.model, aldricSeat, {0, 1, 0}, aldricYaw, {1, 1, 1}, aldric.tint);
            SetShaderValue(lit, rimLoc, &noFlash, SHADER_UNIFORM_FLOAT);
        }

        // while drinking, the flask is in your hand, glowing red, following the hand's every turn

        if (player.action == DRINK && player.actionFrame > 3 && player.actionFrame < 75 && (int)player.out.global.size() > handBone) {
            const Transform& g = player.out.global[handBone];
            const Transform& b = player.model.skeleton.bindPose[handBone];
            Quaternion q = QuaternionMultiply(kRot, QuaternionMultiply(g.rotation, QuaternionInvert(b.rotation)));
            Vector3 at = Vector3Add(kPos, Vector3RotateByQuaternion(g.translation, kRot));
            at = Vector3Add(at, Vector3RotateByQuaternion({0.06f, -0.04f, 0.02f}, q));
            Vector3 axis;
            float ang;
            QuaternionToAxisAngle(q, &axis, &ang);
            float glow[3] = {1.6f, 0.35f, 0.3f};
            SetShaderValue(lit, emissiveLoc, glow, SHADER_UNIFORM_VEC3);
            setMat(M_GLOW);
            DrawModelEx(itemModels[0], at, axis, ang * RAD2DEG, {1.4f, 1.4f, 1.4f}, WHITE);
            SetShaderValue(lit, emissiveLoc, noEmit, SHADER_UNIFORM_VEC3);
        }

        // fighters, with armor glint, flashing white for a moment when struck

        float armorSpec = 0.7f;
        SetShaderValue(lit, specLoc, &armorSpec, SHADER_UNIFORM_FLOAT);

        for (Fighter* f : everyone) {
            float hf = f->flashTime > 0 ? 1.0f : 0.0f;
            SetShaderValue(lit, hitFlashLoc, &hf, SHADER_UNIFORM_FLOAT);

            if (f->hidden) continue;

            SetShaderValue(lit, emissiveLoc, noEmit, SHADER_UNIFORM_VEC3);

            // fighters get a rim light, stronger by day when the flat grey would swallow them

            float rimNow = 0.2f + 0.8f * daylight;
            SetShaderValue(lit, rimLoc, &rimNow, SHADER_UNIFORM_FLOAT);

            setMat(f->isPlayer || f->ally ? M_METAL : M_ENEMY);

            if (f == &player) {
                if (!(camMode == CAM_FIRST && screen == PLAYING)) DrawModelEx(f->model, kPos, kAxis, kAngle, {1, 1, 1}, f->tint);

                continue;
            }

            if (f->kind == 4 && f->action != DEAD) {
                Vector3 rp;
                Quaternion rq;

                if (riderXform(horses[steedIdx], 0.0f, rp, rq)) {
                    Vector3 ra;
                    float rang;
                    QuaternionToAxisAngle(rq, &ra, &rang);
                    DrawModelEx(f->model, rp, ra, rang * RAD2DEG, {1, 1, 1}, f->tint);
                }

                continue;
            }

            float burn[3] = {0, 0, 0};

            if (f->kind == 5 && f->action != DEAD) {
                // phantoms glow a cold blue

                burn[0] = 0.12f;
                burn[1] = 0.2f;
                burn[2] = 0.5f;
            }

            // aldric glows faintly gold while he fights for you; the locket catches the light on its thief

            if (f->ally && f->action != DEAD) {
                burn[0] = 0.3f;
                burn[1] = 0.22f;
                burn[2] = 0.08f;
            }

            if (f == &enemies[locketBandit] && questStage == 1 && !hasLocket && f->action != DEAD) {
                float p = 0.6f + 0.4f * sinf((float)GetTime() * 3.0f);
                burn[0] = 0.45f * p;
                burn[1] = 0.35f * p;
                burn[2] = 0.1f * p;
            }

            if (f->kind == 3 && f->phase == 2 && f->action != DEAD) {
                float p = 0.7f + 0.3f * sinf((float)GetTime() * 5.0f);
                burn[0] = 0.55f * p;
                burn[1] = 0.06f * p;
                burn[2] = 0.03f * p;
            }

            SetShaderValue(lit, emissiveLoc, burn, SHADER_UNIFORM_VEC3);
            DrawModelEx(f->model, f->pos, {0, 1, 0}, f->facing, {f->scale, f->scale, f->scale}, f->tint);
        }

        SetShaderValue(lit, hitFlashLoc, &noFlash, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lit, specLoc, &noFlash, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lit, emissiveLoc, noEmit, SHADER_UNIFORM_VEC3);
        SetShaderValue(lit, rimLoc, &noFlash, SHADER_UNIFORM_FLOAT);

        for (Fighter* f : everyone) {
            if (f->action == ATTACK && !f->hidden) drawTrail(*f, (f == &player ? pAttacks : attacks)[f->comboStep]);
        }

        // spinning slash: a pale ring around you while it whirls

        if (player.action == SKILL && player.skillKind == 0 && player.actionFrame > 18 && player.actionFrame < 55) {
            float a0 = player.facing * DEG2RAD;

            for (int k = 0; k < 24; k++) {
                float u0 = a0 - k * 0.13f;
                float u1 = a0 - (k + 1) * 0.13f;
                unsigned char b = (unsigned char)(230 * (1.0f - k / 24.0f));
                Vector3 p0 = {player.pos.x + sinf(u0) * 2.2f, 1.15f, player.pos.z + cosf(u0) * 2.2f};
                Vector3 p1 = {player.pos.x + sinf(u1) * 2.2f, 1.15f, player.pos.z + cosf(u1) * 2.2f};
                DrawLine3D(p0, p1, {b, b, (unsigned char)(b * 0.9f), 255});
            }
        }

        // the warden's shockwave rings

        for (const auto& sh : shocks) {
            float r = 0.5f + sh.age * 7.5f;
            unsigned char b = (unsigned char)(255 * (1.0f - sh.age / 0.6f));

            for (int k = 0; k < 36; k++) {
                float u0 = k / 36.0f * 2 * PI;
                float u1 = (k + 1) / 36.0f * 2 * PI;
                DrawLine3D({sh.pos.x + cosf(u0) * r, 0.15f, sh.pos.z + sinf(u0) * r}, {sh.pos.x + cosf(u1) * r, 0.15f, sh.pos.z + sinf(u1) * r}, {255, (unsigned char)(b * 0.4f), (unsigned char)(b * 0.2f), 255});
            }
        }

        // (sparks and rain are drawn after the ascii pass so they stay crisp)

        // fog goes last, see-through, without writing depth so layers stack up behind each other

        rlDisableDepthMask();

        float lit01 = 1.0f + flash * 2.5f;
        Color mistCol = {(unsigned char)fminf(255, 55 * lit01), (unsigned char)fminf(255, 70 * lit01), (unsigned char)fminf(255, 85 * lit01), 40};
        DrawPlane({viewC.x, 0.45f, viewC.z}, {140, 140}, mistCol);
        mistCol.a = 22;
        DrawPlane({viewC.x, 1.1f, viewC.z}, {140, 140}, mistCol);

        for (const auto& fc : fogCards) {
            float d = Vector3Distance(fc.pos, viewC);

            // fade cards out up close so you walk into the fog instead of through a flat sheet

            float fade = Clamp((d - 6.0f) / 10.0f, 0.0f, 1.0f);

            if (fade <= 0) continue;

            Color c = {(unsigned char)fminf(255, 80 * lit01), (unsigned char)fminf(255, 98 * lit01), (unsigned char)fminf(255, 118 * lit01), (unsigned char)(fc.alpha * fade)};
            DrawBillboard(cam, fogTex, fc.pos, fc.size, c);
        }

        // soft halos so pickups catch the eye through the rain

        // additive glow: a wide halo, a hot core, a faint pillar of light to spot them from afar, and rising sparks

        BeginBlendMode(BLEND_ADDITIVE);

        for (const auto& it : items) {
            float d = Vector3Distance(it.pos, viewC);

            if (it.taken || d > 60.0f) continue;

            float pulse = 0.75f + 0.25f * sinf(it.age * 3.0f);
            bool ember = it.kind != 0;
            Color wide = ember ? Color{255, 140, 40, (unsigned char)(150 * pulse)} : Color{255, 45, 30, (unsigned char)(150 * pulse)};
            Color core = ember ? Color{255, 220, 150, (unsigned char)(220 * pulse)} : Color{255, 150, 130, (unsigned char)(210 * pulse)};
            Color beam = ember ? Color{255, 160, 60, 70} : Color{255, 60, 45, 70};
            Vector3 c = {it.pos.x, it.pos.y + 0.5f, it.pos.z};

            DrawBillboard(cam, fogTex, c, 2.8f, wide);
            DrawBillboard(cam, fogTex, c, 1.0f, core);
            DrawBillboardPro(cam, fogTex, {0, 0, (float)fogTex.width, (float)fogTex.height}, {it.pos.x, it.pos.y + 2.2f, it.pos.z}, {0, 1, 0},
                             {0.55f, 5.0f}, {0.275f, 2.5f}, 0.0f, beam);

            for (int k = 0; k < 4; k++) {
                float t = fmodf(it.age * 0.6f + k * 0.25f, 1.0f);
                float a = k * 1.7f + it.age * 0.8f;
                Vector3 sp = {it.pos.x + cosf(a) * 0.3f, it.pos.y + 0.3f + t * 1.8f, it.pos.z + sinf(a) * 0.3f};
                unsigned char b = (unsigned char)(255 * (1.0f - t));
                Color sc = ember ? Color{b, (unsigned char)(b * 0.7f), (unsigned char)(b * 0.3f), 255} : Color{b, (unsigned char)(b * 0.3f), (unsigned char)(b * 0.25f), 255};
                DrawLine3D(sp, {sp.x, sp.y + 0.12f, sp.z}, sc);
            }
        }

        // graces: a tall soft golden glow with motes drifting up

        float now = (float)GetTime();

        for (const auto& g : graces) {
            if (Vector3Distance(g.pos, viewC) > 70.0f) continue;

            float pulse = 0.8f + 0.2f * sinf(now * 2.3f + g.pos.x);
            DrawBillboard(cam, fogTex, Vector3Add(g.pos, {0, 0.8f, 0}), 3.6f, {255, 190, 80, (unsigned char)(150 * pulse)});
            DrawBillboard(cam, fogTex, Vector3Add(g.pos, {0, 0.6f, 0}), 1.2f, {255, 235, 170, (unsigned char)(220 * pulse)});
            DrawBillboardPro(cam, fogTex, {0, 0, (float)fogTex.width, (float)fogTex.height}, Vector3Add(g.pos, {0, 3.0f, 0}), {0, 1, 0},
                             {0.7f, 6.5f}, {0.35f, 3.25f}, 0.0f, {255, 200, 90, 60});

            for (int k = 0; k < 6; k++) {
                float t = fmodf(now * 0.35f + k / 6.0f, 1.0f);
                float a = k * 2.1f + now * 0.5f;
                Vector3 sp = {g.pos.x + cosf(a) * 0.5f * t, 0.3f + t * 3.0f, g.pos.z + sinf(a) * 0.5f * t};
                unsigned char b = (unsigned char)(255 * (1.0f - t));
                DrawLine3D(sp, {sp.x, sp.y + 0.15f, sp.z}, {b, (unsigned char)(b * 0.8f), (unsigned char)(b * 0.35f), 255});
            }
        }

        // the fog wall: a pale gold sheet across the chapel arch, with light running up through it

        if (!bossDead && Vector3Distance(gateCenter, viewC) < 70.0f) {
            Vector3 gr = {cosf(chapelYaw * DEG2RAD), 0, -sinf(chapelYaw * DEG2RAD)};
            Vector3 a = Vector3Add(gateCenter, Vector3Scale(gr, -1.75f));
            Vector3 b = Vector3Add(gateCenter, Vector3Scale(gr, 1.75f));
            Vector3 aTop = Vector3Add(a, {0, 5.6f, 0});
            Vector3 bTop = Vector3Add(b, {0, 5.6f, 0});
            float pulse = 0.8f + 0.2f * sinf(now * 1.7f);
            Color sheet = {200, 170, 110, (unsigned char)(70 * pulse)};

            rlDisableBackfaceCulling();
            DrawTriangle3D(a, b, bTop, sheet);
            DrawTriangle3D(a, bTop, aTop, sheet);
            rlEnableBackfaceCulling();

            for (int k = 0; k < 18; k++) {
                float x = -1.7f + k * 0.2f;
                float y0 = fmodf(now * (0.8f + 0.1f * (k % 3)) + k * 0.37f, 1.0f) * 5.6f;
                Vector3 base = Vector3Add(gateCenter, Vector3Scale(gr, x));
                unsigned char br = (unsigned char)(180 * pulse);
                DrawLine3D(Vector3Add(base, {0, y0, 0}), Vector3Add(base, {0, fminf(5.6f, y0 + 0.9f), 0}), {br, (unsigned char)(br * 0.85f), (unsigned char)(br * 0.55f), 255});
            }

            DrawBillboard(cam, fogTex, Vector3Add(gateCenter, {0, 2.8f, 0}), 6.0f, {255, 210, 140, (unsigned char)(60 * pulse)});
        }

        // crimson bolts: a hot core and a fading tail

        for (const auto& b : bolts) {
            DrawBillboard(cam, fogTex, b.pos, 1.4f, {255, 60, 40, 200});
            DrawBillboard(cam, fogTex, b.pos, 0.5f, {255, 210, 170, 255});
            Vector3 tail = Vector3Subtract(b.pos, Vector3Scale(b.vel, 0.05f));
            DrawLine3D(b.pos, tail, {255, 90, 60, 255});
        }

        // aldric's summon sign: a small gold glyph on the ground by the fog

        if (questStage == 2 && !bossDead && !aldricSummoned && Vector3Distance(signPos, viewC) < 60.0f) {
            float pulse = 0.7f + 0.3f * sinf(now * 2.0f);
            DrawBillboard(cam, fogTex, Vector3Add(signPos, {0, 0.3f, 0}), 1.8f, {255, 200, 90, (unsigned char)(150 * pulse)});
            DrawBillboard(cam, fogTex, Vector3Add(signPos, {0, 0.2f, 0}), 0.6f, {255, 240, 190, (unsigned char)(230 * pulse)});

            for (int k = 0; k < 12; k++) {
                float u0 = k / 12.0f * 2 * PI + now * 0.6f;
                float u1 = (k + 1) / 12.0f * 2 * PI + now * 0.6f;
                DrawLine3D({signPos.x + cosf(u0) * 0.7f, 0.05f, signPos.z + sinf(u0) * 0.7f}, {signPos.x + cosf(u1) * 0.7f, 0.05f, signPos.z + sinf(u1) * 0.7f},
                           {(unsigned char)(230 * pulse), (unsigned char)(190 * pulse), 90, 255});
            }
        }

        // your bloodstain: a red-gold smoulder where you fell

        if (stainActive && Vector3Distance(stainPos, viewC) < 70.0f) {
            float pulse = 0.7f + 0.3f * sinf(now * 3.0f);
            DrawBillboard(cam, fogTex, Vector3Add(stainPos, {0, 0.4f, 0}), 2.4f, {255, 70, 40, (unsigned char)(170 * pulse)});
            DrawBillboard(cam, fogTex, Vector3Add(stainPos, {0, 0.3f, 0}), 0.9f, {255, 200, 120, (unsigned char)(220 * pulse)});
        }

        EndBlendMode();

        rlEnableDepthMask();

        EndMode3D();
        EndShaderMode();
        setMat(M_NONE);
        EndTextureMode();

        // glow and haze: shrink the scene (bright parts only for glow), then blur it both ways

        {
            float texel[2] = {1.0f / screenW, 1.0f / screenH};
            float gTexel[2] = {1.0f / glowW, 1.0f / glowH};
            float hx[2] = {gTexel[0], 0}, vy[2] = {0, gTexel[1]};
            SetShaderValue(downShader, downTexelLoc, texel, SHADER_UNIFORM_VEC2);

            auto down = [&](RenderTexture2D& into, float thresh, float gain) {
                SetShaderValue(downShader, downThreshLoc, &thresh, SHADER_UNIFORM_FLOAT);
                SetShaderValue(downShader, downGainLoc, &gain, SHADER_UNIFORM_FLOAT);
                BeginTextureMode(into);
                ClearBackground(BLACK);
                BeginShaderMode(downShader);
                DrawTexturePro(scene.texture, {0, 0, (float)screenW, -(float)screenH}, {0, 0, (float)glowW, (float)glowH}, {0, 0}, 0, WHITE);
                EndShaderMode();
                EndTextureMode();
            };

            auto blur = [&](RenderTexture2D& a, RenderTexture2D& b) {
                for (int pass = 0; pass < 2; pass++) {
                    BeginTextureMode(b);
                    BeginShaderMode(blurShader);
                    SetShaderValue(blurShader, blurDirLoc, hx, SHADER_UNIFORM_VEC2);
                    DrawTextureRec(a.texture, {0, 0, (float)glowW, -(float)glowH}, {0, 0}, WHITE);
                    EndShaderMode();
                    EndTextureMode();
                    BeginTextureMode(a);
                    BeginShaderMode(blurShader);
                    SetShaderValue(blurShader, blurDirLoc, vy, SHADER_UNIFORM_VEC2);
                    DrawTextureRec(b.texture, {0, 0, (float)glowW, -(float)glowH}, {0, 0}, WHITE);
                    EndShaderMode();
                    EndTextureMode();
                }
            };

            rlDisableColorBlend();
            down(glowA, glowThreshold, 2.2f);
            blur(glowA, glowB);
            down(hazeA, 0.0f, 1.0f);
            blur(hazeA, hazeB);
            rlEnableColorBlend();
        }

        // line grass: thin blades over the ascii, green and teal with bright tips, swaying with the wind
        // dense around you and thinning with distance; spots come from a hash of a world grid so they hold still

        if (lineGrass) {
            Vector3 camPos = cam.position;
            Vector3 camFwd = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
            float windLen = sqrtf(wind.x * wind.x + wind.z * wind.z);
            Vector2 windDir = windLen > 0.01f ? Vector2{wind.x / windLen, wind.z / windLen} : Vector2{1, 0};
            float gust = 0.55f + 0.15f * windLen / 3.0f + 0.45f * rainAmount;
            float now = (float)GetTime();

            // world size of one pixel, per metre away from the camera

            float pixel = 2.0f * tanf(cam.fovy * 0.5f * DEG2RAD) / screenH;

            // things that push the blades aside: you, everyone else, the horses

            struct Pusher {
                Vector2 pos;
                float r;
            };

            std::vector<Pusher> pushers;

            for (const Fighter* f : everyone) {
                if (f->hidden || f->action == DEAD) continue;
                if (Vector2Distance({f->pos.x, f->pos.z}, {viewC.x, viewC.z}) > 20.0f) continue;

                pushers.push_back({{f->pos.x, f->pos.z}, 0.75f * f->scale});
            }

            for (const auto& hr : horses) {
                if (Vector2Distance({hr.pos.x, hr.pos.z}, {viewC.x, viewC.z}) > 20.0f) continue;

                pushers.push_back({{hr.pos.x, hr.pos.z}, 1.2f});
            }

            const float cellG = 0.3f;
            const float reach = 26.0f;
            int gx0 = (int)floorf((viewC.x - reach) / cellG);
            int gx1 = (int)floorf((viewC.x + reach) / cellG);
            int gz0 = (int)floorf((viewC.z - reach) / cellG);
            int gz1 = (int)floorf((viewC.z + reach) / cellG);

            auto vtx = [](Vector3 p, float r, float g, float b, float a) {
                rlColor4ub((unsigned char)fminf(255, r * 255), (unsigned char)fminf(255, g * 255), (unsigned char)fminf(255, b * 255), (unsigned char)fminf(255, a * 255));
                rlVertex3f(p.x, p.y, p.z);
            };

            BeginTextureMode(grassRT);

            // with the depth mask off the clear only wipes colour, so the scene's depth survives

            rlDisableDepthMask();
            ClearBackground(BLANK);
            BeginMode3D(cam);
            rlDisableBackfaceCulling();
            BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);

            for (int gz = gz0; gz <= gz1; gz++) {
                for (int gx = gx0; gx <= gx1; gx++) {
                    unsigned int hs = (unsigned int)gx * 73856093u ^ (unsigned int)gz * 19349663u;

                    auto rnd = [&]() {
                        hs += 0x9e3779b9u;
                        unsigned int v = hs;
                        v ^= v >> 16;
                        v *= 0x7feb352du;
                        v ^= v >> 15;
                        v *= 0x846ca68bu;
                        v ^= v >> 16;
                        return (v & 0xffffff) / 16777216.0f;
                    };

                    float keepRoll = rnd();
                    float x = (gx + rnd()) * cellG;
                    float z = (gz + rnd()) * cellG;
                    float dv = Vector2Distance({x, z}, {viewC.x, viewC.z});

                    if (dv > reach) continue;

                    // thick around you, thinning out toward the fog

                    float keep = 0.75f * grassSample(grassDense, x, z) * Lerp(1.0f, 0.2f, Clamp((dv - 5.0f) / (reach - 5.0f), 0.0f, 1.0f));

                    if (keepRoll >= keep) continue;

                    Vector3 to = {x - camPos.x, -camPos.y, z - camPos.z};
                    float dc = Vector3Length(to);

                    // off screen

                    if (dc > 2.5f && Vector3DotProduct(to, camFwd) < 0.6f * dc) continue;

                    // fade the ones right in front of the lens so they don't wall off the knight

                    float vis = expf(-dc * 0.05f) * Clamp((reach - dv) / (reach * 0.35f), 0.0f, 1.0f) * Clamp((dc - 1.5f) / 3.0f, 0.0f, 1.0f);

                    if (vis < 0.02f) continue;

                    // shape: taller near the clearing edges, a random lean, then the wind on top

                    float hgt = 0.2f + 0.25f * rnd();

                    if (rnd() < grassSample(grassTall, x, z)) hgt *= 1.7f;

                    float lean = rnd() * 2 * PI;
                    float phase = rnd() * 2 * PI;
                    Vector2 off = {cosf(lean) * 0.18f * hgt, sinf(lean) * 0.18f * hgt};

                    // gusts roll across the field as a wave, plus a little flutter of its own

                    float wave = sinf(now * 1.6f + phase * 0.3f - (x * windDir.x + z * windDir.y) * 0.45f);
                    float sway = hgt * gust * (0.1f + 0.14f * wave) + hgt * 0.04f * sinf(now * 3.3f + phase);
                    off.x += windDir.x * sway;
                    off.y += windDir.y * sway;

                    for (const auto& pu : pushers) {
                        Vector2 away = {x - pu.pos.x, z - pu.pos.y};
                        float d = Vector2Length(away);

                        if (d >= pu.r || d < 0.001f) continue;

                        float k = (1.0f - d / pu.r) * hgt * 0.9f;
                        off.x += away.x / d * k;
                        off.y += away.y / d * k;
                    }

                    // bend instead of stretching: the further it leans the lower the tip sits

                    float offLen = Vector2Length(off);

                    if (offLen > hgt * 0.85f) {
                        off = Vector2Scale(off, hgt * 0.85f / offLen);
                        offLen = hgt * 0.85f;
                    }

                    float tipY = sqrtf(hgt * hgt - offLen * offLen);
                    Vector3 base = {x, 0.0f, z};
                    Vector3 mid = {x + off.x * 0.3f, tipY * 0.55f, z + off.y * 0.3f};
                    Vector3 tip = {x + off.x, tipY, z + off.y};

                    // at least a pixel wide so far blades don't flicker in and out

                    float w = fmaxf(0.022f * (0.8f + 0.4f * rnd()), pixel * dc * 1.2f) * 0.5f;
                    Vector3 flat = Vector3Normalize({-to.z, 0, to.x});
                    Vector3 side = Vector3Scale(flat, w);
                    Vector3 midSide = Vector3Scale(side, 0.6f);

                    // colour: somewhere between green and teal, dark at the root and brighter up the blade

                    float hue = rnd();
                    float cr = Lerp(0.30f, 0.18f, hue);
                    float cg = Lerp(0.66f, 0.62f, hue);
                    float cb = Lerp(0.32f, 0.58f, hue);
                    float light = Lerp(0.5f, 0.7f, daylight) + flash * 1.2f;

                    // graces, the peddler's lantern and spells warm the blades around them

                    float warm = 0;

                    for (int li = 0; li < lightCount; li++) {
                        float lx = lights[li * 4 + 0] - x;
                        float lz = lights[li * 4 + 2] - z;
                        float d2 = lx * lx + lz * lz;

                        if (d2 < 30.0f) warm += 1.0f / (1.0f + d2 * 0.7f);
                    }

                    float r0 = (cr * light + warm) * vis;
                    float g0 = (cg * light + warm * 0.7f) * vis;
                    float b0 = (cb * light + warm * 0.25f) * vis;
                    float al = 0.8f * vis;
                    const float rootK = 0.35f;
                    const float midK = 0.7f;

                    rlCheckRenderBatchLimit(15);
                    rlBegin(RL_TRIANGLES);
                    vtx(Vector3Subtract(base, side), r0 * rootK, g0 * rootK, b0 * rootK, al);
                    vtx(Vector3Add(base, side), r0 * rootK, g0 * rootK, b0 * rootK, al);
                    vtx(Vector3Add(mid, midSide), r0 * midK, g0 * midK, b0 * midK, al);
                    vtx(Vector3Subtract(base, side), r0 * rootK, g0 * rootK, b0 * rootK, al);
                    vtx(Vector3Add(mid, midSide), r0 * midK, g0 * midK, b0 * midK, al);
                    vtx(Vector3Subtract(mid, midSide), r0 * midK, g0 * midK, b0 * midK, al);
                    vtx(Vector3Subtract(mid, midSide), r0 * midK, g0 * midK, b0 * midK, al);
                    vtx(Vector3Add(mid, midSide), r0 * midK, g0 * midK, b0 * midK, al);
                    vtx(tip, r0, g0, b0, al);

                    // dot tip: a small pale square, colour over a low alpha so it adds a little light

                    if (rnd() < 0.8f) {
                        float ds = fmaxf(0.02f, pixel * dc * 1.6f) * 0.5f;
                        Vector3 sx = Vector3Scale(flat, ds);
                        Vector3 sy = {0, ds, 0};
                        float tr = (cr + 0.4f) * light * vis + warm * vis;
                        float tg = (cg + 0.3f) * light * vis + warm * 0.7f * vis;
                        float tb = (cb + 0.3f) * light * vis + warm * 0.25f * vis;
                        float ta = 0.35f * vis;
                        Vector3 c0 = Vector3Subtract(Vector3Subtract(tip, sx), sy);
                        Vector3 c1 = Vector3Subtract(Vector3Add(tip, sx), sy);
                        Vector3 c2 = Vector3Add(Vector3Add(tip, sx), sy);
                        Vector3 c3 = Vector3Add(Vector3Subtract(tip, sx), sy);
                        vtx(c0, tr, tg, tb, ta);
                        vtx(c1, tr, tg, tb, ta);
                        vtx(c2, tr, tg, tb, ta);
                        vtx(c0, tr, tg, tb, ta);
                        vtx(c2, tr, tg, tb, ta);
                        vtx(c3, tr, tg, tb, ta);
                    }

                    rlEnd();
                }
            }

            EndBlendMode();
            rlEnableBackfaceCulling();
            EndMode3D();
            rlEnableDepthMask();
            EndTextureMode();
        }

        // the knight alone in front of a dark backdrop, lit from above so it reads at small sizes

        auto renderKnight = [&](RenderTexture2D target, Camera3D pc, float keyLight) {
            float pcPos[3] = {pc.position.x, pc.position.y, pc.position.z};
            float armor = 0.9f;
            SetShaderValue(lit, viewPosLoc, pcPos, SHADER_UNIFORM_VEC3);
            SetShaderValue(lit, specLoc, &armor, SHADER_UNIFORM_FLOAT);
            SetShaderValue(lit, flashLoc, &keyLight, SHADER_UNIFORM_FLOAT);

            BeginTextureMode(target);
            ClearBackground({22, 26, 34, 255});
            BeginMode3D(pc);
            DrawModelEx(player.model, kPos, kAxis, kAngle, {1, 1, 1}, player.tint);
            EndMode3D();
            EndTextureMode();

            SetShaderValue(lit, specLoc, &noFlash, SHADER_UNIFORM_FLOAT);
            SetShaderValue(lit, flashLoc, &flash, SHADER_UNIFORM_FLOAT);
        };

        if (screen != TITLE) {
            // headshot for the player plate: close on the helm, three-quarter view

            Vector3 fwd = Vector3RotateByQuaternion({0, 0, 1}, kRot);
            Vector3 right = Vector3RotateByQuaternion({1, 0, 0}, kRot);
            Vector3 neck = {0, 1.08f, 0};

            if ((int)player.out.global.size() > spineBone) neck = player.out.global[spineBone].translation;

            Vector3 head = Vector3Add(kPos, Vector3RotateByQuaternion(Vector3Add(neck, {0, 0.54f, 0}), kRot));
            Camera3D pc = {};
            pc.position = Vector3Add(head, Vector3Add(Vector3Scale(fwd, 0.8f), Vector3Add(Vector3Scale(right, -0.3f), {0, 0.05f, 0})));
            pc.target = Vector3Add(head, {0, -0.08f, 0});
            pc.up = {0, 1, 0};
            pc.fovy = 26.0f;
            pc.projection = CAMERA_PERSPECTIVE;
            renderKnight(portrait, pc, 0.45f);
        }

        if (screen == INVENTORY) {
            // full body on a slow turntable (the camera circles, the knight stays put)

            Vector3 dir = forwardOf(player.facing + invSpin * RAD2DEG - 25.0f);
            Camera3D vc = {};
            vc.position = Vector3Add(player.pos, Vector3Add(Vector3Scale(dir, 4.6f), {0, 1.25f, 0}));
            vc.target = Vector3Add(player.pos, {0, 0.95f, 0});
            vc.up = {0, 1, 0};
            vc.fovy = 30.0f;
            vc.projection = CAMERA_PERSPECTIVE;
            renderKnight(charView, vc, 0.35f);
        }

        // put a small render through the ascii shader at a spot on the character grid

        auto asciiBlit = [&](RenderTexture2D rt, int col, int row) {
            float pres[2] = {(float)rt.texture.width, (float)rt.texture.height};
            float noImpact = 0.0f;
            SetShaderValue(ascii, resLoc, pres, SHADER_UNIFORM_VEC2);
            SetShaderValue(ascii, impactLoc, &noImpact, SHADER_UNIFORM_FLOAT);
            SetShaderValue(ascii, exposureLoc, &oneExposure, SHADER_UNIFORM_FLOAT);
            SetShaderValue(ascii, useMatLoc, &noImpact, SHADER_UNIFORM_FLOAT);
            float fineOn = 1.0f;
            SetShaderValue(ascii, forceFineLoc, &fineOn, SHADER_UNIFORM_FLOAT);
            BeginShaderMode(ascii);
            SetShaderValueTexture(ascii, glyphsLoc, glyphTex);
            SetShaderValueTexture(ascii, glyphsFineLoc, glyphFineTex);
            SetShaderValueTexture(ascii, glyphLutLoc, glyphLutTex);
            DrawTextureRec(rt.texture, {0, 0, pres[0], -pres[1]}, {(float)(col * hudCell), (float)(row * hudCell)}, WHITE);
            EndShaderMode();
            SetShaderValue(ascii, resLoc, res, SHADER_UNIFORM_VEC2);
            SetShaderValue(ascii, forceFineLoc, &noImpact, SHADER_UNIFORM_FLOAT);
        };

        // pass 2: draw that texture to the screen through the ascii shader

        BeginDrawing();
        ClearBackground(BLACK);

        float impactAmt = juice.impact > 0 ? 1.0f : 0.0f;
        SetShaderValue(ascii, impactLoc, &impactAmt, SHADER_UNIFORM_FLOAT);

        // daytime greys are dim in the scene, so lift them before they turn into empty space

        float exposure = 1.0f + 0.9f * daylight;
        SetShaderValue(ascii, exposureLoc, &exposure, SHADER_UNIFORM_FLOAT);

        float matOn = 1.0f;
        float fineOff = 0.0f;
        SetShaderValue(ascii, useMatLoc, &matOn, SHADER_UNIFORM_FLOAT);
        SetShaderValue(ascii, forceFineLoc, &fineOff, SHADER_UNIFORM_FLOAT);

        BeginShaderMode(ascii);
        SetShaderValueTexture(ascii, glyphsLoc, glyphTex);
        SetShaderValueTexture(ascii, glyphsFineLoc, glyphFineTex);
        SetShaderValueTexture(ascii, matTexLoc, matTex);
        SetShaderValueTexture(ascii, glyphLutLoc, glyphLutTex);
        DrawTextureRec(scene.texture, {0, 0, (float)screenW, -(float)screenH}, {0, 0}, WHITE);
        EndShaderMode();

        // line grass over the glyphs, smooth (premultiplied, so the pale tips add a little light), with the glow on top of it

        if (lineGrass) {
            BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
            DrawTextureRec(grassRT.texture, {0, 0, (float)screenW, -(float)screenH}, {0, 0}, WHITE);
            EndBlendMode();
        }

        // glow and haze over the glyphs, unquantized: bright things bloom, and a faint wash of colour fills the dark

        BeginBlendMode(BLEND_ADDITIVE);
        DrawTexturePro(glowA.texture, {0, 0, (float)glowW, -(float)glowH}, {0, 0, (float)screenW, (float)screenH}, {0, 0}, 0, {255, 255, 255, 235});
        DrawTexturePro(hazeA.texture, {0, 0, (float)glowW, -(float)glowH}, {0, 0, (float)screenW, (float)screenH}, {0, 0}, 0, {255, 255, 255, 80});
        EndBlendMode();

        // crisp overlay: rain streaks, sparks, fireflies

        {
            BeginMode3D(cam);

            Color rainCol = {150, 170, 200, 150};
            size_t rainShown = (size_t)(rain.size() * rainAmount);

            for (size_t ri = 0; ri < rainShown; ri++) {
                const Drop& d = rain[ri];
                Vector3 tail = {d.pos.x - wind.x * 0.05f, d.pos.y + 0.7f, d.pos.z - wind.z * 0.05f};
                DrawLine3D(d.pos, tail, rainCol);
            }

            for (const auto& sp : sparks) {
                unsigned char b = (unsigned char)(255 * Clamp(sp.life / 0.3f, 0.0f, 1.0f));
                DrawLine3D(sp.pos, Vector3Subtract(sp.pos, Vector3Scale(sp.vel, 0.04f)), {255, (unsigned char)(200 * b / 255 + 55), (unsigned char)(120 * b / 255), 255});
            }

            EndMode3D();

            float dusk = 1.0f - daylight;
            Vector3 camFwd = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
            BeginBlendMode(BLEND_ADDITIVE);

            for (const auto& ff : fireflies) {
                if (Vector3DotProduct(Vector3Subtract(ff.pos, cam.position), camFwd) < 0.5f) continue;

                float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 2.3f + ff.phase);
                float a = (0.15f + 0.85f * dusk) * pulse;

                if (a < 0.05f) continue;

                Vector2 sp = GetWorldToScreen(ff.pos, cam);
                DrawCircleV(sp, 7.0f, {200, 230, 120, (unsigned char)(40 * a)});
                DrawRectangleV({sp.x - 1, sp.y - 1}, {2, 2}, {235, 250, 170, (unsigned char)(255 * a)});
            }

            EndBlendMode();
        }

        if (screen == BOSSINTRO || screen == PHASE2) {
            const int cols = screenW / hudCell;
            const int rows = screenH / hudCell;
            float t = cutTime;
            gridShade(0, 0, cols, 6, 255);
            gridShade(0, rows - 8, cols, 8, 255);

            if (screen == BOSSINTRO && t > 4.6f) {
                float a = Clamp((t - 4.6f) / 0.6f, 0.0f, 1.0f) * Clamp((7.5f - t) / 0.5f, 0.0f, 1.0f);
                bigText(cols / 2, rows - 22, "CRIMSON WARDEN", '#', fade({205, 60, 48, 255}, a), fade({70, 10, 10, 255}, a));
                const char* sub = "keeper of the drowned chapel";
                gridText(cols / 2 - (int)strlen(sub) / 2, rows - 15, sub, fade({215, 212, 198, 255}, a));
            }

            if (screen == PHASE2 && t > 0.4f && t < 3.4f) {
                float a = fminf(Clamp((t - 0.4f) / 0.4f, 0.0f, 1.0f), Clamp((3.4f - t) / 0.4f, 0.0f, 1.0f));
                const char* line = "the Warden calls up its fallen brothers";
                gridText(cols / 2 - (int)strlen(line) / 2, rows - 5, line, fade({215, 212, 198, 255}, a));
            }

            gridText(cols - 22, rows - 2, "ENTER to skip", {90, 98, 110, 255});
        } else if (screen == CUTSCENE || screen == ENDING) {
            // cinematic: letterbox bars, captions on the lower bar, black dips between shots

            const int cols = screenW / hudCell;
            const int rows = screenH / hudCell;
            float t = cutTime;
            Color bone = {215, 212, 198, 255};
            Color dim = {90, 98, 110, 255};
            gridShade(0, 0, cols, 7, 255);
            gridShade(0, rows - 9, cols, 9, 255);

            struct Caption {
                float from, to;
                const char* a;
                const char* b;
            };

            const Caption intro[] = {
                {0.8f, 6.5f, "for a hundred years the rain has fallen on this wood.", ""},
                {8.0f, 14.5f, "to the east, past the trees, a chapel lies in ruin.", ""},
                {16.0f, 22.5f, "within it the Crimson Warden keeps its vigil,", "and the rain answers to it."},
                {24.0f, 30.5f, "you are the last knight of the order that kept this wood.", ""},
                {32.0f, 38.5f, "rest at grace. grow strong.", "end the Warden, and end the rain."},
            };

            const Caption outro[] = {
                {1.0f, 6.5f, "the Warden falls.", ""},
                {7.0f, 12.5f, "and for the first time in a hundred years,", "the rain stops."},
            };

            const Caption* caps = screen == CUTSCENE ? intro : outro;
            int capCount = screen == CUTSCENE ? 5 : 2;

            // black: fully at the start, dipping between shots, fading out at the end

            float black = 0;
            float endAt = screen == CUTSCENE ? 39.0f : 13.0f;

            if (screen == CUTSCENE) {
                if (t < 7.0f) black = 1.0f;
                else if (t < 8.0f) black = 1.0f - (t - 7.0f);

                for (float at : {15.0f, 23.0f, 31.0f}) black = fmaxf(black, 1.0f - fabsf(t - at) / 0.5f);
            } else {
                black = Clamp(1.0f - t / 1.0f, 0.0f, 1.0f);
            }

            black = fmaxf(black, Clamp((t - endAt) / 1.5f, 0.0f, 1.0f));
            DrawRectangle(0, 7 * hudCell, screenW, (rows - 16) * hudCell, fade(BLACK, black));

            for (int i = 0; i < capCount; i++) {
                const Caption& c = caps[i];

                if (t < c.from || t > c.to) continue;

                float a = fminf(Clamp((t - c.from) / 0.6f, 0.0f, 1.0f), Clamp((c.to - t) / 0.6f, 0.0f, 1.0f));
                bool onBlack = black > 0.9f;
                int r = onBlack ? rows / 2 - 1 : rows - 6;
                gridText(cols / 2 - (int)strlen(c.a) / 2, r, c.a, fade(bone, a));

                if (c.b[0]) gridText(cols / 2 - (int)strlen(c.b) / 2, r + 2, c.b, fade(bone, a));
            }

            // title card at the very end

            float cardFrom = screen == CUTSCENE ? 40.5f : 13.5f;

            if (t > cardFrom) {
                float a = Clamp((t - cardFrom) / 0.8f, 0.0f, 1.0f);
                const char* card = screen == CUTSCENE ? "CRIMSON WOOD" : "THE RAIN STOPS";
                bigText(cols / 2, rows / 2 - 4, card, '#', fade({205, 60, 48, 255}, a), fade({70, 10, 10, 255}, a));
            }

            gridText(cols - 22, rows - 2, "ENTER to skip", dim);
        } else if (screen == TITLE) {
            // title screen, drawn on the same character grid

            const int cols = screenW / hudCell;
            const int rows = screenH / hudCell;
            Color bone = {215, 212, 198, 255};
            Color dim = {90, 98, 110, 255};
            Color blood = {205, 60, 48, 255};
            float in = Clamp(titleAge / 1.5f, 0.0f, 1.0f);

            gridShade(0, 0, cols, rows, 70);
            bigText(cols / 2, 9, "CRIMSON WOOD", '#', fade(blood, in), fade({70, 12, 10, 255}, in));

            const char* sub = "a knight's vigil in the rain";
            gridText(cols / 2 - (int)strlen(sub) / 2, 17, sub, fade(dim, in));

            if (showControls) {
                const char* lines[] = {"WASD        move", "SHIFT       run", "SPACE/click attack, press again to combo",
                                       "F/right     hold to block, raise just in time to parry", "Q           dodge roll",
                                       "X           ash of war (depends on the weapon)", "C / V       cast incantation / switch it",
                                       "Z / middle  lock on, mouse wheel to switch", "R or 3      drink a flask",
                                       "E           rest at grace, open, tame/mount/dismount", "G           whistle for your horse",
                                       "on horse    SPACE swing, F jump (twice to double)", "I/TAB       inventory", "M           map and fast travel", "ESC         back to this menu", "",
                                       "press any key"};
                int n = 17;
                int w = 60;
                int c = cols / 2 - w / 2;
                int r = menuTop - 8;
                gridBox(c, r, w, n + 4, dim);
                gridText(c + 2, r + 1, "CONTROLS", bone);

                for (int i = 0; i < n; i++) gridText(c + 3, r + 3 + i, lines[i], i == n - 1 ? dim : bone);
            } else {
                Color gold = {240, 220, 150, 255};

                for (int i = 0; i < menuCount; i++) {
                    bool sel = i == menuSel;
                    const char* label = TextFormat(sel ? "> %s <" : "%s", menuItems[i]);
                    int len = (int)strlen(label);
                    int c = cols / 2 - len / 2;
                    int r = menuTop + i * 2;
                    bool blink = fmodf(titleAge, 1.0f) < 0.6f;

                    gridText(c, r, label, sel ? (blink ? Color{255, 240, 200, 255} : gold) : fade(bone, in));
                }

                const char* foot = "W/S or mouse to choose   ENTER to select";
                gridText(cols / 2 - (int)strlen(foot) / 2, rows - 3, foot, fade(bone, in));
            }
        } else {
            // hud, drawn as text on the character grid

            const int cols = screenW / hudCell;
            const int rows = screenH / hudCell;
            Color bone = {215, 212, 198, 255};
            Color dim = {90, 98, 110, 255};
            Color blood = {205, 60, 48, 255};
            Color moss = {178, 190, 96, 255};
            Color gold = {240, 220, 150, 255};
            Color flaskCol = {225, 70, 55, 255};
            Color emberCol = {250, 160, 60, 255};
            bool inv = screen == INVENTORY;
            bool atGrace = screen == GRACE || screen == SHOP || screen == MAP;

            // the inventory and the grace menu dim the world behind them

            if (inv) gridShade(0, 0, cols, rows, 150);
            if (atGrace) gridShade(0, 0, cols, rows, 120);

            // enemy health in brackets over hurt enemies' heads, snapped to the grid

            int alive = 0;

            for (auto& e : enemies) {
                if (e.action == DEAD || e.hidden) continue;

                alive++;

                bool locked = &e == lockOn;
                bool statused = e.bleed > 0 || e.poison > 0 || e.poisonTime > 0;

                if (inv || atGrace || Vector3Distance(e.pos, player.pos) > 20.0f) continue;
                if (!locked && !statused && (e.kind >= 3 || e.hp >= e.maxHp)) continue;

                Vector2 s = GetWorldToScreen(Vector3Add(e.pos, {0, 2.4f * e.scale, 0}), cam);
                int c = (int)(s.x / hudCell) - 4;
                int r = (int)(s.y / hudCell);

                if (r < 1 || r >= rows - 3 || c < 0 || c >= cols - 9) continue;

                if (e.kind < 3 && (e.hp < e.maxHp || locked)) {
                    gridShade(c, r, 9, 1, 140);
                    gridBar(c, r, 7, e.hp / e.maxHp, '#', blood, dim);
                }

                // buildup under the health: red for bleed, green for poison (solid while it's taking hold)

                int sr = r + 1;

                if (e.bleed > 0) {
                    gridShade(c, sr, 9, 1, 140);
                    gridBar(c, sr, 7, e.bleed / 100.0f, '~', {230, 60, 50, 255}, dim);
                    sr++;
                }

                if (e.poisonTime > 0) {
                    gridShade(c, sr, 9, 1, 140);
                    gridText(c + 1, sr, "POISON", {140, 200, 80, 255});
                } else if (e.poison > 0) {
                    gridShade(c, sr, 9, 1, 140);
                    gridBar(c, sr, 7, e.poison / 100.0f, '~', {140, 200, 80, 255}, dim);
                }
            }

            // lock-on reticle around the target's chest

            if (lockOn && !inv && !atGrace && lockOn->action != DEAD) {
                Vector2 s = GetWorldToScreen(Vector3Add(lockOn->pos, {0, 1.25f * lockOn->scale, 0}), cam);
                int c = (int)(s.x / hudCell);
                int r = (int)(s.y / hudCell);
                bool pulse = fmodf((float)GetTime(), 0.8f) < 0.5f;
                Color rc = pulse ? Color{255, 120, 90, 255} : Color{240, 220, 150, 255};
                gridChar(c - 2, r, '>', rc);
                gridChar(c + 2, r, '<', rc);
                gridChar(c, r, 'o', rc);
            }

            // player plate: live headshot on the left, name and bars on the right

            gridBox(1, 1, 48, 12, dim);
            asciiBlit(portrait, 2, 2);

            for (int y = 2; y < 12; y++) gridChar(12, y, '|', dim);

            gridText(14, 2, "THE WANDERER", bone);
            gridText(14, 3, "knight of a fallen order", dim);
            gridText(14, 5, "HP", bone);
            gridBar(18, 5, 24, player.hp / player.maxHp, '#', bone, dim);
            gridText(44, 5, TextFormat("%d", (int)ceilf(fmaxf(player.hp, 0.0f))), bone);
            gridText(14, 6, "ST", moss);
            gridBar(18, 6, 24, player.stamina / player.maxStamina, '=', moss, dim);
            gridText(14, 7, "FP", {110, 150, 230, 255});
            gridBar(18, 7, 24, player.fp / player.maxFp, '=', {110, 150, 230, 255}, dim);

            // time of day in the corner of the plate

            {
                float dn = fmodf(worldTime / dayLength, 1.0f);
                const char* tod = dn < 0.06f || dn > 0.94f ? "DAWN" : (dn < 0.44f ? "DAY" : (dn < 0.56f ? "DUSK" : "NIGHT"));
                bool dark = dn >= 0.5f;
                gridText(46 - (int)strlen(tod), 2, tod, dark ? Color{120, 140, 200, 255} : Color{230, 200, 130, 255});
            }

            if (healLeft > 0) gridText(16, 5, "+", {150, 230, 140, 255});

            // foes remaining (x alive, . fallen), flasks (o) and embers

            gridText(14, 8, TextFormat("FOES %d", alive), blood);
            gridText(24, 8, TextFormat("LV %d", runeLevel()), bone);

            // what's in hand and what's readied

            gridText(14, 9, weaponLevel > 0 ? TextFormat("%s+%d", weapons[curWeapon].shortName, weaponLevel) : weapons[curWeapon].shortName, {225, 225, 235, 255});
            gridText(30, 9, spells[curSpell].name, {230, 110, 90, 255});

            // bleed and poison building up on you, under the plate

            {
                int sr = 13;

                if (player.bleed > 0) {
                    gridShade(1, sr, 40, 1, 150);
                    gridText(2, sr, "BLEED", {230, 60, 50, 255});
                    gridBar(9, sr, 30, player.bleed / 100.0f, '~', {230, 60, 50, 255}, dim);
                    sr++;
                }

                if (player.poisonTime > 0) {
                    gridShade(1, sr, 40, 1, 150);
                    gridText(2, sr, "POISONED", {140, 200, 80, 255});
                    gridText(12, sr, TextFormat("%ds   rest to cure it", (int)ceilf(player.poisonTime)), dim);
                    sr++;
                } else if (player.poison > 0) {
                    gridShade(1, sr, 40, 1, 150);
                    gridText(2, sr, "POISON", {140, 200, 80, 255});
                    gridBar(9, sr, 30, player.poison / 100.0f, '~', {140, 200, 80, 255}, dim);
                    sr++;
                }

                // sir aldric's health while he fights with you

                if (!aldric.hidden && !inv && !atGrace) {
                    gridShade(1, sr + 1, 40, 2, 150);
                    gridText(2, sr + 1, "SIR ALDRIC", {230, 200, 130, 255});
                    gridBar(2, sr + 2, 36, fmaxf(aldric.hp, 0.0f) / aldric.maxHp, '#', {230, 200, 130, 255}, dim);
                }
            }

            gridText(14, 10, "FLASK", flaskCol);

            for (int i = 0; i < maxFlasks; i++) gridChar(20 + i * 2, 10, i < flasks ? 'o' : '.', i < flasks ? flaskCol : dim);

            gridText(32, 10, TextFormat("EMBERS %d", embers), emberCol);

            if (riding >= 0) {
                Color tan = {205, 165, 110, 255};
                gridText(14, 11, horses[riding].name, tan);
                gridBar(24, 11, 18, horses[riding].stamina / 100.0f, '=', tan, dim);
            }

            // compass along the top: north is up the screen; the chapel, graces you've found, and your horse

            if (!inv && !atGrace) {
                const int cw = 61;
                int cc = 86;
                int cr = 2;
                gridShade(cc - cw / 2 - 2, cr - 1, cw + 4, 4, 140);

                for (int i = -cw / 2; i <= cw / 2; i++) gridChar(cc + i, cr, i % 5 == 0 ? '|' : '.', {70, 76, 88, 255});

                // bearing: 0 straight up the screen (-z), positive to the right (+x)

                auto mark = [&](Vector3 at, char glyph, Color c) {
                    float b = atan2f(at.x - player.pos.x, -(at.z - player.pos.z)) * RAD2DEG;
                    int col = (int)roundf(b / 90.0f * (cw / 2));

                    if (col < -cw / 2) gridChar(cc - cw / 2 - 1, cr, '<', c);
                    else if (col > cw / 2) gridChar(cc + cw / 2 + 1, cr, '>', c);
                    else gridChar(cc + col, cr, glyph, c);
                };

                gridChar(cc, cr - 1, 'N', bone);
                gridChar(cc - cw / 2, cr - 1, 'W', dim);
                gridChar(cc + cw / 2, cr - 1, 'E', dim);

                for (const auto& g : graces) {
                    if (g.found) mark(g.pos, '^', {230, 200, 130, 255});
                }

                for (int i = 0; i < horseCount; i++) {
                    if (horses[i].tamed && i != riding) mark(horses[i].pos, 'h', {205, 165, 110, 255});
                }

                if (stainActive) mark(stainPos, '*', blood);

                if (hasLocket) mark(aldricSpots[0], 'k', {230, 200, 130, 255});

                // the goal: the chapel until the warden falls

                const char* goal = bossDead ? "the rain has stopped. wander as you like" : "defeat the Crimson Warden in the ruined chapel";

                if (!bossDead) {
                    mark(chapelPos, '!', blood);
                    float d = Vector2Distance({player.pos.x, player.pos.z}, {chapelPos.x, chapelPos.z});
                    goal = TextFormat("defeat the Crimson Warden in the ruined chapel   %dm", (int)d);
                }

                gridText(cc - (int)strlen(goal) / 2, cr + 1, goal, bossDead ? Color{230, 200, 130, 255} : Color{200, 120, 105, 255});
            }

            // over the horses: who they are, how spooked, and what E will do

            for (int i = 0; i < horseCount && !inv && !atGrace; i++) {
                Horse& h = horses[i];

                if (i == riding || i == taming || i == steedIdx) continue;

                float d = Vector3Distance(h.pos, player.pos);

                if (d > 25.0f) continue;

                Vector2 sp = GetWorldToScreen(Vector3Add(h.pos, {0, 2.75f * horseScale, 0}), cam);
                int c = (int)(sp.x / hudCell);
                int r = (int)(sp.y / hudCell);

                if (r < 2 || r >= rows - 10 || c < 12 || c >= cols - 12) continue;

                const char* label = nullptr;
                Color lc = dim;

                if (h.state == H_FLEE) {
                    label = "!";
                    lc = blood;
                } else if (!h.tamed && h.fear > 35.0f) {
                    label = "?";
                    lc = gold;
                } else if (h.tamed && d < 14.0f) {
                    label = h.name;
                    lc = {205, 165, 110, 255};
                }

                bool near = riding < 0 && taming < 0 && player.action == NONE && h.state != H_FLEE &&
                            Vector3Distance(player.pos, closestOnHorse(h, player.pos)) < 1.6f;

                if (near) {
                    label = h.tamed ? TextFormat("[E] ride %s", h.name) : "[E] try to tame it";
                    lc = gold;
                }

                if (!label) continue;

                int len = (int)strlen(label);
                gridShade(c - len / 2 - 1, r, len + 2, 1, 150);
                gridText(c - len / 2, r, label, lc);
            }

            // prompts and labels floating over things in the world

            auto worldLabel = [&](Vector3 at, const char* label, Color lc) {
                Vector2 sp = GetWorldToScreen(at, cam);
                int c = (int)(sp.x / hudCell);
                int r = (int)(sp.y / hudCell);
                int len = (int)strlen(label);

                if (r < 2 || r >= rows - 10 || c - len / 2 < 1 || c + len / 2 >= cols - 1) return;

                gridShade(c - len / 2 - 1, r, len + 2, 1, 150);
                gridText(c - len / 2, r, label, lc);
            };

            bool onFoot = riding < 0 && taming < 0 && player.action == NONE && !inv && !atGrace && screen != DIALOG;

            for (const auto& g : graces) {
                float d = Vector2Distance({player.pos.x, player.pos.z}, {g.pos.x, g.pos.z});

                if (onFoot && g.found && d < 2.2f) worldLabel(Vector3Add(g.pos, {0, 2.2f, 0}), "[E] rest at grace", gold);
                else if (g.found && d < 9.0f && !inv && !atGrace) worldLabel(Vector3Add(g.pos, {0, 2.2f, 0}), g.name, {230, 200, 130, 255});
            }

            // villagers: their name when you're near, what they said when you asked

            for (const auto& v : villagers) {
                float d = Vector3Distance(player.pos, v.pos);
                Vector3 over = Vector3Add(v.pos, {0, 2.1f, 0});

                if (v.talkT > 0 && d < 12.0f) worldLabel(over, v.lines[v.line], {225, 215, 195, 255});
                else if (onFoot && d < 2.3f) worldLabel(over, TextFormat("[E] talk to %s", v.name), gold);
                else if (d < 8.0f && !inv && !atGrace) worldLabel(over, v.name, {190, 175, 150, 255});
            }

            if (onFoot && Vector3Distance(player.pos, peddlerPos) < 2.3f) worldLabel(Vector3Add(peddlerPos, {0, 1.6f, 0}), "[E] trade with the peddler", gold);
            else if (Vector3Distance(player.pos, peddlerPos) < 8.0f && !inv && !atGrace) worldLabel(Vector3Add(peddlerPos, {0, 1.6f, 0}), "the ashen peddler", {205, 165, 110, 255});

            if (onFoot && !chestOpen && Vector3Distance(player.pos, chestPos) < 1.9f) worldLabel(Vector3Add(chestPos, {0, 1.4f, 0}), "[E] open the chest", gold);

            if (aldricSitting) {
                float d = Vector3Distance(player.pos, aldricSeat);

                if (onFoot && d < 2.3f) worldLabel(Vector3Add(aldricSeat, {0, 1.6f, 0}), "[E] talk to the knight", gold);
                else if (d < 8.0f && !inv && !atGrace) worldLabel(Vector3Add(aldricSeat, {0, 1.6f, 0}), questStage == 0 ? "a wounded knight" : "Sir Aldric", {230, 200, 130, 255});
            }

            if (questStage == 2 && !bossDead && !aldricSummoned && onFoot && Vector3Distance(player.pos, signPos) < 1.8f) {
                worldLabel(Vector3Add(signPos, {0, 1.2f, 0}), "[E] summon Sir Aldric", gold);
            }

            if (!bossDead && !inv && !atGrace && Vector3Distance(player.pos, gateOutside) < 2.6f) {
                worldLabel(Vector3Add(gateCenter, {0, 3.0f, 0}), onFoot ? "[E] pass through the fog" : "climb down to enter", gold);
            }

            // boss bars along the bottom: the warden once it has noticed you, the rider while it hunts

            int bossRow = rows - 13;

            for (auto* bf : {&enemies[bossIdx], &enemies[riderIdx]}) {
                Fighter& b = *bf;

                if (b.hidden || b.action == DEAD || inv || atGrace) continue;
                if (b.kind == 3 && !b.aggro) continue;
                if (b.kind == 4 && Vector3Distance(b.pos, player.pos) > 45.0f) continue;

                int w = 90;
                int c = cols / 2 - w / 2;
                gridShade(c - 1, bossRow - 1, w + 4, 2, 150);
                gridText(c, bossRow - 1, b.name, bone);
                gridBar(c, bossRow, w, b.hp / b.maxHp, '#', blood, dim);
                bossRow -= 3;
            }

            // mouse over a slot selects it, a click on a flask drinks it

            Vector2 mouse = GetMousePosition();
            int mc = (int)(mouse.x / hudCell);
            int mr = (int)(mouse.y / hudCell);
            bool mouseMoved = Vector2Length(GetMouseDelta()) > 0;

            auto hover = [&](int section, int index, int col, int row) {
                if (!inv || mc < col || mc >= col + 7 || mr < row || mr >= row + 5) return;


                if (mouseMoved || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    invSection = section;
                    invIndex = index;
                }

                int item = section == 0 ? bagItem(index) : section == 1 ? equipItem(index) : hotItem(index);

                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && item >= 0 && (section == 0 || item == IT_FLASK)) useItem(item);
            };

            // hotbar along the bottom, keys 1-6 written into the top edge

            int hotCol = cols / 2 - 24;
            int hotRow = rows - 8;

            for (int i = 0; i < 6 && taming < 0; i++) {
                int c = hotCol + i * 8;
                hover(2, i, c, hotRow);
                int item = hotItem(i);

                if (item == IT_FLASK && flasks == 0) item = -1;

                drawSlot(c, hotRow, item, item == IT_FLASK ? flasks : 1, inv && invSection == 2 && invIndex == i, false, nullptr);
                gridChar(c + 1, hotRow, '1' + i, inv ? gold : dim);
            }

            if (inv) {
                gridText(cols / 2 - 2, hotRow - 1, "HOTBAR", dim);

                // big title, top right

                bigText(99, 3, "INVENTORY", '#', gold, {80, 60, 30, 255});

                auto centered = [&](int centerCol, int row, const char* text, Color c) {
                    gridText(centerCol - (int)strlen(text) / 2, row, text, c);
                };

                // equipment: armor on the left, weapons and trinkets on the right, numbers between

                gridBox(1, 14, 42, 49, dim);
                gridText(3, 15, "EQUIPMENT", gold);

                for (int i = 0; i < 8; i++) {
                    int c = i < 4 ? 3 : 34;
                    int r = 17 + (i % 4) * 6;
                    hover(1, i, c, r);
                    drawSlot(c, r, equipItem(i), 1, invSection == 1 && invIndex == i, equipItem(i) >= 0, nullptr);
                    gridText(c + 1, r, equipLabels[i], equipItem(i) >= 0 ? Color{120, 150, 110, 255} : Color{70, 76, 88, 255});
                }

                centered(22, 18, "LEVEL", dim);
                centered(22, 19, TextFormat("%d", runeLevel()), gold);
                centered(22, 21, "VIG  END  STR  MND", dim);
                centered(22, 22, TextFormat("%2d   %2d   %2d   %2d", vigor, endurance, strength, mind), bone);
                centered(22, 24, "DAMAGE", dim);
                centered(22, 25, TextFormat("%d / %d / %d", (int)(pAttacks[0].damage * player.damageScale), (int)(pAttacks[1].damage * player.damageScale),
                                            (int)(pAttacks[2].damage * player.damageScale)), bone);
                centered(22, 27, "HP  ST  FP", dim);
                centered(22, 28, TextFormat("%d %d %d", (int)player.maxHp, (int)player.maxStamina, (int)player.maxFp), bone);
                centered(22, 30, "FLASKS", dim);
                centered(22, 31, TextFormat("%d / %d", flasks, maxFlasks), flaskCol);
                centered(22, 33, "FOES ABOUT", dim);
                centered(22, 34, TextFormat("%d", alive), blood);
                centered(22, 36, "EMBERS", dim);
                centered(22, 37, TextFormat("%d", embers), emberCol);

                // how to fight, under the slots

                for (int x = 2; x < 42; x++) gridChar(x, 42, '-', {55, 60, 70, 255});

                gridText(3, 44, "TECHNIQUES", gold);
                gridText(3, 46, "combo      chop > sweep > thrust", bone);
                gridText(3, 47, "block      hold F or right click", bone);
                gridText(3, 48, "parry      raise it as a blow lands", bone);
                gridText(3, 49, "dodge      Q, untouchable mid roll", bone);
                gridText(3, 50, "drink      R or 3", bone);
                gridText(3, 51, "tame       creep close, E, keep balance", bone);
                gridText(3, 52, "skill      X ash of war   C cast  V swap", bone);
                gridText(3, 53, "lock on    Z or middle click, wheel", bone);
                gridText(3, 55, "ABOUT", gold);
                gridText(3, 56, "last of an order that kept the wood.", dim);
                gridText(3, 57, "the rain has not stopped in years,", dim);
                gridText(3, 58, "and the wood has not stopped", dim);
                gridText(3, 59, "sending its dead.", dim);

                // the knight in the middle, turning slowly; drag or Q/E to spin it

                gridBox(44, 13, 40, 50, dim);
                asciiBlit(charView, 45, 14);
                centered(64, 13, " THE WANDERER ", bone);
                centered(64, 62, " drag or Q/E to turn ", dim);

                bool overView = mc >= 45 && mc < 83 && mr >= 14 && mr < 62;

                if (overView && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) invSpin += GetMouseDelta().x * 0.01f;

                // bag grid, with the ember count in the corner

                gridBox(85, 14, 43, 30, dim);
                gridText(87, 15, "BAG", gold);

                for (int i = 0; i < bagCols * bagRows; i++) {
                    int c = 87 + (i % bagCols) * 8;
                    int r = 17 + (i / bagCols) * 6;
                    hover(0, i, c, r);
                    drawSlot(c, r, bagItem(i), bagCount(i), invSection == 0 && invIndex == i, false, nullptr);
                }

                const char* coin = TextFormat("%d", embers);
                gridText(125 - (int)strlen(coin), 41, coin, emberCol);
                gridText(125 - (int)strlen(coin) - 11, 41, "<*> EMBERS", emberCol);

                // tooltip for whatever is selected

                int item = invSection == 0 ? bagItem(invIndex) : invSection == 1 ? equipItem(invIndex) : hotItem(invIndex);

                if (item == IT_FLASK && flasks == 0) item = -1;

                gridBox(85, 45, 43, 18, dim);

                if (item < 0) {
                    const char* what = invSection == 1 ? TextFormat("No %s", equipLabels[invIndex]) : "Empty slot";
                    gridText(87, 46, what, dim);
                    gridText(87, 49, "nothing here yet", {70, 76, 88, 255});
                } else {
                    const ItemInfo& it = itemInfo[item];
                    int asWeapon = weaponOf(item);
                    int asSpell = spellOf(item);
                    const char* shown = (asWeapon >= 0 && weaponLevel > 0) ? TextFormat("%s +%d", it.name, weaponLevel) : it.name;
                    const char* line1 = it.line1;
                    const char* line2 = it.line2;
                    const char* desc = it.desc;

                    // the ash slot follows whatever weapon is in hand

                    if (item == IT_ASH) {
                        const char* ashLines[weaponCount][3] = {
                            {"X: whirl, cut all around", "costs 18 focus", "a dance the order never taught"},
                            {"X: slam, the ground splits in a ring", "costs 24 focus, breaks poise", "the earth remembers the blow"},
                            {"X: dash through a line of foes", "costs 14 focus, heavy poison", "the pilgrims' last prayer"},
                            {"X: three cuts, deep bleeding", "costs 16 focus", "quick hands, red work"},
                        };

                        shown = weapons[curWeapon].ash;
                        line1 = ashLines[curWeapon][0];
                        line2 = ashLines[curWeapon][1];
                        desc = ashLines[curWeapon][2];
                    }

                    gridText(87, 46, shown, it.color);
                    gridText(126 - (int)strlen(it.type), 46, it.type, dim);

                    for (int x = 86; x < 127; x++) gridChar(x, 47, '-', {55, 60, 70, 255});

                    for (int y = 0; y < 3; y++) gridText(87, 49 + y, it.icon[y], it.color);

                    gridText(94, 49, line1, bone);
                    gridText(94, 50, line2, bone);
                    gridText(87, 54, TextFormat("\"%s\"", desc), dim);

                    // what you can do with it

                    const char* note = "equipped";
                    Color noteCol = Color{120, 150, 110, 255};

                    if (asWeapon >= 0 && asWeapon != curWeapon) {
                        note = "ENTER or click to wield";
                        noteCol = gold;
                    } else if (asSpell >= 0) {
                        note = asSpell == curSpell ? "readied, C to cast" : "ENTER or click to ready";
                        noteCol = asSpell == curSpell ? Color{120, 150, 110, 255} : gold;
                    } else if (item == IT_LOCKET) {
                        note = "take it back to Sir Aldric";
                        noteCol = gold;
                    } else if (item == IT_STONE) {
                        note = "use at a site of grace";
                        noteCol = dim;
                    }

                    if (item == IT_FLASK) {
                        note = healLeft > 0 ? "drinking..." : player.hp >= player.maxHp ? "already at full health" : "ENTER or click to drink";
                        noteCol = gold;
                        gridText(87, 57, TextFormat("carrying %d / %d", flasks, maxFlasks), bone);
                    } else if (item == IT_EMBER) {
                        note = "nothing sells them, yet";
                        noteCol = dim;
                        gridText(87, 57, TextFormat("carrying %d", embers), bone);
                    }

                    gridText(87, 60, note, noteCol);
                }
            }

            // the map: north is up, one character is about 3m; only what you've seen shows

            if (screen == MAP) {
                gridShade(0, 0, cols, rows, 235);
                const int mc = 2;
                const int mr = 5;
                gridBox(mc - 1, mr - 1, mapN + 2, mapN + 2, dim);
                bigText(98, 1, "MAP", '#', gold, {80, 60, 30, 255});

                for (int z = 0; z < mapN; z++) {
                    for (int x = 0; x < mapN; x++) {
                        if (!explored[z][x]) continue;

                        unsigned char t = terrain[z][x];
                        unsigned int h = (unsigned)(x * 73856093u ^ z * 19349663u);
                        char ch = t == 2 ? 'A' : t == 1 ? '^' : t == 3 ? 'o' : t == 4 ? '#' : (h % 7 == 0 ? ',' : '.');
                        Color col = t == 2 ? Color{60, 120, 70, 255} : t == 1 ? Color{80, 140, 85, 255} : t == 3 ? Color{130, 130, 125, 255}
                                  : t == 4 ? Color{170, 160, 145, 255} : Color{70, 85, 60, 255};
                        gridChar(mc + x, mr + z, ch, col);
                    }
                }

                // markers, only where you've been

                auto marker = [&](Vector3 at, char glyph, Color c) {
                    int cx, cz;

                    if (mapCellOf(at, cx, cz) && explored[cz][cx]) gridChar(mc + cx, mr + cz, glyph, c);
                };

                std::vector<int> found;

                for (size_t g = 0; g < graces.size(); g++) {
                    if (graces[g].found) found.push_back((int)g);
                }

                bool blink = fmodf((float)GetTime(), 0.6f) < 0.35f;

                for (size_t g = 0; g < graces.size(); g++) {
                    if (!graces[g].found) continue;

                    bool sel = !found.empty() && found[mapSel % found.size()] == (int)g;
                    marker(graces[g].pos, sel && blink ? '@' : '*', sel ? Color{255, 240, 170, 255} : gold);
                }

                marker(peddlerPos, '$', {205, 165, 110, 255});

                for (const auto& v : villagers) marker(v.pos, 'v', {190, 175, 150, 255});

                if (!chestOpen) marker(chestPos, 'c', emberCol);
                if (!bossDead) marker(chapelPos, '!', blood);
                if (stainActive) marker(stainPos, 'x', blood);

                if (questStage >= 1) marker(aldricSpots[questStage >= 2 ? 1 : 0], 'k', {230, 200, 130, 255});

                for (int i = 0; i < horseCount; i++) {
                    if (horses[i].tamed && i != riding) marker(horses[i].pos, 'h', {205, 165, 110, 255});
                }

                marker(player.pos, '@', bone);

                // legend and fast travel

                int lc = 70;
                int lr = 9;
                gridText(lc, lr, "LEGEND", gold);
                gridText(lc, lr + 2, "@  you", bone);
                gridText(lc, lr + 3, "*  site of grace", gold);
                gridText(lc, lr + 4, "!  the crimson warden", blood);
                gridText(lc, lr + 5, "$  the ashen peddler", {205, 165, 110, 255});
                gridText(lc, lr + 6, "c  unopened chest", emberCol);
                gridText(lc, lr + 7, "h  your horse", {205, 165, 110, 255});
                gridText(lc, lr + 8, "x  your lost embers", blood);
                gridText(lc, lr + 9, "k  sir aldric", {230, 200, 130, 255});
                gridText(lc, lr + 10, "^ A  woods     # ruins", {80, 140, 85, 255});

                gridText(lc, lr + 12, "FAST TRAVEL", gold);

                for (size_t i = 0; i < found.size(); i++) {
                    bool sel = (int)i == mapSel % (int)found.size();
                    int y = lr + 14 + (int)i * 2;
                    gridShade(lc, y, 50, 1, sel ? 180 : 70);
                    gridText(lc + 1, y, sel ? ">" : " ", gold);
                    gridText(lc + 3, y, graces[found[i]].name, sel ? gold : bone);
                }

                int seen = 0;

                for (auto& row : explored) {
                    for (bool b : row) seen += b ? 1 : 0;
                }

                gridText(lc, lr + 22, TextFormat("explored  %d%%", seen * 100 / (mapN * mapN)), dim);
                gridText(lc, lr + 24, "W/S choose a grace   ENTER travel   M/ESC close", dim);
            }

            // the peddler's shop

            if (screen == SHOP) {
                int c = 8;
                int r = 18;
                int stonePrice = 10 + 4 * stonesBought;
                int seedPrice = 45 + 25 * seedsBought;
                gridBox(c, r, 72, 25, dim);
                gridText(c + 2, r + 1, "THE ASHEN PEDDLER", gold);
                gridText(c + 2, r + 2, "\"embers for steel, wanderer. nothing for free.\"", dim);

                bool daggerSold = (ownedWeapons & 8) != 0;
                const char* names[4] = {"Smithing Stone", "Golden Seed", "Bloodfang Dagger", "Leave"};
                char priceBuf[3][16];
                snprintf(priceBuf[0], 16, "%d", stonePrice);
                snprintf(priceBuf[1], 16, "%s", seedsBought >= 2 ? "sold out" : TextFormat("%d", seedPrice));
                snprintf(priceBuf[2], 16, "%s", daggerSold ? "sold out" : "60");

                for (int i = 0; i < 4; i++) {
                    bool sel = shopSel == i;
                    int y = r + 5 + i * 2;
                    gridShade(c + 2, y, 66, 1, sel ? 180 : 80);
                    gridText(c + 3, y, sel ? ">" : " ", gold);
                    gridText(c + 5, y, names[i], sel ? gold : bone);

                    if (i < 3) {
                        bool out = (i == 1 && seedsBought >= 2) || (i == 2 && daggerSold);
                        gridText(c + 30, y, priceBuf[i], out ? dim : emberCol);
                        const char* side = i == 0 ? TextFormat("you have %d", stones) : i == 1 ? TextFormat("%d left", 2 - seedsBought) : (daggerSold ? "yours" : "1 left");
                        gridText(c + 42, y, side, dim);
                    }
                }

                // what the selected thing does

                if (shopSel < 3) {
                    int it = shopSel == 0 ? IT_STONE : shopSel == 1 ? IT_FLASK : IT_DAGGER;
                    const char* l1[3] = {"reinforce your weapons at any grace", "one more flask, for good", "very quick, every cut builds bleed"};
                    const char* l2[3] = {"+1 needs 1 stone ... +5 needs 5 stones", "the price climbs with each seed", "X: bloody flurry, three deep cuts"};
                    const char* l3[3] = {"the price climbs a little each time", "", "\"it was hungry long before you\""};

                    for (int y = 0; y < 3; y++) gridText(c + 3, r + 15 + y, itemInfo[it].icon[y], itemInfo[it].color);

                    gridText(c + 11, r + 15, l1[shopSel], bone);
                    gridText(c + 11, r + 16, l2[shopSel], dim);
                    gridText(c + 11, r + 17, l3[shopSel], dim);
                }

                gridText(c + 2, r + 20, TextFormat("EMBERS  %d", embers), emberCol);
                gridText(c + 2, r + 22, "W/S choose     ENTER buy     ESC leave", dim);
            }

            // site of grace: rest happened on arrival; level up or leave

            if (screen == GRACE && restStage == 1) {
                const Grace& g = graces[graceIdx];
                int c = 6;
                int r = 18;
                gridBox(c, r, 46, 16, dim);
                gridText(c + 2, r + 1, "SITE OF GRACE", gold);
                gridText(c + 2, r + 2, g.name, {230, 200, 130, 255});
                gridText(c + 2, r + 4, "you rest. wounds close, flasks refill,", dim);
                gridText(c + 2, r + 5, "and the woods stir with foes again.", dim);

                const char* opts[3] = {"LEVEL UP", "UPGRADE WEAPONS", "LEAVE"};

                for (int i = 0; i < 3; i++) {
                    bool sel = !levelMode && !upgradeMode && graceSel == i;
                    gridShade(c + 2, r + 8 + i * 2, 20, 1, sel ? 180 : 90);
                    gridText(c + 3, r + 8 + i * 2, TextFormat(sel ? "> %s" : "  %s", opts[i]), sel ? gold : bone);
                }

                gridText(c + 2, r + 14, TextFormat("EMBERS  %d    STONES  %d", embers, stones), emberCol);

                if (upgradeMode) {
                    int lc = 56;
                    gridBox(lc, r, 64, 16, dim);
                    gridText(lc + 2, r + 1, "UPGRADE WEAPONS", gold);

                    // the icon, then what the next level costs and gives

                    for (int y = 0; y < 3; y++) gridText(lc + 3, r + 4 + y, itemInfo[IT_SWORD].icon[y], itemInfo[IT_SWORD].color);

                    gridText(lc + 11, r + 4, TextFormat("all your weapons +%d", weaponLevel), bone);

                    if (weaponLevel < maxWeapon) {
                        int need = weaponLevel + 1;
                        float now = 1.0f + weaponLevel * 0.08f;
                        float next = 1.0f + need * 0.08f;
                        gridText(lc + 11, r + 6, TextFormat("-> +%d   damage x%.2f -> x%.2f", need, now, next), bone);
                        gridText(lc + 11, r + 8, TextFormat("needs %d smithing stone%s  (you have %d)", need, need > 1 ? "s" : "", stones),
                                 stones >= need ? Color{150, 200, 140, 255} : blood);
                    } else {
                        gridText(lc + 11, r + 6, "fully reinforced", gold);
                    }

                    gridText(lc + 2, r + 12, "stones: from brutes, the rider, or the peddler", dim);
                    gridText(lc + 2, r + 14, "ENTER reinforce     ESC back", dim);
                }

                if (levelMode) {
                    int lc = 56;
                    int cost = levelCost();
                    gridBox(lc, r, 64, 22, dim);
                    gridText(lc + 2, r + 1, "LEVEL UP", gold);
                    gridText(lc + 2, r + 3, TextFormat("LEVEL %d     EMBERS %d     COST %d", runeLevel(), embers, cost), embers >= cost ? bone : blood);

                    const char* names[4] = {"VIGOR", "ENDURANCE", "STRENGTH", "MIND"};
                    int vals[4] = {vigor, endurance, strength, mind};
                    const char* what[4] = {"health %d", "stamina %d", "damage x%.2f", "focus %d"};

                    for (int i = 0; i < 4; i++) {
                        bool sel = levelSel == i;
                        int y = r + 6 + i * 3;
                        const char* eff = i == 2 ? TextFormat(what[i], player.damageScale)
                                                 : TextFormat(what[i], (int)(i == 0 ? player.maxHp : i == 1 ? player.maxStamina : player.maxFp));
                        gridShade(lc + 2, y, 60, 1, sel ? 180 : 80);
                        gridText(lc + 3, y, sel ? ">" : " ", gold);
                        gridText(lc + 5, y, names[i], sel ? gold : bone);
                        gridText(lc + 20, y, TextFormat("%d", vals[i]), bone);
                        gridText(lc + 28, y, eff, dim);
                    }

                    gridText(lc + 2, r + 19, "ENTER spend embers on the chosen stat     ESC back", dim);
                }
            }

            // taming minigame: trust meter, and the balance bar you have to keep yourself centred on

            if (taming >= 0) {
                const int w = 70;
                const int h = 13;
                int c = cols / 2 - w / 2;
                int r = rows - 4 - h;
                gridBox(c, r, w, h, dim);
                gridText(cols / 2 - 7, r, " BREAK  IT IN ", gold);

                Color tan = {205, 165, 110, 255};
                gridText(c + 3, r + 2, "TRUST", tan);
                gridBar(c + 10, r + 2, 48, trust / 100.0f, '#', tan, dim);
                gridText(c + 61, r + 2, TextFormat("%3d%%", (int)trust), tan);

                // the bar: thrown off at either end, safe in the green middle

                const int barW = 54;
                int bc = c + (w - barW) / 2;
                int br = r + 6;
                float zone = 0.4f - 0.14f * trust / 100.0f;
                bool inZone = fabsf(bal) < zone;

                for (int x = 0; x < barW; x++) {
                    float v = (x + 0.5f) / barW * 2.0f - 1.0f;
                    bool safe = fabsf(v) < zone;
                    gridChar(bc + x, br, safe ? '=' : '.', safe ? Color{120, 190, 110, 255} : dim);
                }

                gridChar(bc - 1, br, '|', blood);
                gridChar(bc + barW, br, '|', blood);
                gridText(bc - 6, br, "FALL", blood);
                gridText(bc + barW + 2, br, "FALL", blood);

                int mx = bc + (int)Clamp((bal + 1.0f) * 0.5f * barW, 0.0f, barW - 1.0f);
                gridChar(mx, br - 1, 'v', inZone ? bone : blood);
                gridChar(mx, br, '@', inZone ? bone : blood);

                // which way the horse is shoving you

                gridText(cols / 2 - 1, br + 2, push > 0 ? ">>>" : "<<<", grip > 0 ? dim : gold);

                if (grip > 0) gridText(cols / 2 - 2, br - 2, "GRIP", moss);

                gridText(c + 4, r + h - 2, "A / D  lean against it     SPACE  grip the mane     E  let go", dim);
            }

            // sir aldric talking

            if (screen == DIALOG && talkIdx < talkCount) {
                int w = 90;
                int c = cols / 2 - w / 2;
                int r = rows - 20;
                gridShade(c, r, w, 8, 230);
                gridBox(c, r, w, 8, dim);
                gridText(c + 2, r + 1, talkIdx < talkUnnamed ? "WOUNDED KNIGHT" : "SIR ALDRIC", gold);
                gridText(c + 3, r + 3, talkLines[talkIdx], bone);
                gridText(c + w - 26, r + 6, TextFormat("%d/%d   ENTER continue", talkIdx + 1, talkCount), dim);
            }

            // little pickup messages above the hotbar

            if (juice.toastTime > 0 && juice.toast) {
                Color tc = fade(bone, juice.toastTime / 0.4f);
                int len = (int)strlen(juice.toast);
                int tr = inv ? rows - 3 : (taming >= 0 ? rows - 20 : hotRow - 3);
                gridShade(cols / 2 - len / 2 - 1, tr, len + 2, 1, (unsigned char)(150 * Clamp(juice.toastTime / 0.4f, 0.0f, 1.0f)));
                gridText(cols / 2 - len / 2, tr, juice.toast, tc);
            }

            // controls along the bottom

            const char* help = "WASD move | SHIFT run | SPACE attack | F block | Q dodge | X ash | C cast | Z lock | R drink | E use | G horse | M map | P view | arrows turn";

            if (inv) help = "WASD select | ENTER use | mouse to inspect | drag or Q/E turn | I/TAB/ESC close";
            else if (riding >= 0) help = "WASD steer | SHIFT gallop | SPACE swing | F jump (twice: double jump) | R drink | E climb down | ESC menu";
            else if (atGrace) help = "W/S choose | ENTER select | ESC back";
            else if (taming >= 0) help = "A/D lean | SPACE grip | E let go";
            gridShade(1, rows - 2, (int)strlen(help) + 2, 1, 150);
            gridText(2, rows - 2, help, dim);

            if (!inv) {
                // banners in big ascii letters

                if (juice.bannerTime > 0 && juice.banner) {
                    float a = Clamp(juice.bannerTime / 0.3f, 0.0f, 1.0f);
                    bigText(cols / 2, 9, juice.banner, '#', fade(gold, a), fade({80, 60, 30, 255}, a));
                }

                if (player.action == DEAD) {
                    bigText(cols / 2, rows / 2 - 6, "YOU DIED", '@', blood, {70, 10, 10, 255});
                    const char* sub = "press R to rise at the last grace you rested at";
                    gridText(cols / 2 - (int)strlen(sub) / 2, rows / 2 + 2, sub, bone);
                } else if (alive == 0) {
                    bigText(cols / 2, rows / 2 - 6, "THE FOREST IS QUIET", '#', bone, {50, 55, 60, 255});
                }
            }

        }

        // fade up from black after a cutscene

        if (fadeIn > 0) {
            fadeIn = fmaxf(0.0f, fadeIn - realDt);
            DrawRectangle(0, 0, screenW, screenH, fade(BLACK, fadeIn / 1.5f));
        }

        EndDrawing();
    }

    UnloadModelAnimations(clips.anims, clips.count);

    // clones share the player's textures, so only their own meshes are freed

    for (auto& e : enemies) {
        for (int i = 0; i < e.model.meshCount; i++) UnloadMesh(e.model.meshes[i]);

        MemFree(e.model.meshes);
    }

    UnloadModel(player.model);

    UnloadModel(ground);

    for (int i = 0; i < 3; i++) UnloadModel(treeModels[i]);
    for (int i = 0; i < propKinds; i++) UnloadModel(propModels[i]);
    for (int i = 0; i < 2; i++) UnloadModel(itemModels[i]);
    for (int i = 0; i < CH_PARTS; i++) UnloadModel(chapelParts[i]);
    for (int i = 0; i < ST_KINDS; i++) UnloadModel(structModels[i]);
    UnloadModel(hutRoof);
    UnloadModel(cabinRoof);
    for (Model* m : {&deerModel, &deerLeg, &rabbitModel, &crowModel, &crowWing}) UnloadModel(*m);

    UnloadTexture(fogTex);
    UnloadRenderTexture(portrait);
    UnloadRenderTexture(charView);

    // grass shares the scene's depth, so detach it first or that depth would get freed twice

    rlFramebufferAttach(grassRT.id, 0, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
    rlUnloadFramebuffer(grassRT.id);
    rlUnloadTexture(grassRT.texture.id);
    UnloadRenderTexture(scene);
    UnloadRenderTexture(reflRT);

    for (RenderTexture2D* rt : {&glowA, &glowB, &hazeA, &hazeB}) UnloadRenderTexture(*rt);

    UnloadShader(downShader);
    UnloadShader(blurShader);
    UnloadTexture(glyphTex);
    UnloadTexture(glyphFineTex);
    UnloadShader(ascii);
    UnloadShader(lit);

    for (Music* m : loops) {
        if (IsMusicValid(*m)) UnloadMusicStream(*m);
    }

    if (IsMusicValid(gallopLoop)) UnloadMusicStream(gallopLoop);

    for (Music* m : tracks) {
        if (IsMusicValid(*m)) UnloadMusicStream(*m);
    }

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
