#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include "models.h"
#include "emergency.h"
#include "ambulance.h"
#include "hospital.h"
#include "file_manager.h"
#include "demo_data.h"

#define ID_CALLS 101
#define ID_AMBS 102
#define ID_HOSPS 103
#define ID_DISPATCH 104
#define ID_COMPLETE 105
#define ID_SAVE 106
#define ID_RESET 107
#define ID_REFRESH 108
#define ID_EDIT 109
#define ID_COMPLETE_EDIT 110

static HWND hStatus, hOutput, hComplete;
static HFONT hTitleFont, hFont;

static void appendf(char *buf, size_t cap, const char *fmt, ...) {
    va_list ap; size_t n = strlen(buf); if (n >= cap - 1) return;
    va_start(ap, fmt); vsnprintf(buf+n, cap-n, fmt, ap); va_end(ap);
}
static const char *loc_name(int idx) {
    if (idx >= 0 && idx < g_sys.location_count) return g_sys.locations[idx].name;
    return "Unknown";
}
static void set_output(const char *s) { SetWindowTextA(hOutput, s); }
static void refresh_status(void) {
    char b[256]; int w=emergency_count_status(CALL_WAITING), a=ambulance_count_status(AMB_AVAILABLE), beds=hospital_total_available();
    snprintf(b,sizeof b,"Waiting Calls: %d     Available Ambulances: %d/%d     Free Beds: %d     Status: %s",
        w,a,g_sys.ambulance_count,beds,(w>a || beds==0)?"OVERLOAD / BUSY":"READY");
    SetWindowTextA(hStatus,b);
}
static void show_calls(void) {
    char b[12000]="EMERGENCY CALLS\r\n\r\n";
    appendf(b,sizeof b,"%-5s %-18s %-12s %-10s %-12s\r\n","ID","Caller","Type","Priority","Status");
    appendf(b,sizeof b,"----------------------------------------------------------------\r\n");
    for(int i=0;i<g_sys.call_count;i++){ EmergencyCall *c=&g_sys.calls[i];
        appendf(b,sizeof b,"%-5d %-18.18s %-12.12s %-10s %-12s\r\n",c->id,c->caller.name,c->type,priority_name(c->priority),call_status_name(c->status)); }
    set_output(b);
}
static void show_ambs(void) {
    char b[8000]="AMBULANCES\r\n\r\n";
    appendf(b,sizeof b,"%-5s %-14s %-20s %-12s\r\n","ID","Plate","Location","Status");
    appendf(b,sizeof b,"----------------------------------------------------------\r\n");
    for(int i=0;i<g_sys.ambulance_count;i++){ Ambulance *a=&g_sys.ambulances[i];
        appendf(b,sizeof b,"%-5d %-14.14s %-20.20s %-12s\r\n",a->id,a->plate,loc_name(a->location),ambulance_status_name(a->status)); }
    set_output(b);
}
static void show_hosps(void) {
    char b[8000]="HOSPITALS\r\n\r\n";
    appendf(b,sizeof b,"%-5s %-24s %-20s %-10s\r\n","ID","Hospital","Location","Beds");
    appendf(b,sizeof b,"----------------------------------------------------------------\r\n");
    for(int i=0;i<g_sys.hospital_count;i++){ Hospital *h=&g_sys.hospitals[i];
        appendf(b,sizeof b,"%-5d %-24.24s %-20.20s %d/%d\r\n",h->id,h->name,loc_name(h->location),h->beds.available,h->beds.total); }
    set_output(b);
}
static void dispatch_next(void) {
    DispatchPlan p; int code=emergency_dispatch_next(&p); char b[1500];
    if(code!=DISPATCH_OK){ snprintf(b,sizeof b,"DISPATCH FAILED\r\n\r\n%s\r\n\r\nThe waiting call remains in the priority queue.",dispatch_code_text(code)); }
    else { EmergencyCall *c=&g_sys.calls[p.call_idx]; Ambulance *a=&g_sys.ambulances[p.amb_idx]; Hospital *h=&g_sys.hospitals[p.hosp_idx];
        snprintf(b,sizeof b,"DISPATCH SUCCESSFUL\r\n\r\nCall ID: %d\r\nCaller: %s\r\nPriority: %s\r\nEmergency: %s\r\n\r\nAmbulance: %d (%s)\r\nDistance to scene: %d\r\n\r\nHospital: %s\r\nDistance scene to hospital: %d\r\n\r\nResources have been updated.",c->id,c->caller.name,priority_name(c->priority),c->type,a->id,a->plate,p.amb_dist,h->name,p.hosp_dist); }
    set_output(b); refresh_status();
}
static void complete_call(void) {
    char t[32], b[512]; GetWindowTextA(hComplete,t,sizeof t); int id=atoi(t);
    if(id<=0){ MessageBoxA(NULL,"Enter a valid Call ID in the box first.","Complete Emergency",MB_OK|MB_ICONINFORMATION); return; }
    int r=emergency_complete(id);
    if(r==ERR_OK) snprintf(b,sizeof b,"Call %d completed successfully.\r\nThe ambulance and hospital bed have been released.",id);
    else snprintf(b,sizeof b,"Could not complete Call %d.\r\nReason: %s",id,err_text(r));
    set_output(b); refresh_status();
}
static void reset_demo(void){ if(MessageBoxA(NULL,"Replace current in-memory data with fresh demo data?","Reset Demo",MB_YESNO|MB_ICONQUESTION)==IDYES){ load_demo_data(); refresh_status(); set_output("Fresh demo data loaded.\r\n\r\nUse the buttons above to explore the system."); }}
static void save_data(void){ int r=fm_save_all(); set_output(r==ERR_OK?"All EMS data saved successfully.":"Save failed. Check folder permissions."); }

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l){
    switch(m){
    case WM_CREATE:{
        hFont=CreateFontA(18,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,0,DEFAULT_PITCH|FF_DONTCARE,"Segoe UI");
        hTitleFont=CreateFontA(28,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,0,DEFAULT_PITCH|FF_DONTCARE,"Segoe UI");
        HWND title=CreateWindowA("STATIC","SMART EMERGENCY AMBULANCE SYSTEM",WS_CHILD|WS_VISIBLE,25,18,720,38,h,0,0,0); SendMessage(title,WM_SETFONT,(WPARAM)hTitleFont,TRUE);
        HWND sub=CreateWindowA("STATIC","C17 + WinAPI  |  Ambulance Routing & Hospital Allocation",WS_CHILD|WS_VISIBLE,27,55,650,25,h,0,0,0); SendMessage(sub,WM_SETFONT,(WPARAM)hFont,TRUE);
        hStatus=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE|SS_CENTER,25,90,930,38,h,0,0,0); SendMessage(hStatus,WM_SETFONT,(WPARAM)hFont,TRUE);
        const struct {const char *txt; int id; int x;} top[]={{"Emergency Calls",ID_CALLS,25},{"Ambulances",ID_AMBS,180},{"Hospitals",ID_HOSPS,335},{"Dispatch Next",ID_DISPATCH,490},{"Refresh",ID_REFRESH,645},{"Save Data",ID_SAVE,800}};
        for(int i=0;i<6;i++){HWND b=CreateWindowA("BUTTON",top[i].txt,WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,top[i].x,145,140,38,h,(HMENU)(INT_PTR)top[i].id,0,0);SendMessage(b,WM_SETFONT,(WPARAM)hFont,TRUE);}
        HWND lab=CreateWindowA("STATIC","Complete Call ID:",WS_CHILD|WS_VISIBLE,25,205,145,28,h,0,0,0);SendMessage(lab,WM_SETFONT,(WPARAM)hFont,TRUE);
        hComplete=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|ES_NUMBER,170,200,100,32,h,(HMENU)ID_COMPLETE_EDIT,0,0);SendMessage(hComplete,WM_SETFONT,(WPARAM)hFont,TRUE);
        HWND cb=CreateWindowA("BUTTON","Complete Emergency",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,285,198,190,36,h,(HMENU)ID_COMPLETE,0,0);SendMessage(cb,WM_SETFONT,(WPARAM)hFont,TRUE);
        HWND rb=CreateWindowA("BUTTON","Reset Demo Data",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,490,198,175,36,h,(HMENU)ID_RESET,0,0);SendMessage(rb,WM_SETFONT,(WPARAM)hFont,TRUE);
        hOutput=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_HSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_AUTOHSCROLL|ES_READONLY,25,255,930,390,h,(HMENU)ID_EDIT,0,0); SendMessage(hOutput,WM_SETFONT,(WPARAM)GetStockObject(ANSI_FIXED_FONT),TRUE);
        system_reset(); if(fm_load_all()==0) load_demo_data(); refresh_status(); set_output("EMS GUI ready.\r\n\r\nClick Emergency Calls, Ambulances, or Hospitals to view records.\r\nClick Dispatch Next to automatically allocate the highest-priority waiting call.\r\nEnter a dispatched Call ID above to complete it.");
        return 0; }
    case WM_COMMAND:
        switch(LOWORD(w)){case ID_CALLS:show_calls();break;case ID_AMBS:show_ambs();break;case ID_HOSPS:show_hosps();break;case ID_DISPATCH:dispatch_next();break;case ID_COMPLETE:complete_call();break;case ID_SAVE:save_data();break;case ID_RESET:reset_demo();break;case ID_REFRESH:refresh_status();set_output("Status refreshed.");break;} return 0;
    case WM_DESTROY: DeleteObject(hFont); DeleteObject(hTitleFont); PostQuitMessage(0); return 0;
    } return DefWindowProcA(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cmd,int show){ (void)hp;(void)cmd; WNDCLASSA wc={0}; wc.lpfnWndProc=WndProc;wc.hInstance=hi;wc.lpszClassName="EMS_GUI";wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1); if(!RegisterClassA(&wc))return 1; HWND h=CreateWindowA("EMS_GUI","Smart Emergency Ambulance System",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1000,720,NULL,NULL,hi,NULL); if(!h)return 1; ShowWindow(h,show);UpdateWindow(h); MSG msg;while(GetMessage(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessage(&msg);}return (int)msg.wParam; }
#else
int gui_requires_windows(void) { return 0; }
#endif
