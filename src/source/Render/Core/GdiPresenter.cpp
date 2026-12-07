#include "stdafx.h"
#include "GdiPresenter.h"

#ifdef _WIN32
#include <vector>

#ifndef GL_BGRA_EXT
#define GL_BGRA_EXT 0x80E1
#endif

namespace
{
    // 32 bits por pixel: las filas quedan alineadas sin tocar GL_PACK_ALIGNMENT.
    constexpr int BYTES_PER_PIXEL = 4;
    std::vector<unsigned char> s_pixels;
}

namespace Render::Present::Gdi
{
    bool PresentBackBuffer(HWND window)
    {
        RECT client{};
        if (window == nullptr || !GetClientRect(window, &client))
        {
            return false;
        }

        const int width = client.right;
        const int height = client.bottom;
        if (width <= 0 || height <= 0)
        {
            return true; // minimizada: no hay nada que mostrar
        }

        s_pixels.resize(static_cast<size_t>(width) * height * BYTES_PER_PIXEL);
        glReadPixels(0, 0, width, height, GL_BGRA_EXT, GL_UNSIGNED_BYTE, s_pixels.data());

        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = width;
        info.bmiHeader.biHeight = height; // positivo = de abajo hacia arriba, como glReadPixels
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = BYTES_PER_PIXEL * 8;
        info.bmiHeader.biCompression = BI_RGB;

        HDC dc = GetDC(window);
        if (dc == nullptr)
        {
            return false;
        }

        const int copiedLines = StretchDIBits(dc, 0, 0, width, height, 0, 0, width, height,
            s_pixels.data(), &info, DIB_RGB_COLORS, SRCCOPY);
        ReleaseDC(window, dc);
        return copiedLines > 0;
    }
}
#endif
