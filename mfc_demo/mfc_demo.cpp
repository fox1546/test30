// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"
#include <Richedit.h>
#include <Commdlg.h>
#include <tchar.h>

#define CFE_COLOR 0x40000000

#define MAX_LOADSTRING 100

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

HWND g_hRichEdit = NULL;
HWND g_hFontCombo = NULL;
HWND g_hSizeCombo = NULL;
HWND g_hColorButton = NULL;

ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    WordEditorDlgProc(HWND, UINT, WPARAM, LPARAM);

void InitRichEdit();
void InitFontCombo(HWND hCombo);
void InitSizeCombo(HWND hCombo);
void SetRichEditFont(HWND hRichEdit, LPCWSTR lpszFontName, int nSize, COLORREF crColor);
void GetCurrentFontInfo(HWND hRichEdit, WCHAR* szFontName, int* pnSize, COLORREF* pcrColor);
BOOL SaveRichEditToRTF(HWND hRichEdit, LPCWSTR lpszFileName);
int CALLBACK EnumFontsCallback(ENUMLOGFONTEX* lpelfe, NEWTEXTMETRICEX* lpntme, DWORD FontType, LPARAM lParam);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    InitRichEdit();

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    DialogBox(hInstance, MAKEINTRESOURCE(IDD_WORDEDITOR_DIALOG), NULL, WordEditorDlgProc);

    return (int)0;
}

void InitRichEdit()
{
    LoadLibrary(L"riched20.dll");
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        switch (wmId)
        {
        case IDM_ABOUT:
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            break;
        case IDM_EXIT:
            DestroyWindow(hWnd);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        EndPaint(hWnd, &ps);
    }
    break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK WordEditorDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_INITDIALOG:
    {
        g_hRichEdit = GetDlgItem(hDlg, IDC_RICHEDIT);
        g_hFontCombo = GetDlgItem(hDlg, IDC_FONT_COMBO);
        g_hSizeCombo = GetDlgItem(hDlg, IDC_SIZE_COMBO);
        g_hColorButton = GetDlgItem(hDlg, IDC_COLOR_BUTTON);

        InitFontCombo(g_hFontCombo);
        InitSizeCombo(g_hSizeCombo);

        SendMessage(g_hRichEdit, EM_SETOPTIONS, ECO_AUTOWORDSELECTION, ECO_AUTOWORDSELECTION);
        SendMessage(g_hRichEdit, EM_SETOPTIONS, ECO_NOHIDESEL, ECO_NOHIDESEL);

        WCHAR szFontName[LF_FACESIZE] = { 0 };
        int nSize = 0;
        COLORREF crColor = RGB(0, 0, 0);
        GetCurrentFontInfo(g_hRichEdit, szFontName, &nSize, &crColor);

        int nIndex = (int)SendMessage(g_hFontCombo, CB_FINDSTRINGEXACT, -1, (LPARAM)szFontName);
        if (nIndex != CB_ERR)
        {
            SendMessage(g_hFontCombo, CB_SETCURSEL, nIndex, 0);
        }

        WCHAR szSize[32];
        swprintf_s(szSize, L"%d", nSize);
        nIndex = (int)SendMessage(g_hSizeCombo, CB_FINDSTRINGEXACT, -1, (LPARAM)szSize);
        if (nIndex != CB_ERR)
        {
            SendMessage(g_hSizeCombo, CB_SETCURSEL, nIndex, 0);
        }

        return (INT_PTR)TRUE;
    }

    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        int wmEvent = HIWORD(wParam);

        switch (wmId)
        {
        case IDC_FONT_COMBO:
            if (wmEvent == CBN_SELCHANGE)
            {
                WCHAR szFontName[LF_FACESIZE] = { 0 };
                int nSel = SendMessage(g_hFontCombo, CB_GETCURSEL, 0, 0);
                if (nSel != CB_ERR)
                {
                    SendMessage(g_hFontCombo, CB_GETLBTEXT, nSel, (LPARAM)szFontName);

                    WCHAR szSize[32] = { 0 };
                    int nSizeSel = (int)SendMessage(g_hSizeCombo, CB_GETCURSEL, 0, 0);
                    int nSize = 12;
                    if (nSizeSel != CB_ERR)
                    {
                        SendMessage(g_hSizeCombo, CB_GETLBTEXT, nSizeSel, (LPARAM)szSize);
                        nSize = _wtoi(szSize);
                    }

                    COLORREF crColor = RGB(0, 0, 0);
                    int nStart = 0, nEnd = 0;
                    SendMessage(g_hRichEdit, EM_GETSEL, (WPARAM)&nStart, (LPARAM)&nEnd);
                    if (nStart != nEnd)
                    {
                        CHARFORMAT2 cf;
                        ZeroMemory(&cf, sizeof(cf));
                        cf.cbSize = sizeof(CHARFORMAT2);
                        SendMessage(g_hRichEdit, EM_GETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
                        if (cf.dwEffects & CFE_COLOR)
                        {
                            crColor = cf.crTextColor;
                        }
                    }

                    SetRichEditFont(g_hRichEdit, szFontName, nSize, crColor);
                }
            }
            break;

        case IDC_SIZE_COMBO:
            if (wmEvent == CBN_SELCHANGE)
            {
                WCHAR szSize[32] = { 0 };
                int nSel = (int)SendMessage(g_hSizeCombo, CB_GETCURSEL, 0, 0);
                if (nSel != CB_ERR)
                {
                    SendMessage(g_hSizeCombo, CB_GETLBTEXT, nSel, (LPARAM)szSize);
                    int nSize = _wtoi(szSize);

                    WCHAR szFontName[LF_FACESIZE] = { 0 };
                    int nFontSel = (int)SendMessage(g_hFontCombo, CB_GETCURSEL, 0, 0);
                    if (nFontSel != CB_ERR)
                    {
                        SendMessage(g_hFontCombo, CB_GETLBTEXT, nFontSel, (LPARAM)szFontName);
                    }

                    COLORREF crColor = RGB(0, 0, 0);
                    int nStart = 0, nEnd = 0;
                    SendMessage(g_hRichEdit, EM_GETSEL, (WPARAM)&nStart, (LPARAM)&nEnd);
                    if (nStart != nEnd)
                    {
                        CHARFORMAT2 cf;
                        ZeroMemory(&cf, sizeof(cf));
                        cf.cbSize = sizeof(CHARFORMAT2);
                        SendMessage(g_hRichEdit, EM_GETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
                        if (cf.dwEffects & CFE_COLOR)
                        {
                            crColor = cf.crTextColor;
                        }
                    }

                    SetRichEditFont(g_hRichEdit, szFontName, nSize, crColor);
                }
            }
            break;

        case IDC_COLOR_BUTTON:
        {
            CHOOSECOLOR cc = { 0 };
            cc.lStructSize = sizeof(CHOOSECOLOR);
            cc.hwndOwner = hDlg;
            cc.Flags = CC_FULLOPEN | CC_RGBINIT;

            static COLORREF custColors[16] = { 0 };
            cc.lpCustColors = custColors;

            COLORREF crCurrent = RGB(0, 0, 0);
            int nStart = 0, nEnd = 0;
            SendMessage(g_hRichEdit, EM_GETSEL, (WPARAM)&nStart, (LPARAM)&nEnd);
            if (nStart != nEnd)
            {
                CHARFORMAT2 cf;
                ZeroMemory(&cf, sizeof(cf));
                cf.cbSize = sizeof(CHARFORMAT2);
                SendMessage(g_hRichEdit, EM_GETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
                if (cf.dwEffects & CFE_COLOR)
                {
                    crCurrent = cf.crTextColor;
                }
            }
            cc.rgbResult = crCurrent;

            if (ChooseColor(&cc))
            {
                WCHAR szFontName[LF_FACESIZE] = { 0 };
                int nSize = 12;

                int nFontSel = SendMessage(g_hFontCombo, CB_GETCURSEL, 0, 0);
                if (nFontSel != CB_ERR)
                {
                    SendMessage(g_hFontCombo, CB_GETLBTEXT, nFontSel, (LPARAM)szFontName);
                }

                WCHAR szSize[32] = { 0 };
                int nSizeSel = SendMessage(g_hSizeCombo, CB_GETCURSEL, 0, 0);
                if (nSizeSel != CB_ERR)
                {
                    SendMessage(g_hSizeCombo, CB_GETLBTEXT, nSizeSel, (LPARAM)szSize);
                    nSize = _wtoi(szSize);
                }

                SetRichEditFont(g_hRichEdit, szFontName, nSize, cc.rgbResult);
            }
        }
        break;

        case IDC_SAVE_BUTTON:
        {
            OPENFILENAME ofn;
            ZeroMemory(&ofn, sizeof(ofn));
            WCHAR szFileName[MAX_PATH] = { 0 };

            ofn.lStructSize = sizeof(OPENFILENAME);
            ofn.hwndOwner = hDlg;
            ofn.lpstrFile = szFileName;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrFilter = L"Word文档 (*.doc)\0*.doc\0RTF文档 (*.rtf)\0*.rtf\0所有文件 (*.*)\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.lpstrFileTitle = NULL;
            ofn.nMaxFileTitle = 0;
            ofn.lpstrInitialDir = NULL;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;

            if (GetSaveFileName(&ofn))
            {
                if (SaveRichEditToRTF(g_hRichEdit, szFileName))
                {
                    MessageBox(hDlg, L"保存成功！", L"提示", MB_OK | MB_ICONINFORMATION);
                }
                else
                {
                    MessageBox(hDlg, L"保存失败！", L"错误", MB_OK | MB_ICONERROR);
                }
            }
        }
        break;

        case IDCANCEL:
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }
    }
    break;

    default:
        return (INT_PTR)FALSE;
    }
    return (INT_PTR)FALSE;
}

void InitFontCombo(HWND hCombo)
{
    HDC hDC = GetDC(NULL);
    LOGFONT lf = { 0 };
    lf.lfCharSet = DEFAULT_CHARSET;
    EnumFontFamiliesEx(hDC, &lf, (FONTENUMPROC)EnumFontsCallback, (LPARAM)hCombo, 0);
    ReleaseDC(NULL, hDC);
}

void InitSizeCombo(HWND hCombo)
{
    int sizes[] = { 8, 9, 10, 11, 12, 14, 16, 18, 20, 22, 24, 26, 28, 36, 48, 72 };
    for (int i = 0; i < sizeof(sizes) / sizeof(int); i++)
    {
        WCHAR szSize[32];
        swprintf_s(szSize, L"%d", sizes[i]);
        SendMessage(hCombo, CB_ADDSTRING, 0, (LPARAM)szSize);
    }
    SendMessage(hCombo, CB_SETCURSEL, 4, 0);
}

void SetRichEditFont(HWND hRichEdit, LPCWSTR lpszFontName, int nSize, COLORREF crColor)
{
    CHARFORMAT2 cf;
    ZeroMemory(&cf, sizeof(cf));
    cf.cbSize = sizeof(CHARFORMAT2);
    cf.dwMask = CFM_FACE | CFM_SIZE | CFM_COLOR;
    cf.yHeight = nSize * 20;
    wcscpy_s(cf.szFaceName, lpszFontName);
    cf.crTextColor = crColor;

    SendMessage(hRichEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
}

void GetCurrentFontInfo(HWND hRichEdit, WCHAR* szFontName, int* pnSize, COLORREF* pcrColor)
{
    CHARFORMAT2 cf;
    ZeroMemory(&cf, sizeof(cf));
    cf.cbSize = sizeof(CHARFORMAT2);
    SendMessage(hRichEdit, EM_GETCHARFORMAT, SCF_DEFAULT, (LPARAM)&cf);

    if (cf.dwMask & CFM_FACE)
    {
        wcscpy_s(szFontName, LF_FACESIZE, cf.szFaceName);
    }
    else
    {
        wcscpy_s(szFontName, LF_FACESIZE, L"微软雅黑");
    }

    if (cf.dwMask & CFM_SIZE)
    {
        *pnSize = cf.yHeight / 20;
    }
    else
    {
        *pnSize = 12;
    }

    if (cf.dwMask & CFM_COLOR)
    {
        *pcrColor = cf.crTextColor;
    }
    else
    {
        *pcrColor = RGB(0, 0, 0);
    }
}

BOOL SaveRichEditToRTF(HWND hRichEdit, LPCWSTR lpszFileName)
{
    // 先获取所需的缓冲区大小
    DWORD dwRTFLength = (DWORD)SendMessage(hRichEdit, EM_GETTEXTRANGE, 0, 0);
    if (dwRTFLength == 0)
    {
        return FALSE;
    }

    // 分配足够大的缓冲区
    LPTSTR lpRTF = new TCHAR[dwRTFLength + 1];
    if (lpRTF == NULL)
    {
        return FALSE;
    }

    // 获取RTF内容
    TEXTRANGE tr;
    ZeroMemory(&tr, sizeof(tr));
    tr.chrg.cpMin = 0;
    tr.chrg.cpMax = -1;
    tr.lpstrText = lpRTF;

    dwRTFLength = (DWORD)SendMessage(hRichEdit, EM_GETTEXTRANGE, 0, (LPARAM)&tr);
    if (dwRTFLength == 0)
    {
        delete[] lpRTF;
        return FALSE;
    }

    // 创建或打开文件
    HANDLE hFile = CreateFile(lpszFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
    {
        delete[] lpRTF;
        return FALSE;
    }

    // 写入文件
    DWORD dwWritten = 0;
    BOOL bSuccess = WriteFile(hFile, lpRTF, dwRTFLength * sizeof(TCHAR), &dwWritten, NULL);
    CloseHandle(hFile);

    // 清理内存
    delete[] lpRTF;

    // 检查写入是否成功
    return bSuccess && (dwWritten == dwRTFLength * sizeof(TCHAR));
}

int CALLBACK EnumFontsCallback(ENUMLOGFONTEX* lpelfe, NEWTEXTMETRICEX* lpntme, DWORD FontType, LPARAM lParam)
{
    HWND hCombo = (HWND)lParam;
    SendMessage(hCombo, CB_ADDSTRING, 0, (LPARAM)lpelfe->elfLogFont.lfFaceName);
    return 1;
}
