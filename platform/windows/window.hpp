#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <array>
#include <string>

namespace ndr::win {
class Window {
    HINSTANCE module_{};
    HWND hwnd_{};
    ATOM atom_{};
    bool running_{},minimized_{},focused_{};
    unsigned width_{},height_{};
    std::array<bool,256> keys_{};
    static LRESULT CALLBACK trampoline(HWND,UINT,WPARAM,LPARAM) noexcept;
    LRESULT dispatch(HWND,UINT,WPARAM,LPARAM) noexcept;
public:
    Window(unsigned width,unsigned height,const wchar_t* title);
    ~Window() noexcept;
    Window(const Window&)=delete;
    Window& operator=(const Window&)=delete;
    void poll() noexcept;
    void title(const std::wstring& s) noexcept {if(hwnd_) SetWindowTextW(hwnd_,s.c_str());}
    HWND handle() const noexcept {return hwnd_;}
    bool running() const noexcept {return running_;}
    bool minimized() const noexcept {return minimized_||!width_||!height_;}
    bool focused() const noexcept {return focused_;}
    unsigned width() const noexcept {return width_;}
    unsigned height() const noexcept {return height_;}
    bool down(unsigned k) const noexcept {return k<keys_.size()&&keys_[k];}
};
}
