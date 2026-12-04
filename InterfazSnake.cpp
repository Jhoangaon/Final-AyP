#include <windows.h>
#include <vector>
#include <string>
#include <fstream>
#include <optional>

// ============================================
// CONFIGURACION DEL TABLERO
// ============================================
const int ANCHO_VENTANA = 805;
const int ALTO_VENTANA = 605;
const int TAM_CASILLA = 30;
const int COLUMNAS = 25;
const int FILAS = 16;
const int INICIO_X = 20;
const int INICIO_Y = 70;
const int ANCHO_TABLERO = COLUMNAS * TAM_CASILLA;
const int ALTO_TABLERO = FILAS * TAM_CASILLA;

enum class EstadoJuego {
    Inicio,
    Jugando,
    GameOver
};

struct Punto {
    int x;
    int y;
};

struct DatosJuego {
    EstadoJuego estado = EstadoJuego::Inicio;
    std::vector<Punto> serpiente;
    Punto comida{12, 8};
    int puntuacion = 0;
};

DatosJuego g_datos;
std::string g_rutaEstado;

// ============================================
// LECTURA DE ESTADO DESDE PYTHON (estado.txt)
// ============================================
void leerEstadoDesdeArchivo() {
    std::ifstream archivo(g_rutaEstado);
    if (!archivo.is_open()) return;

    std::string estadoStr, puntajeStr;
    if (!std::getline(archivo, estadoStr) || !std::getline(archivo, puntajeStr)) return;

    if (!estadoStr.empty() && estadoStr.back() == '\r') estadoStr.pop_back();
    if (!puntajeStr.empty() && puntajeStr.back() == '\r') puntajeStr.pop_back();

    if (estadoStr == "GAME_OVER") {
        g_datos.estado = EstadoJuego::GameOver;
    } else if (estadoStr == "JUGANDO") {
        g_datos.estado = EstadoJuego::Jugando;
    } else {
        g_datos.estado = EstadoJuego::Inicio;
    }

    try {
        g_datos.puntuacion = std::stoi(puntajeStr);
    } catch (...) {
        g_datos.puntuacion = 0;
    }

    std::vector<Punto> cuerpo;
    std::optional<Punto> cabeza;
    std::string linea;
    int y = 0;

    while (std::getline(archivo, linea) && y < FILAS) {
        if (!linea.empty() && linea.back() == '\r') linea.pop_back();
        for (int x = 0; x < (int)linea.size() && x < COLUMNAS; ++x) {
            if (linea[x] == '3') {
                cabeza = Punto{x, y};
            } else if (linea[x] == '1') {
                cuerpo.push_back(Punto{x, y});
            } else if (linea[x] == '2') {
                g_datos.comida = Punto{x, y};
            }
        }
        y++;
    }

    g_datos.serpiente.clear();
    if (cabeza.has_value()) {
        g_datos.serpiente.push_back(*cabeza);
    }
    for (const auto& seg : cuerpo) {
        g_datos.serpiente.push_back(seg);
    }
}

// ============================================
// RENDERIZADO GRAFICO CON DOBLE BUFFER
// ============================================
void dibujarJuego(HDC hdc, RECT cliente) {
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, cliente.right, cliente.bottom);
    HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

    // 1. Fondo verde principal
    HBRUSH brochaFondo = CreateSolidBrush(RGB(80, 170, 80));
    FillRect(memDC, &cliente, brochaFondo);
    DeleteObject(brochaFondo);

    SetBkMode(memDC, TRANSPARENT);

    // 2. Titulo superior izquierdo
    HFONT fuenteTitulo = CreateFontA(30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial");
    HFONT oldFont = (HFONT)SelectObject(memDC, fuenteTitulo);
    SetTextColor(memDC, RGB(255, 255, 255));
    TextOutA(memDC, 20, 18, "SNAKE GAME", 10);

    // 3. Panel y texto del marcador superior derecho
    HBRUSH brochaPanel = CreateSolidBrush(RGB(20, 80, 30));
    HPEN plumaBlanca = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    HBRUSH oldBrush = (HBRUSH)SelectObject(memDC, brochaPanel);
    HPEN oldPen = (HPEN)SelectObject(memDC, plumaBlanca);

    Rectangle(memDC, 595, 12, 770, 56);

    HFONT fuenteMarcador = CreateFontA(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial");
    SelectObject(memDC, fuenteMarcador);
    std::string txtPuntos = "PUNTOS: " + std::to_string(g_datos.puntuacion);
    TextOutA(memDC, 612, 23, txtPuntos.c_str(), (int)txtPuntos.size());

    // 4. Cuadricula del tablero
    HPEN plumaGrid = CreatePen(PS_SOLID, 1, RGB(50, 130, 50));
    SelectObject(memDC, plumaGrid);

    for (int x = 0; x <= COLUMNAS; ++x) {
        int px = INICIO_X + x * TAM_CASILLA;
        MoveToEx(memDC, px, INICIO_Y, NULL);
        LineTo(memDC, px, INICIO_Y + ALTO_TABLERO);
    }
    for (int y = 0; y <= FILAS; ++y) {
        int py = INICIO_Y + y * TAM_CASILLA;
        MoveToEx(memDC, INICIO_X, py, NULL);
        LineTo(memDC, INICIO_X + ANCHO_TABLERO, py);
    }
    DeleteObject(plumaGrid);

    // 5. Marco exterior oscuro del tablero
    HPEN plumaMarco = CreatePen(PS_SOLID, 3, RGB(20, 80, 30));
    HBRUSH brochaVacia = (HBRUSH)GetStockObject(NULL_BRUSH);
    SelectObject(memDC, plumaMarco);
    SelectObject(memDC, brochaVacia);
    Rectangle(memDC, INICIO_X, INICIO_Y, INICIO_X + ANCHO_TABLERO, INICIO_Y + ALTO_TABLERO);
    DeleteObject(plumaMarco);

    // 6. Dibujar Comida y Serpiente
    if (g_datos.estado == EstadoJuego::Jugando || g_datos.estado == EstadoJuego::GameOver) {
        // Comida roja redondeada
        HBRUSH brochaComida = CreateSolidBrush(RGB(230, 35, 35));
        HPEN plumaComida = CreatePen(PS_SOLID, 1, RGB(150, 15, 15));
        SelectObject(memDC, brochaComida);
        SelectObject(memDC, plumaComida);

        int cx = INICIO_X + g_datos.comida.x * TAM_CASILLA + 5;
        int cy = INICIO_Y + g_datos.comida.y * TAM_CASILLA + 5;
        Ellipse(memDC, cx, cy, cx + TAM_CASILLA - 10, cy + TAM_CASILLA - 10);

        DeleteObject(brochaComida);
        DeleteObject(plumaComida);

        // Segmentos de la serpiente azul
        HBRUSH brochaCabeza = CreateSolidBrush(RGB(0, 70, 230));
        HBRUSH brochaCuerpo = CreateSolidBrush(RGB(35, 110, 245));
        HPEN plumaSerp = CreatePen(PS_SOLID, 1, RGB(15, 45, 150));
        SelectObject(memDC, plumaSerp);

        for (size_t i = 0; i < g_datos.serpiente.size(); ++i) {
            SelectObject(memDC, (i == 0) ? brochaCabeza : brochaCuerpo);
            int sx = INICIO_X + g_datos.serpiente[i].x * TAM_CASILLA + 1;
            int sy = INICIO_Y + g_datos.serpiente[i].y * TAM_CASILLA + 1;
            RoundRect(memDC, sx, sy, sx + TAM_CASILLA - 2, sy + TAM_CASILLA - 2, 6, 6);
        }

        DeleteObject(brochaCabeza);
        DeleteObject(brochaCuerpo);
        DeleteObject(plumaSerp);
    }

    // 7. Carteles de Inicio / Game Over
    if (g_datos.estado == EstadoJuego::Inicio || g_datos.estado == EstadoJuego::GameOver) {
        SelectObject(memDC, brochaPanel);
        SelectObject(memDC, plumaBlanca);
        Rectangle(memDC, 145, 245, 645, 355);

        RECT rectPanel{145, 245, 645, 355};

        if (g_datos.estado == EstadoJuego::Inicio) {
            SelectObject(memDC, fuenteMarcador);
            SetTextColor(memDC, RGB(255, 255, 255));
            DrawTextA(memDC, "PRESIONA UNA TECLA EN JAVA PARA COMENZAR", -1, &rectPanel,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else {
            HFONT fuenteGO = CreateFontA(38, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial");
            SelectObject(memDC, fuenteGO);
            SetTextColor(memDC, RGB(255, 80, 80));
            RECT rTop{145, 255, 645, 305};
            DrawTextA(memDC, "GAME OVER", -1, &rTop, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            SelectObject(memDC, fuenteMarcador);
            SetTextColor(memDC, RGB(255, 255, 255));
            RECT rBot{145, 305, 645, 345};
            DrawTextA(memDC, "PRESIONA 'R' EN JAVA PARA REINICIAR", -1, &rBot, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            DeleteObject(fuenteGO);
        }
    }

    // Volcar memoria a pantalla sin parpadeo
    BitBlt(hdc, 0, 0, cliente.right, cliente.bottom, memDC, 0, 0, SRCCOPY);

    SelectObject(memDC, oldFont);
    SelectObject(memDC, oldBrush);
    SelectObject(memDC, oldPen);
    SelectObject(memDC, oldBitmap);
    DeleteObject(fuenteTitulo);
    DeleteObject(fuenteMarcador);
    DeleteObject(brochaPanel);
    DeleteObject(plumaBlanca);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_TIMER:
            leerEstadoDesdeArchivo();
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT cliente;
            GetClientRect(hwnd, &cliente);
            dibujarJuego(hdc, cliente);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    char rutaExe[MAX_PATH];
    GetModuleFileNameA(NULL, rutaExe, MAX_PATH);
    std::string dirBase(rutaExe);
    dirBase = dirBase.substr(0, dirBase.find_last_of("\\/"));
    g_rutaEstado = dirBase + "\\estado.txt";

    const char CLASS_NAME[] = "SnakeWin32Class";
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    RegisterClassA(&wc);

    RECT wr = {0, 0, ANCHO_VENTANA, ALTO_VENTANA};
    AdjustWindowRect(&wr, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

    HWND hwnd = CreateWindowExA(
        0, CLASS_NAME, "Snake - C++",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        40, 80, wr.right - wr.left, wr.bottom - wr.top,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) return 0;

    ShowWindow(hwnd, nCmdShow);
    SetTimer(hwnd, 1, 25, NULL); // Actualiza a ~40 FPS

    MSG msg = {};
    while (GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return 0;
}