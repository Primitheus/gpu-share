import subprocess,json,sys,time,base64
def q(o):
    r=subprocess.run(['virsh','-c','qemu:///session','qemu-agent-command','win11-gputest',json.dumps(o)],capture_output=True,text=True)
    if r.returncode: sys.exit(r.stderr)
    return json.loads(r.stdout)['return']
c=base64.b64encode(("$ProgressPreference='SilentlyContinue';"+sys.argv[1]).encode('utf-16le')).decode()
p=q({"execute":"guest-exec","arguments":{"path":"powershell.exe","arg":["-NoProfile","-EncodedCommand",c],"capture-output":True}})['pid']
for _ in range(50):
    s=q({"execute":"guest-exec-status","arguments":{"pid":p}})
    if s['exited']: break
    time.sleep(1)
for k in('out-data','err-data'):
    if k in s: print(base64.b64decode(s[k]).decode('cp850','replace'))
print('exit',s.get('exitcode'))
