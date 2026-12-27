import subprocess,os,time,collections,sys
D=os.getcwd(); S=D+"/vt3.sock"
try: os.remove(S)
except OSError: pass
srv=subprocess.Popen(["virgl_test_server","--venus","--socket-path="+S],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL); time.sleep(1)
env=dict(os.environ,VN_DEBUG="vtest",VTEST_SOCKET_NAME=S,VK_DRIVER_FILES=D+"/v.json")
cl=subprocess.Popen(["./b3","0"],env=env,stdout=subprocess.DEVNULL)
time.sleep(.9)
N={202:"futex",230:"clock_nanosleep",35:"nanosleep",7:"poll",271:"ppoll",23:"select",270:"pselect",232:"epoll_wait",281:"epoll_pwait",0:"read",47:"recvmsg",45:"recvfrom",16:"ioctl",24:"sched_yield",449:"futex_waitv"}
def kids(p):
    r=[p]
    for t in os.listdir(f"/proc/{p}/task"):
        for c in open(f"/proc/{p}/task/{t}/children").read().split(): r+=kids(int(c))
    return r
c=collections.Counter(); n=0; end=time.time()+.9
while time.time()<end:
    n+=1
    for who,root in(("client",cl.pid),("server",srv.pid)):
        try: ps=kids(root)
        except OSError: continue
        for p in ps:
            try: ts=os.listdir(f"/proc/{p}/task")
            except OSError: continue
            for t in ts:
                try:
                    s=open(f"/proc/{p}/task/{t}/syscall").read().split(); nm=open(f"/proc/{p}/task/{t}/comm").read().strip()
                except OSError as e: c[(who,p,t,"?",str(e.strerror))]+=1; continue
                if s[0]=="running": c[(who,p,nm+":"+t,"RUN","")]+=1; continue
                k=int(s[0]); a=""
                if k in(7,): a="timeout=%d"%(int(s[3],16)&0xffffffff)
                if k in(232,281): a="timeout=%d"%(int(s[4],16)&0xffffffff)
                if k==202: a="op=%s tmo=%s"%(s[2],"yes" if int(s[4],16) else "none")
                if k==16: a="fd=%s req=%s"%(s[1],s[2])
                c[(who,p,nm+":"+t,N.get(k,k),a)]+=1
cl.wait(); srv.terminate()
for k,v in sorted(c.items(),key=lambda x:(x[0][0],x[0][1],x[0][2],-x[1])):
    if v/n>.03: print(f"{v/n*100:5.0f}%",*k)
