#ifndef HOMELAB_ORBIT_WINDOWS_H
#define HOMELAB_ORBIT_WINDOWS_H

/* One process, one X connection. Call after installing a nonfatal X error
 * handler: a client may disappear between reading the list and its hints. */
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

typedef struct {
    char key[128], name[128];
    int app, active;
    Window win;
} Task;

enum {
    OW_LIST, OW_STACK, OW_FOCUS, OW_STATE, OW_TYPE, OW_NAME, OW_UTF8,
    OW_SKIP, OW_FS, OW_HIDDEN, OW_DESKTOP, OW_DOCK, OW_SPLASH,
    OW_TOOLBAR, OW_MENU, OW_POPUP, OW_DROP, OW_TIP, OW_NOTIFY,
    OW_COMBO, OW_DND, OW_COUNT
};
static Atom ow_a[OW_COUNT];
static Display *ow_display;

static void ow_init(Display *d)
{
    static char *names[OW_COUNT] = {
        "_NET_CLIENT_LIST", "_NET_CLIENT_LIST_STACKING", "_NET_ACTIVE_WINDOW",
        "_NET_WM_STATE", "_NET_WM_WINDOW_TYPE", "_NET_WM_NAME", "UTF8_STRING",
        "_NET_WM_STATE_SKIP_TASKBAR", "_NET_WM_STATE_FULLSCREEN", "_NET_WM_STATE_HIDDEN",
        "_NET_WM_WINDOW_TYPE_DESKTOP", "_NET_WM_WINDOW_TYPE_DOCK",
        "_NET_WM_WINDOW_TYPE_SPLASH", "_NET_WM_WINDOW_TYPE_TOOLBAR",
        "_NET_WM_WINDOW_TYPE_MENU", "_NET_WM_WINDOW_TYPE_POPUP_MENU",
        "_NET_WM_WINDOW_TYPE_DROPDOWN_MENU", "_NET_WM_WINDOW_TYPE_TOOLTIP",
        "_NET_WM_WINDOW_TYPE_NOTIFICATION", "_NET_WM_WINDOW_TYPE_COMBO",
        "_NET_WM_WINDOW_TYPE_DND"
    };
    if (d == ow_display) return;
    XInternAtoms(d, names, OW_COUNT, False, ow_a);
    ow_display = d;
}

/* Xlib widens 32-bit property items to unsigned long, including on LP64. */
static int ow_read(Display *d, Window w, int prop, Atom type,
                   unsigned long *out, unsigned long cap)
{
    unsigned char *buf = NULL;
    Atom actual;
    int fmt;
    unsigned long n = 0, rest;
    int rc = XGetWindowProperty(d, w, ow_a[prop], 0, (long)cap, False, type,
                                &actual, &fmt, &n, &rest, &buf);
    if (rc != Success || !buf || actual != type || fmt != 32 || n > cap) n = 0;
    if (n) memcpy(out, buf, n * sizeof(*out));
    if (buf) XFree(buf);
    return (int)n;
}

static int ow_pos(const unsigned long *v, int n, unsigned long value)
{
    for (int i = 0; i < n; i++) if (v[i] == value) return i;
    return -1;
}

static void ow_title(Display *d, Window w, char name[128])
{
    Atom type;
    int fmt;
    unsigned long n, rest;
    unsigned char *buf = NULL;
    name[0] = 0;
    if (XGetWindowProperty(d,w,ow_a[OW_NAME],0,32,False,ow_a[OW_UTF8],
                           &type,&fmt,&n,&rest,&buf) == Success &&
        buf && fmt == 8 && type == ow_a[OW_UTF8])
        snprintf(name,128,"%s",(char *)buf);
    if (buf) XFree(buf);
    if (!*name) {
        char *legacy = NULL;
        if (XFetchName(d,w,&legacy) && legacy) {
            snprintf(name,128,"%s",legacy);
            XFree(legacy);
        }
    }
}

/* WM_CLASS is usually ASCII but not necessarily UTF-8. A terminal title
 * or a partially truncated multibyte character must not break Pango. */
static void ow_label(char *dst, const char *src)
{
    const unsigned char *p = (const unsigned char *)src;
    int used = 0;
    while (*p && used < 127) {
        unsigned a = *p;
        int k = a < 128 ? 1 : a < 194 ? 0 : a < 224 ? 2 :
                a < 240 ? 3 : a < 245 ? 4 : 0;
        if (!k || used + k > 127 || a < 32 || a == 127) break;
        for (int j = 1; j < k; j++) if ((p[j] & 192) != 128) { k = 0; break; }
        if (!k || (a == 224 && p[1] < 160) || (a == 237 && p[1] >= 160) ||
                  (a == 240 && p[1] < 144) || (a == 244 && p[1] >= 144)) break;
        memcpy(dst + used, p, k);
        used += k;
        p += k;
    }
    dst[used] = 0;
    if (!used) strcpy(dst, "应用");
}

static void ow_identify(Display *d, Task *task)
{
    static const char *const labels[] = {
        "应用","光盘工作台","虚拟机镜像","运行状态","网络检查","终端","分区工具"
    };
    XClassHint cl = {0};
    char title[128] = {0};
    XGetClassHint(d, task->win, &cl);
    const char *c = cl.res_class && *cl.res_class ? cl.res_class :
                    cl.res_name ? cl.res_name : "";
    int app = 0;
    if (!strncasecmp(c,"firefox",7) || !strcasecmp(c,"Navigator")) app = 1;
    else if (!strncasecmp(c,"pcmanfm",7)) app = 2;
    else if (!strcasecmp(c,"HomeLabStatus")) app = 3;
    else if (!strcasecmp(c,"HomeLabNetwork")) app = 4;
    else if (!strncasecmp(c,"gparted",7)) app = 6;
    else if (!strcasecmp(c,"XTerm") || !strcasecmp(c,"UXTerm") ||
             (cl.res_name && !strcasecmp(cl.res_name,"xterm"))) {
        ow_title(d,task->win,title);
        if (!strcmp(title,"GParted / Slax root")) app = 6;
        else if (!strcmp(title,"HomeLab Network")) app = 4;
        else if (!strcmp(title,"HomeLab")) app = 3;
        else app = 5;
    }
    task->app = app;
    if (app) {
        snprintf(task->key,sizeof task->key,"app-%d",app);
        strcpy(task->name,labels[app]);
    } else if (*c) {
        ow_label(task->name,c);
        snprintf(task->key,sizeof task->key,"class-%.121s",c);
    } else {
        ow_title(d,task->win,title);
        ow_label(task->name,title);
        snprintf(task->key,sizeof task->key,"window-%lx",task->win);
    }
    if (cl.res_name) XFree(cl.res_name);
    if (cl.res_class) XFree(cl.res_class);
}

/* Preserve launch order even if Fluxbox moves an iconified client to the
 * end of its list. A group's representative is the focused window, then
 * the top visible window, then a restorable minimized window. */
static int get_tasks(Display *d, Window root, Task out[64], int *fullscreen)
{
    static Task previous[64];
    static int old_n;
    Window list[512], stack[512], active = None;
    int scores[64], n = 0, front = -1, front_fs = 0, active_seen = 0;
    *fullscreen = 0;
    if (ow_display != d) old_n = 0;
    ow_init(d);
    int count = ow_read(d,root,OW_LIST,XA_WINDOW,list,512);
    int ns = ow_read(d,root,OW_STACK,XA_WINDOW,stack,512);
    if (!count && ns) {
        count = ns;
        memcpy(list,stack,(size_t)ns * sizeof(Window));
    }
    ow_read(d,root,OW_FOCUS,XA_WINDOW,&active,1);
    for (int i = 0; i < count; i++) {
        Window w = list[i], parent = None;
        Atom state[64], type = None;
        XWindowAttributes attr;
        if (!w || !XGetWindowAttributes(d,w,&attr) || attr.override_redirect) continue;
        ow_read(d,w,OW_TYPE,XA_ATOM,&type,1);
        if (ow_pos(ow_a+OW_DESKTOP,OW_COUNT-OW_DESKTOP,type) >= 0) continue;
        int len = ow_read(d,w,OW_STATE,XA_ATOM,state,64);
        if (ow_pos(state,len,ow_a[OW_SKIP]) >= 0) continue;
        if (XGetTransientForHint(d,w,&parent) && parent != w &&
            ow_pos(list,count,parent) >= 0) continue;
        int visible = attr.map_state == IsViewable &&
                      ow_pos(state,len,ow_a[OW_HIDDEN]) < 0;
        int rank = ow_pos(stack,ns,w);
        Task t = {0};
        t.win = w;
        t.active = visible && w == active;
        if (visible) {
            int fs = ow_pos(state,len,ow_a[OW_FS]) >= 0;
            if (t.active) { active_seen = 1; *fullscreen = fs; }
            if (rank > front) { front = rank; front_fs = fs; }
        }
        ow_identify(d,&t);
        int j = 0;
        while (j < n && strcmp(out[j].key,t.key)) j++;
        if (j == 64) continue;
        int score = (t.active ? 2048 : visible ? 1024 : 0) + rank;
        if (j == n || score > scores[j]) {
            out[j] = t;
            scores[j] = score;
            if (j == n) n++;
        }
    }
    if (!active_seen) *fullscreen = front_fs;
    int pos = 0;
    for (int i = 0; i < old_n && pos < n; i++) {
        for (int j = pos; j < n; j++) {
            if (strcmp(previous[i].key,out[j].key)) continue;
            Task t = out[j];
            memmove(out+pos+1,out+pos,(size_t)(j-pos)*sizeof(Task));
            out[pos++] = t;
            break;
        }
    }
    memcpy(previous,out,(size_t)n*sizeof(Task));
    old_n = n;
    return n;
}

static void switch_task(Display *d, Window root, Task t)
{
    if (!t.win) return;
    ow_init(d);
    if (t.active) {
        XIconifyWindow(d,t.win,DefaultScreen(d));
    } else {
        XWindowAttributes attr;
        if (!XGetWindowAttributes(d,t.win,&attr)) return;
        if (attr.map_state == IsUnmapped) XMapWindow(d,t.win);
        XEvent ev = {0};
        ev.xclient.type = ClientMessage;
        ev.xclient.display = d;
        ev.xclient.window = t.win;
        ev.xclient.message_type = ow_a[OW_FOCUS];
        ev.xclient.format = 32;
        ev.xclient.data.l[0] = 2;  /* EWMH pager request */
        ev.xclient.data.l[1] = CurrentTime;
        XSendEvent(d,root,False,SubstructureRedirectMask|SubstructureNotifyMask,&ev);
    }
    XFlush(d);
}
#endif
