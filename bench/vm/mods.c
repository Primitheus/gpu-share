#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <gbm.h>
#include <fcntl.h>
#include <stdio.h>
int main(){int fd=open("/dev/dri/renderD128",O_RDWR);struct gbm_device*g=gbm_create_device(fd);EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR,g,0);if(!eglInitialize(d,0,0)){puts("init fail");return 1;}printf("%s\n",eglQueryString(d,EGL_VENDOR));
 PFNEGLQUERYDMABUFMODIFIERSEXTPROC q=(void*)eglGetProcAddress("eglQueryDmaBufModifiersEXT");unsigned f[]={0x34325258,0x34325241,0x34324258};const char*n[]={"XR24","AR24","XB24"};
 for(int i=0;i<3;i++){EGLuint64KHR m[64];EGLBoolean e[64];EGLint c=0;q(d,f[i],64,m,e,&c);int lin=-1,tiled=0,text=0;for(int k=0;k<c;k++){if(m[k]==0)lin=e[k];else{tiled++;text+=e[k];}}printf("%s: LINEAR %s; %d tiled modifiers, %d external-only\n",n[i],lin<0?"not listed":lin?"external-only":"2D ok",tiled,text);}}
