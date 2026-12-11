#include <windows.h>
#include <string>
#include "BookController.h"
// 1. Define Control IDs (like HTML element IDs)
#define ID_TITLE 101
#define ID_AUTHOR 102
#define ID_ISBN 103
#define ID_ADD 104
#define ID_UPDATE 105
#define ID_DELETE 106
#define ID_LIST 107
// 2. Instantiate your Controller
BookController bookController;
// --- VIEW HELPER FUNCTIONS ---
// Reads text from an input box
std::wstring GetInput(HWND hWnd, int controlId) {
	HWND hCtrl = GetDlgItem(hWnd, controlId);
	int len = GetWindowTextLengthW(hCtrl);
	if (len == 0) return L"";
	std::wstring text(len + 1, L'\0');
	GetWindowTextW(hCtrl, &text[0], len + 1);
	text.resize(len);
	return text;
}
// Clears all text boxes
void ClearFields(HWND hWnd) {
	SetDlgItemTextW(hWnd, ID_TITLE, L"");
	SetDlgItemTextW(hWnd, ID_AUTHOR, L"");
	SetDlgItemTextW(hWnd, ID_ISBN, L"");
}
// Re-renders the ListBox from bookController.index()
void RefreshList(HWND hWnd) {
	HWND hList = GetDlgItem(hWnd, ID_LIST);
	SendMessageW(hList, LB_RESETCONTENT, 0, 0);
	for (const auto& book : bookController.index()) {
		std::wstring row = book.title + L" | " + book.author + L" | ISBN: " + book.isbn;
		SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)row.c_str());
	}
}
// Draws all labels, text boxes, buttons, and the list (your HTML form)
void CreateControls(HWND hWnd) {
	// Title
	CreateWindowW(L"STATIC", L"Title:", WS_VISIBLE | WS_CHILD, 20, 20, 60, 20, hWnd,
		NULL, NULL, NULL);
	CreateWindowW(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER |
		ES_AUTOHSCROLL, 90, 20, 250, 22, hWnd, (HMENU)ID_TITLE, NULL, NULL);
	// Author
	CreateWindowW(L"STATIC", L"Author:", WS_VISIBLE | WS_CHILD, 20, 55, 60, 20, hWnd,
		NULL, NULL, NULL);
	CreateWindowW(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER |
		ES_AUTOHSCROLL, 90, 55, 250, 22, hWnd, (HMENU)ID_AUTHOR, NULL, NULL);
	// ISBN
	CreateWindowW(L"STATIC", L"ISBN:", WS_VISIBLE | WS_CHILD, 20, 90, 60, 20, hWnd,
		NULL, NULL, NULL);
	CreateWindowW(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER |
		ES_AUTOHSCROLL, 90, 90, 250, 22, hWnd, (HMENU)ID_ISBN, NULL, NULL);
	// CRUD Buttons
	CreateWindowW(L"BUTTON", L"Add Book", WS_VISIBLE | WS_CHILD, 90, 125, 80, 28,
		hWnd, (HMENU)ID_ADD, NULL, NULL);
	CreateWindowW(L"BUTTON", L"Update", WS_VISIBLE | WS_CHILD, 175, 125, 80, 28,
		hWnd, (HMENU)ID_UPDATE, NULL, NULL);
	CreateWindowW(L"BUTTON", L"Delete", WS_VISIBLE | WS_CHILD, 260, 125, 80, 28,
		hWnd, (HMENU)ID_DELETE, NULL, NULL);
	// Book List Display
	CreateWindowW(L"LISTBOX", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | LBS_NOTIFY |
		WS_VSCROLL, 20, 170, 440, 200, hWnd, (HMENU)ID_LIST, NULL, NULL);
}
// --- ROUTER (Window Procedure) ---
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM
	lParam) {
	switch (message) {
	case WM_CREATE:
		CreateControls(hWnd);
		return 0;
	case WM_COMMAND: {
		int wmId = LOWORD(wParam);
		int wmEvent = HIWORD(wParam);
		// When user clicks a row in the ListBox, populate the input boxes for easy editing
		if (wmId == ID_LIST && wmEvent == LBN_SELCHANGE) {
			int selected = (int)SendDlgItemMessageW(hWnd, ID_LIST, LB_GETCURSEL, 0, 0);
			const auto& books = bookController.index();
			if (selected >= 0 && selected < static_cast<int>(books.size())) {
				SetDlgItemTextW(hWnd, ID_TITLE, books[selected].title.c_str());
				SetDlgItemTextW(hWnd, ID_AUTHOR, books[selected].author.c_str());
				SetDlgItemTextW(hWnd, ID_ISBN, books[selected].isbn.c_str());
			}
			break;
		}
		switch (wmId) {
		case ID_ADD: {
			if (!bookController.store(GetInput(hWnd, ID_TITLE), GetInput(hWnd, ID_AUTHOR),
				GetInput(hWnd, ID_ISBN))) {
				MessageBoxW(hWnd, L"Please fill in all fields.", L"Warning", MB_OK |
					MB_ICONWARNING);
				break;
			}
			ClearFields(hWnd);
			RefreshList(hWnd);
			break;
		}
		case ID_UPDATE: {
			int selected = (int)SendDlgItemMessageW(hWnd, ID_LIST, LB_GETCURSEL, 0, 0);
			if (!bookController.update(selected, GetInput(hWnd, ID_TITLE), GetInput(hWnd,
				ID_AUTHOR), GetInput(hWnd, ID_ISBN))) {
				MessageBoxW(hWnd, L"Select a book and fill in all fields.", L"Warning", MB_OK |
					MB_ICONWARNING);
				break;
			}
			ClearFields(hWnd);
			RefreshList(hWnd);
			break;
		}
		case ID_DELETE: {
			int selected = (int)SendDlgItemMessageW(hWnd, ID_LIST, LB_GETCURSEL, 0, 0);
			if (!bookController.destroy(selected)) {
				MessageBoxW(hWnd, L"Please select a book to delete.", L"Warning", MB_OK |
					MB_ICONWARNING);
				break;
			}
			ClearFields(hWnd);
			RefreshList(hWnd);
			break;
		}
		}
		return 0;
	}
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProc(hWnd, message, wParam, lParam);
}
// --- APPLICATION ENTRY POINT (Starts the Window) ---
int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
	WNDCLASSW wc = {};
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = L"BookManagerWindow";
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	RegisterClassW(&wc);
	HWND hWnd = CreateWindowW(
		L"BookManagerWindow", L"Library Manager (MVC)",
		WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 500, 440,
		NULL, NULL, hInstance, NULL
	);
	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);
	MSG msg = {};
	while (GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	return 0;
}