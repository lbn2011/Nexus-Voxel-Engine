#ifndef GLOBALS_GLSL
#define GLOBALS_GLSL

#include "matrix.glsl"
#include "light.glsl"
#include "fog.glsl"

uniform mat4 uProjection;
uniform mat4 uView;
uniform mat4 uModel;
uniform vec3 uLightDir;
uniform vec3 uLightColor;
uniform vec3 uCameraPos;

varying vec3 vPosition;
varying vec3 vNormal;
varying vec2 vTexCoord;
varying vec3 vFragPos;

#endif // GLOBALS_GLSL
