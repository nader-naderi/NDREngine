#include "window.hpp"
#include <stdexcept>
#include <system_error>

namespace ndr::win {
namespace {
constexpr wchar_t className[]=L"NDR.Engine.Sandbox.1";
[[noreturn]] void fail(const char* label) {
    throw std::system_error(static_cast<int>(GetLastError()),std::system_category(),label);
}
}
Window::Window(unsigned w,unsigned h,const wchar_t* title) {
    if (!w||!h||w>16384||h>16384) throw std::invalid_argument("invalid window dimensions");
    module_=GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof(wc); wc.hInstance=module_;
    wc.lpfnWndProc=&Window::trampoline;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.lpszClassName=className;
    atom_=RegisterClassExW(&wc);
    if (!atom_) fail("RegisterClassExW");
    RECT rect{0,0,static_cast<LONG>(w),static_cast<LONG>(h)};
    constexpr DWORD style=WS_OVERLAPPEDWINDOW;
    if (!AdjustWindowRectEx(&rect,style,FALSE,0)) {
        auto error=GetLastError(); UnregisterClassW(className,module_);
        SetLastError(error); fail("AdjustWindowRectEx");
    }
    hwnd_=CreateWindowExW(0,className,title,style,CW_USEDEFAULT,CW_USEDEFAULT,
        rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,module_,this);
    if (!hwnd_) {
        auto error=GetLastError(); UnregisterClassW(className,module_);
        SetLastError(error); fail("CreateWindowExW");
    }
    running_=true;
    ShowWindow(hwnd_,SW_SHOW);
    UpdateWindow(hwnd_);
}
Window::~Window() noexcept {
    if (hwnd_) DestroyWindow(hwnd_);
    if (atom_) UnregisterClassW(className,module_);
}
void Window::poll() noexcept {
    MSG msg{};
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
        if (msg.message==WM_QUIT) {running_=false;break;}
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
}
LRESULT CALLBACK Window::trampoline(HWND h,UINT m,WPARAM w,LPARAM l) noexcept {
    Window* self=nullptr;
    if(m==WM_NCCREATE) {
        auto* cs=reinterpret_cast<CREATESTRUCTW*>(l);
        self=static_cast<Window*>(cs->lpCreateParams);
        SetLastError(0);
        if (!SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self))
            && GetLastError()!=0) return FALSE;
        self->hwnd_=h;
    } else self=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    return self?self->dispatch(h,m,w,l):DefWindowProcW(h,m,w,l);
}
LRESULT Window::dispatch(HWND h,UINT m,WPARAM w,LPARAM l) noexcept {
    switch(m) {
    case WM_CLOSE: running_=false; return 0; // destruction follows renderer shutdown
    case WM_DESTROY: running_=false; PostQuitMessage(0); return 0;
    case WM_NCDESTROY:
        SetWindowLongPtrW(h,GWLP_USERDATA,0); hwnd_=nullptr;
        return DefWindowProcW(h,m,w,l);
    case WM_SIZE:
        width_=LOWORD(l); height_=HIWORD(l); minimized_=w==SIZE_MINIMIZED; return 0;
    case WM_SETFOCUS: focused_=true; return 0;
    case WM_KILLFOCUS: focused_=false; keys_.fill(false); return 0;
    case WM_KEYDOWN: if(w<keys_.size()) keys_[w]=true; return 0;
    case WM_KEYUP: if(w<keys_.size()) keys_[w]=false; return 0;
    case WM_PAINT: { PAINTSTRUCT ps{}; BeginPaint(h,&ps); EndPaint(h,&ps); return 0; }
    case WM_ERASEBKGND: return 1; // GPU owns the client area
    default: return DefWindowProcW(h,m,w,l); // preserves Alt+F4 and system keys
    }
}
}
