#version 330 core
layout (location = 0) in vec2 Position;

uniform float gAspectRatio;
uniform float gTanHalfFOV;

out vec2 TexCoord;
out vec2 ViewRay;

void main()
{
    gl_Position = vec4(Position, 0.0, 1.0);
    TexCoord = (Position + vec2(1.0)) / 2.0;
    ViewRay.x = Position.x * gAspectRatio * gTanHalfFOV;
    ViewRay.y = Position.y * gTanHalfFOV;
}