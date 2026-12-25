#version 330 core
in vec3 gtexcoord;
in vec3 gpos;

out vec4 fColor;

uniform sampler2D gtexture;

void main()
{
  vec2 origin=vec2(int(gtexcoord.z)%16, 16-(1+int(gtexcoord.z)/16));
  vec2 deviation=fract(gtexcoord.xy);

  vec3 dpdx=dFdx(gpos);
  vec3 dpdy=dFdy(gpos);

  vec3 normal=-normalize(cross(dpdx, dpdy));
  vec3 sky=vec3(0.8, 1, 0.5);

  float shade=dot(normal, sky);
  if(shade<0.4){
    shade=0.4;
  }

  fColor=texture(gtexture, (origin+deviation)/16.0);
  fColor=vec4(fColor.rgb*shade, fColor.a);
  if(fColor.a < 0.1){
    discard;
  }
}