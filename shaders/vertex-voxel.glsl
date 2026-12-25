#version 330 core
layout (location=0) in vec3 pos;
layout (location=1) in vec3 tex;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 gtexcoord;
out vec3 gpos;

void main()
{
  gl_Position=vec4(pos, 1.0)*model*view*projection;

  gtexcoord=tex.xyz;
  gpos=pos;
}