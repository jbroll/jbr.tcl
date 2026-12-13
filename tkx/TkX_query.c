/* TkX_query.c - Window listing and properties */

#include "TkX.h"

static int TkXErrorProc(ClientData clientData, XErrorEvent *errEventPtr) {
    *(int *)clientData = 1;
    return 0;
}

/* Title from _NET_WM_NAME, else WM_NAME; empty when unset. Caller holds an error handler. */
static Tcl_Obj *ReadTitle(Display *dpy, Window win) {
    Atom actualType;
    int actualFormat;
    unsigned long titleItems, bytesAfter;
    char *title = NULL;
    unsigned char *titleData = NULL;
    if (XGetWindowProperty(dpy, win, Atoms.NET_WM_NAME, 0, 256, False,
                           Atoms.UTF8_STRING, &actualType, &actualFormat,
                           &titleItems, &bytesAfter, &titleData) == Success
        && titleData && titleItems > 0) {
        title = (char *)titleData;
    } else {
        XFetchName(dpy, win, &title);
    }
    Tcl_Obj *obj = Tcl_NewStringObj(title ? title : "", -1);
    if (titleData) XFree(titleData);
    else if (title) XFree(title);
    return obj;
}

int DoListWindows(Tcl_Interp *interp) {
    REQUIRE_DISPLAY(interp, dpy);
    Window root = DefaultRootWindow(dpy);

    Atom actualType;
    int actualFormat;
    unsigned long nitems, bytesAfter;
    unsigned char *data = NULL;

    if (XGetWindowProperty(dpy, root, Atoms.NET_CLIENT_LIST, 0, 1024, False,
                           XA_WINDOW, &actualType, &actualFormat,
                           &nitems, &bytesAfter, &data) != Success || !data) {
        Tcl_SetResult(interp, "failed to get _NET_CLIENT_LIST", TCL_STATIC);
        return TCL_ERROR;
    }

    Window *windows = (Window *)data;
    Tcl_Obj *resultList = Tcl_NewListObj(0, NULL);

    for (unsigned long i = 0; i < nitems; i++) {
        Window win = windows[i];
        XWindowAttributes attr;
        int xerr = 0;
        Tk_ErrorHandler handler =
            Tk_CreateErrorHandler(dpy, -1, -1, -1, TkXErrorProc, (ClientData)&xerr);

        int gotAttr = XGetWindowAttributes(dpy, win, &attr);

        XClassHint classHint = {0};
        char *className = "";
        char *instanceName = "";
        if (gotAttr && XGetClassHint(dpy, win, &classHint)) {
            className = classHint.res_class ? classHint.res_class : "";
            instanceName = classHint.res_name ? classHint.res_name : "";
        }

        Window child;
        int absX = 0, absY = 0;
        if (gotAttr) XTranslateCoordinates(dpy, win, root, 0, 0, &absX, &absY, &child);

        long desktop = 0;
        unsigned char *desktopData = NULL;
        unsigned long desktopItems;
        if (gotAttr && XGetWindowProperty(dpy, win, Atoms.NET_WM_DESKTOP, 0, 1, False,
                               XA_CARDINAL, &actualType, &actualFormat,
                               &desktopItems, &bytesAfter, &desktopData) == Success
            && desktopData && desktopItems > 0) {
            desktop = *(long *)desktopData;
        }
        if (desktopData) XFree(desktopData);

        Tcl_Obj *titleObj = gotAttr ? ReadTitle(dpy, win) : Tcl_NewObj();
        Tcl_IncrRefCount(titleObj);

        XSync(dpy, False);
        Tk_DeleteErrorHandler(handler);

        if (!gotAttr || xerr) {
            Tcl_DecrRefCount(titleObj);
            if (classHint.res_name) XFree(classHint.res_name);
            if (classHint.res_class) XFree(classHint.res_class);
            continue;
        }

        Tcl_Obj *winDict = Tcl_NewDictObj();
        Tcl_DictObjPut(interp, winDict,
            Tcl_NewStringObj("id", -1),
            Tcl_ObjPrintf("0x%lx", (unsigned long)win));
        Tcl_DictObjPut(interp, winDict,
            Tcl_NewStringObj("x", -1), Tcl_NewIntObj(absX));
        Tcl_DictObjPut(interp, winDict,
            Tcl_NewStringObj("y", -1), Tcl_NewIntObj(absY));
        Tcl_DictObjPut(interp, winDict,
            Tcl_NewStringObj("w", -1), Tcl_NewIntObj(attr.width));
        Tcl_DictObjPut(interp, winDict,
            Tcl_NewStringObj("h", -1), Tcl_NewIntObj(attr.height));
        Tcl_DictObjPut(interp, winDict,
            Tcl_NewStringObj("class", -1), Tcl_NewStringObj(className, -1));
        Tcl_DictObjPut(interp, winDict,
            Tcl_NewStringObj("instance", -1), Tcl_NewStringObj(instanceName, -1));
        Tcl_DictObjPut(interp, winDict,
            Tcl_NewStringObj("desktop", -1), Tcl_NewLongObj(desktop));

        Tcl_DictObjPut(interp, winDict, Tcl_NewStringObj("title", -1), titleObj);
        Tcl_DecrRefCount(titleObj);

        Tcl_ListObjAppendElement(interp, resultList, winDict);

        if (classHint.res_name) XFree(classHint.res_name);
        if (classHint.res_class) XFree(classHint.res_class);
    }

    XFree(data);
    Tcl_SetObjResult(interp, resultList);
    return TCL_OK;
}

int DoGetProps(Tcl_Interp *interp, long winId) {
    REQUIRE_DISPLAY(interp, dpy);
    Window win = (Window)winId;

    Tcl_Obj *result = Tcl_NewDictObj();
    Tcl_IncrRefCount(result);

    Atom actualType;
    int actualFormat;
    unsigned long nitems, bytesAfter;
    unsigned char *data = NULL;

    int xerr = 0;
    Tk_ErrorHandler handler =
        Tk_CreateErrorHandler(dpy, -1, -1, -1, TkXErrorProc, (ClientData)&xerr);
    XWindowAttributes attr;
    if (!XGetWindowAttributes(dpy, win, &attr)) xerr = 1;

    /* WM_WINDOW_ROLE */
    if (XGetWindowProperty(dpy, win, Atoms.WM_WINDOW_ROLE, 0, 128, False,
                           XA_STRING, &actualType, &actualFormat,
                           &nitems, &bytesAfter, &data) == Success && data) {
        Tcl_DictObjPut(interp, result,
            Tcl_NewStringObj("role", -1),
            Tcl_NewStringObj((char *)data, nitems));
        XFree(data);
    } else {
        Tcl_DictObjPut(interp, result,
            Tcl_NewStringObj("role", -1), Tcl_NewStringObj("", -1));
    }

    /* _NET_WM_PID */
    data = NULL;
    if (XGetWindowProperty(dpy, win, Atoms.NET_WM_PID, 0, 1, False,
                           XA_CARDINAL, &actualType, &actualFormat,
                           &nitems, &bytesAfter, &data) == Success && data && nitems > 0) {
        unsigned long pid = *(unsigned long *)data;
        Tcl_DictObjPut(interp, result,
            Tcl_NewStringObj("pid", -1), Tcl_NewLongObj(pid));
        XFree(data);
    } else {
        Tcl_DictObjPut(interp, result,
            Tcl_NewStringObj("pid", -1), Tcl_NewIntObj(0));
    }

    /* WM_COMMAND */
    int argc = 0;
    char **argv = NULL;
    if (XGetCommand(dpy, win, &argv, &argc) && argc > 0) {
        Tcl_Obj *cmdList = Tcl_NewListObj(0, NULL);
        for (int i = 0; i < argc; i++) {
            Tcl_ListObjAppendElement(interp, cmdList,
                Tcl_NewStringObj(argv[i], -1));
        }
        Tcl_DictObjPut(interp, result,
            Tcl_NewStringObj("command", -1), cmdList);
        XFreeStringList(argv);
    } else {
        Tcl_DictObjPut(interp, result,
            Tcl_NewStringObj("command", -1), Tcl_NewStringObj("", -1));
    }

    Tcl_Obj *titleObj = ReadTitle(dpy, win);
    Tcl_IncrRefCount(titleObj);

    XSync(dpy, False);
    Tk_DeleteErrorHandler(handler);

    if (xerr) {
        Tcl_DecrRefCount(titleObj);
        Tcl_DecrRefCount(result);
        Tcl_SetObjResult(interp, Tcl_ObjPrintf("no such window 0x%lx", (unsigned long)win));
        Tcl_SetErrorCode(interp, "TKX", "BADWINDOW", NULL);
        return TCL_ERROR;
    }

    Tcl_DictObjPut(interp, result, Tcl_NewStringObj("title", -1), titleObj);
    Tcl_DecrRefCount(titleObj);

    Tcl_SetObjResult(interp, result);
    Tcl_DecrRefCount(result);
    return TCL_OK;
}

int DoPointerState(Tcl_Interp *interp) {
    REQUIRE_DISPLAY(interp, dpy);
    Window root = DefaultRootWindow(dpy);

    Window root_ret, child_ret;
    int root_x, root_y, win_x, win_y;
    unsigned int mask;

    if (!XQueryPointer(dpy, root, &root_ret, &child_ret,
                       &root_x, &root_y, &win_x, &win_y, &mask)) {
        Tcl_SetResult(interp, "XQueryPointer failed", TCL_STATIC);
        return TCL_ERROR;
    }

    /* Return dict with button states and pointer position */
    Tcl_Obj *result = Tcl_NewDictObj();
    Tcl_DictObjPut(interp, result,
        Tcl_NewStringObj("x", -1), Tcl_NewIntObj(root_x));
    Tcl_DictObjPut(interp, result,
        Tcl_NewStringObj("y", -1), Tcl_NewIntObj(root_y));
    Tcl_DictObjPut(interp, result,
        Tcl_NewStringObj("button1", -1), Tcl_NewBooleanObj(mask & Button1Mask));
    Tcl_DictObjPut(interp, result,
        Tcl_NewStringObj("button2", -1), Tcl_NewBooleanObj(mask & Button2Mask));
    Tcl_DictObjPut(interp, result,
        Tcl_NewStringObj("button3", -1), Tcl_NewBooleanObj(mask & Button3Mask));

    Tcl_SetObjResult(interp, result);
    return TCL_OK;
}

int DoGetSizeHints(Tcl_Interp *interp, long winId) {
    REQUIRE_DISPLAY(interp, dpy);
    Window win = (Window)winId;

    XSizeHints hints;
    long supplied;

    Tcl_Obj *result = Tcl_NewDictObj();

    if (XGetWMNormalHints(dpy, win, &hints, &supplied)) {
        if (hints.flags & PResizeInc) {
            Tcl_DictObjPut(interp, result,
                Tcl_NewStringObj("inc_w", -1), Tcl_NewIntObj(hints.width_inc));
            Tcl_DictObjPut(interp, result,
                Tcl_NewStringObj("inc_h", -1), Tcl_NewIntObj(hints.height_inc));
        }
        if (hints.flags & PBaseSize) {
            Tcl_DictObjPut(interp, result,
                Tcl_NewStringObj("base_w", -1), Tcl_NewIntObj(hints.base_width));
            Tcl_DictObjPut(interp, result,
                Tcl_NewStringObj("base_h", -1), Tcl_NewIntObj(hints.base_height));
        }
    }

    Tcl_SetObjResult(interp, result);
    return TCL_OK;
}
