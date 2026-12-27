// D3D11 in a window: present rate per swapchain type, draw-call cost, GPU round trip. Results go to argv[1].
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_5.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cstring>
#define C(x) do{HRESULT h_=(x);if(FAILED(h_)){fprintf(f,"%s -> %08lx\n",#x,h_);fflush(f);return 1;}}while(0)
static double now(){LARGE_INTEGER a,b;QueryPerformanceCounter(&a);QueryPerformanceFrequency(&b);return double(a.QuadPart)/b.QuadPart;}
static const char*sh="cbuffer P:register(b0){float4 p;};float4 v(uint i:SV_VertexID):SV_Position{return float4(float2(i&1,i>>1)*p.z+p.xy,0,1);}float4 f():SV_Target{return float4(.2,.6,.9,1);}";
static void pump(){MSG m;while(PeekMessageA(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageA(&m);}}
int main(int c,char**v){FILE*f=fopen(v[1],"w");WNDCLASSA wc={};wc.lpfnWndProc=DefWindowProcA;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="b";RegisterClassA(&wc);
 ID3D11Device*d;ID3D11DeviceContext*x;D3D_FEATURE_LEVEL fl;C(D3D11CreateDevice(0,D3D_DRIVER_TYPE_HARDWARE,0,0,0,0,D3D11_SDK_VERSION,&d,&fl,&x));
 IDXGIDevice*dd;C(d->QueryInterface(__uuidof(IDXGIDevice),(void**)&dd));IDXGIAdapter*ad;C(dd->GetAdapter(&ad));DXGI_ADAPTER_DESC ds;ad->GetDesc(&ds);fprintf(f,"adapter: %ls, feature level %x\n",ds.Description,fl);IDXGIFactory5*fa;C(ad->GetParent(__uuidof(IDXGIFactory5),(void**)&fa));
 ID3DBlob*vb,*pb,*e;C(D3DCompile(sh,strlen(sh),0,0,0,"v","vs_5_0",0,0,&vb,&e));C(D3DCompile(sh,strlen(sh),0,0,0,"f","ps_5_0",0,0,&pb,&e));ID3D11VertexShader*vs;ID3D11PixelShader*ps;C(d->CreateVertexShader(vb->GetBufferPointer(),vb->GetBufferSize(),0,&vs));C(d->CreatePixelShader(pb->GetBufferPointer(),pb->GetBufferSize(),0,&ps));
 D3D11_BUFFER_DESC bd={16,D3D11_USAGE_DYNAMIC,D3D11_BIND_CONSTANT_BUFFER,D3D11_CPU_ACCESS_WRITE};ID3D11Buffer*cb;C(d->CreateBuffer(&bd,0,&cb));
 D3D11_QUERY_DESC qd={D3D11_QUERY_EVENT};ID3D11Query*q;C(d->CreateQuery(&qd,&q));
 {D3D11_TEXTURE2D_DESC td={64,64,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET};ID3D11Texture2D*t;C(d->CreateTexture2D(&td,0,&t));ID3D11RenderTargetView*r;C(d->CreateRenderTargetView(t,0,&r));double s=now();int n=0;while(now()-s<2){float k[4]={n%2*1.f};x->ClearRenderTargetView(r,k);x->End(q);x->Flush();while(x->GetData(q,0,0,0)==S_FALSE)YieldProcessor();n++;}fprintf(f,"%-34s %9.1f /s %8.3f ms\n","clear + wait (GPU round trip)",n/(now()-s),(now()-s)/n*1e3);fflush(f);}
 struct{const char*n;bool flip;int sync,draws;}T[]={{"flip window, uncapped, clear",1,0,0},{"flip window, vsync, clear",1,1,0},{"blt window, uncapped, clear",0,0,0},{"flip window, uncapped, 1,000 draws",1,0,1000},{"flip window, uncapped, 10,000 draws",1,0,10000}};
 for(auto&t:T){RECT R={0,0,1120,630};AdjustWindowRect(&R,WS_OVERLAPPEDWINDOW,0);HWND w=CreateWindowA("b","gpu-share bench",WS_OVERLAPPEDWINDOW|WS_VISIBLE,20,20,R.right-R.left,R.bottom-R.top,0,0,wc.hInstance,0);SetForegroundWindow(w);pump();
  DXGI_SWAP_CHAIN_DESC1 sd={};sd.Width=1120;sd.Height=630;sd.Format=DXGI_FORMAT_B8G8R8A8_UNORM;sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=t.flip?3:1;sd.SwapEffect=t.flip?DXGI_SWAP_EFFECT_FLIP_DISCARD:DXGI_SWAP_EFFECT_DISCARD;BOOL tear=0;fa->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING,&tear,sizeof tear);if(t.flip&&tear)sd.Flags=DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
  IDXGISwapChain1*sc;C(fa->CreateSwapChainForHwnd(d,w,&sd,0,0,&sc));ID3D11Texture2D*bb;C(sc->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&bb));ID3D11RenderTargetView*r;C(d->CreateRenderTargetView(bb,0,&r));
  int n=0;double s=0,mx=0,last=0;double begin=now();for(;;){double a=now();if(!s&&a-begin>1){s=a;n=0;last=a;}if(s&&a-s>4)break;if(s){if(a-last>mx)mx=a-last;last=a;}
   float k[4]={(n%60)/60.f,.1f,.2f,1};x->OMSetRenderTargets(1,&r,0);x->ClearRenderTargetView(r,k);if(t.draws){D3D11_VIEWPORT vp={0,0,1120,630,0,1};x->RSSetViewports(1,&vp);x->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);x->VSSetShader(vs,0,0);x->PSSetShader(ps,0,0);x->VSSetConstantBuffers(0,1,&cb);
    for(int j=0;j<t.draws;j++){D3D11_MAPPED_SUBRESOURCE m;x->Map(cb,0,D3D11_MAP_WRITE_DISCARD,0,&m);float p[4]={(j%100)/50.f-1,(j/100%100)/50.f-1,.012f,0};memcpy(m.pData,p,16);x->Unmap(cb,0);x->Draw(4,0);}}
   HRESULT h=sc->Present(t.sync,t.flip&&tear&&!t.sync?DXGI_PRESENT_ALLOW_TEARING:0);if(FAILED(h)){fprintf(f,"%s: present %08lx reason %08lx\n",t.n,h,d->GetDeviceRemovedReason());fclose(f);return 1;}n++;pump();}
  double el=now()-s;fprintf(f,"%-36s %8.1f fps %8.3f ms  worst %7.2f ms\n",t.n,n/el,el/n*1e3,mx*1e3);fflush(f);x->ClearState();r->Release();bb->Release();sc->Release();x->Flush();DestroyWindow(w);pump();}
 fprintf(f,"DONE\n");fclose(f);}
