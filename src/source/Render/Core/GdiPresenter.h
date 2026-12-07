#pragma once

#ifdef _WIN32
#include <windows.h>

namespace Render::Present::Gdi
{
    // Copia el cuadro ya dibujado a la ventana con GDI, en lugar de SDL_GL_SwapWindow.
    // Para drivers cuya presentacion en ventana sale negra (R7 M260 con AMD 15.201).
    // Devuelve false si no pudo: quien llama presenta por la via normal.
    bool PresentBackBuffer(HWND window);
}
#endif
