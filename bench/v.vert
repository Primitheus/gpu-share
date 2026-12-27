#version 450
layout(push_constant) uniform P{vec4 p;};
void main(){vec2 q=vec2(gl_VertexIndex&1,gl_VertexIndex>>1);gl_Position=vec4(q*p.z+p.xy,0,1);}
