// Filmar det som syns på skärmen (Xvfb) och skickar rutorna till ffmpeg. Egen fil: X11 och JUCE har namn som krockar.
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cstdio>
#include <string>
#include <vector>
static Display* dpy = nullptr; static FILE* out = nullptr; static int W = 0, H = 0;
// Utan fönsterhanterare klagar X på sådant som inte spelar någon roll här. Standardsvaret är att avsluta programmet.
void grabQuiet() { XSetErrorHandler ([] (Display*, XErrorEvent*) { return 0; }); }
bool grabOpen (int w, int h, const char* file)
{
    dpy = XOpenDisplay (nullptr); if (! dpy) return false;
    W = w & ~1; H = h & ~1;
    out = popen (("ffmpeg -v error -y -f rawvideo -pix_fmt bgr0 -s " + std::to_string (W) + "x" + std::to_string (H) + " -r 30 -i - -c:v libx264 -preset ultrafast -crf 8 -pix_fmt yuv444p '" + file + "'").c_str(), "w");
    return out != nullptr;
}
bool grabFrame()
{
    XSync (dpy, False);
    auto* im = XGetImage (dpy, DefaultRootWindow (dpy), 0, 0, (unsigned) W, (unsigned) H, AllPlanes, ZPixmap);
    if (! im) return false;
    for (int y = 0; y < H; ++y) fwrite (im->data + y * im->bytes_per_line, 4, (size_t) W, out);
    XDestroyImage (im); return true;
}
void grabClose() { if (out) pclose (out); out = nullptr; if (dpy) XCloseDisplay (dpy); dpy = nullptr; }
