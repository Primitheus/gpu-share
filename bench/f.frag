#version 450
layout(location=0) out vec4 c; layout(constant_id=0) const int N=1;
void main(){vec3 a=vec3(gl_FragCoord.xy*.001,.5);for(int i=0;i<N;i++)a=fract(sin(a.yzx*12.9898+a)*1.37+.1);c=vec4(a,1);}
