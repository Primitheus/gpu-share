#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <sys/reboot.h>
static void mod(const char*p){int f=open(p,O_RDONLY);if(syscall(SYS_finit_module,f,"",0))perror(p);close(f);}
static void run(char*const a[]){pid_t p=fork();if(!p){execv(a[0],a);perror(a[0]);_exit(127);}int s;waitpid(p,&s,0);printf("[%s exit %d sig %d]\n",a[0],WEXITSTATUS(s),WTERMSIG(s));fflush(stdout);}
int main(){mount("p","/proc","proc",0,0);mount("s","/sys","sysfs",0,0);mount("d","/dev","devtmpfs",0,0);mount("t","/tmp","tmpfs",0,0);
 int c=open("/dev/ttyS0",O_RDWR);dup2(c,0);dup2(c,1);dup2(c,2);mod("/a.ko");mod("/b.ko");sleep(1);
 chdir("/t");setenv("VK_DRIVER_FILES","/t/v.json",1);setenv("HOME","/tmp",1);
 if(access("/dev/dri/renderD128",F_OK))perror("renderD128");
 char*q=getenv("BENCH");if(q){run((char*[]){"/t/b3","-1",q,0});puts("ALLDONE");fflush(stdout);sync();reboot(RB_POWER_OFF);}
 run((char*[]){"/t/b3","-1","2",0});run((char*[]){"/t/churn","4",0});run((char*[]){"/t/coh","5","0",0});run((char*[]){"/t/coh","5","1",0});run((char*[]){"/t/coh","5","2",0});
 run((char*[]){"/t/bud",0});run((char*[]){"/t/lin",0});run((char*[]){"/t/w",0});puts("ALLDONE");fflush(stdout);sync();reboot(RB_POWER_OFF);}
