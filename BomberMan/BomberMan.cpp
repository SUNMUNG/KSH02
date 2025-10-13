#include <windows.h>
#include <gdiplus.h>
#include <stdio.h> 
#include "GameManager.h"
#include "MapManager.h" 

// GDI+ 사용을 위해 네임스페이스 선언
using namespace Gdiplus;

// GDI+ 토큰
ULONG_PTR gdiplusToken;

// 게임 매니저 인스턴스
GameManager gameManager;
HWND g_hWnd; // 메인 윈도우 핸들

LRESULT WINAPI WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    // 1. GDI+ 초기화
    GdiplusStartupInput gdiplusStartupInput;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    // 2. 윈도우 클래스 등록 (생략)
    WNDCLASSEX wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = L"BomberManGame";
    wcex.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassEx(&wcex))
        return FALSE;

    // 3. 윈도우 생성 (생략)
    const int MAP_PIXEL_WIDTH = MapManager::MapSize * MapManager::TileSize;
    const int MAP_PIXEL_HEIGHT = MapManager::MapSize * MapManager::TileSize + 100;

    RECT rect = { 0, 0, MAP_PIXEL_WIDTH, MAP_PIXEL_HEIGHT };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    g_hWnd = CreateWindow(L"BomberManGame", L"BOMBER MAN", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, rect.right - rect.left, rect.bottom - rect.top,
        NULL, NULL, hInstance, NULL);

    if (!g_hWnd)
        return FALSE;

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    // 4. 타이머 설정
    SetTimer(g_hWnd, 1, 16, NULL); // 약 60FPS

    // 5. 메시지 루프
    MSG msg;
    // GameManager의 상태가 Exit이 아닐 때만 루프를 유지
    while (GetMessage(&msg, NULL, 0, 0) && gameManager.IsRunning())
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);

        // 상태가 Exit으로 바뀌면 루프를 강제 종료
        if (gameManager.GetCurrentState() == GameState::Exit) {
            PostQuitMessage(0);
        }
    }

    // 6. GDI+ 종료
    GdiplusShutdown(gdiplusToken);

    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_TIMER:
        // 타이머 메시지가 발생할 때마다 게임 로직 업데이트
        gameManager.Update(0.016);
        // 화면 갱신 요청
        InvalidateRect(hWnd, NULL, FALSE);
        break;

    case WM_KEYDOWN:
        // 키보드 입력 처리
        gameManager.HandleInput((int)wParam);
        break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT clientRect;
        GetClientRect(hWnd, &clientRect);
        int width = clientRect.right - clientRect.left;
        int height = clientRect.bottom - clientRect.top;

        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP hBitmap = CreateCompatibleBitmap(hdc, width, height);
        HBITMAP hOldBitmap = (HBITMAP)SelectObject(memDC, hBitmap);

        Graphics graphics(memDC);
        graphics.Clear(Color(255, 255, 255));

        //  GDI+ 렌더링 함수 호출
        gameManager.Render(memDC, width, height);

        BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

        SelectObject(memDC, hOldBitmap);
        DeleteObject(hBitmap);
        DeleteDC(memDC);

        EndPaint(hWnd, &ps);
    }
    break;

    case WM_DESTROY:
        KillTimer(hWnd, 1);
        PostQuitMessage(0);
        break;
    case WM_SIZING:
    case WM_SIZE:
        return TRUE;

    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}