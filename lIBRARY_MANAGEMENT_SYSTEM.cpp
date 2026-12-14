#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cwctype>

#include "BookController.h"
#include "AdminController.h"
#include "StudentController.h"
#include "TransactionController.h"

#pragma comment(lib, "comctl32.lib")

// Control IDs
#define ID_TAB 100

// Books Tab (101 - 107)
#define ID_TITLE  101
#define ID_AUTHOR 102
#define ID_ISBN   103
#define ID_ADD    104
#define ID_UPDATE 105
#define ID_DELETE 106
#define ID_LIST   107

// Admin Tab (201 - 206)
#define ID_ADM_NAME   201
#define ID_ADM_POS    202
#define ID_ADM_ADD    203
#define ID_ADM_UPDATE 204
#define ID_ADM_DELETE 205
#define ID_ADM_LIST   206

// Student Tab (301 - 308)
#define ID_STU_NAME   301
#define ID_STU_COURSE 302
#define ID_STU_YEAR   303
#define ID_STU_DEPT   304
#define ID_STU_ADD    305
#define ID_STU_UPDATE 306
#define ID_STU_DELETE 307
#define ID_STU_LIST   308

// Transaction Tab (401 - 409)
#define ID_TRN_BOOK        401
#define ID_TRN_STU         402
#define ID_TRN_ADM         403
#define ID_TRN_BORROW_DATE 404
#define ID_TRN_RETURN_DATE 405
#define ID_TRN_BORROW      406
#define ID_TRN_RETURN      407
#define ID_TRN_DELETE      408
#define ID_TRN_LIST        409

// Controllers
BookController bookController;
AdminController adminController;
StudentController studentController;
TransactionController transactionController(bookController, studentController, adminController);

// Control groups per tab
std::vector<HWND> g_bookControls;
std::vector<HWND> g_adminControls;
std::vector<HWND> g_studentControls;
std::vector<HWND> g_transactionControls;

bool g_isFiltering = false;

// --- VIEW & DATE PICKER HELPERS ---

std::wstring GetInput(HWND hWnd, int controlId) {
	HWND hCtrl = GetDlgItem(hWnd, controlId);
	int len = GetWindowTextLengthW(hCtrl);
	if (len == 0) return L"";
	std::wstring text(len + 1, L'\0');
	GetWindowTextW(hCtrl, &text[0], len + 1);
	text.resize(len);
	return text;
}

std::wstring ExtractCode(const std::wstring& comboText) {
	size_t sep = comboText.find(L" | ");
	return (sep != std::wstring::npos) ? comboText.substr(0, sep) : comboText;
}

bool ContainsIgnoreCase(const std::wstring& text, const std::wstring& query) {
	if (query.empty()) return true;
	if (query.size() > text.size()) return false;
	for (size_t i = 0; i <= text.size() - query.size(); ++i) {
		bool match = true;
		for (size_t j = 0; j < query.size(); ++j) {
			if (towlower(text[i + j]) != towlower(query[j])) {
				match = false;
				break;
			}
		}
		if (match) return true;
	}
	return false;
}

// Reads the selected date from a Win32 DateTimePicker as "YYYY-MM-DD"
std::wstring GetDatePickerString(HWND hWnd, int controlId) {
	HWND hDtp = GetDlgItem(hWnd, controlId);
	SYSTEMTIME st = {};
	if (DateTime_GetSystemtime(hDtp, &st) == GDT_VALID) {
		wchar_t buf[16];
		swprintf_s(buf, L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
		return buf;
	}
	return L"";
}

void SetDatePickerToday(HWND hWnd, int controlId) {
	HWND hDtp = GetDlgItem(hWnd, controlId);
	SYSTEMTIME st = {};
	GetLocalTime(&st);
	DateTime_SetSystemtime(hDtp, GDT_VALID, &st);
}

void SetDatePickerFromString(HWND hWnd, int controlId, const std::wstring& dateStr) {
	int y = 0, m = 0, d = 0;
	if (swscanf_s(dateStr.c_str(), L"%d-%d-%d", &y, &m, &d) == 3 &&
		y > 0 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
		HWND hDtp = GetDlgItem(hWnd, controlId);
		SYSTEMTIME st = {};
		st.wYear = static_cast<WORD>(y);
		st.wMonth = static_cast<WORD>(m);
		st.wDay = static_cast<WORD>(d);
		DateTime_SetSystemtime(hDtp, GDT_VALID, &st);
	}
	else {
		SetDatePickerToday(hWnd, controlId);
	}
}

HWND AddControl(std::vector<HWND>& group, LPCWSTR className, LPCWSTR text, DWORD style,
	int x, int y, int w, int h, HWND parent, int id = 0) {
	HWND hCtrl = CreateWindowW(className, text, style, x, y, w, h, parent,
		id ? (HMENU)(INT_PTR)id : NULL, NULL, NULL);
	SendMessageW(hCtrl, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
	group.push_back(hCtrl);
	return hCtrl;
}

// --- SEARCHABLE DROPDOWN FILTERS ---

void FilterBookCombo(HWND hWnd, const std::wstring& filter, bool openDropdown = false) {
	HWND hCombo = GetDlgItem(hWnd, ID_TRN_BOOK);
	DWORD sel = (DWORD)SendMessageW(hCombo, CB_GETEDITSEL, 0, 0);
	g_isFiltering = true;
	SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
	for (const auto& book : bookController.index()) {
		std::wstring item = book.isbn + L" | " + book.title + L" (" + book.author + L")";
		if (ContainsIgnoreCase(item, filter)) {
			SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)item.c_str());
		}
	}
	SetWindowTextW(hCombo, filter.c_str());
	SendMessageW(hCombo, CB_SETEDITSEL, 0, MAKELPARAM(LOWORD(sel), HIWORD(sel)));
	if (openDropdown) {
		SendMessageW(hCombo, CB_SHOWDROPDOWN, TRUE, 0);
		SetCursor(LoadCursor(NULL, IDC_ARROW));
	}
	g_isFiltering = false;
}

void FilterStudentCombo(HWND hWnd, const std::wstring& filter, bool openDropdown = false) {
	HWND hCombo = GetDlgItem(hWnd, ID_TRN_STU);
	DWORD sel = (DWORD)SendMessageW(hCombo, CB_GETEDITSEL, 0, 0);
	g_isFiltering = true;
	SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
	for (const auto& student : studentController.index()) {
		std::wstring item = student.studentID + L" | " + student.fullName + L" (" + student.course + L")";
		if (ContainsIgnoreCase(item, filter)) {
			SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)item.c_str());
		}
	}
	SetWindowTextW(hCombo, filter.c_str());
	SendMessageW(hCombo, CB_SETEDITSEL, 0, MAKELPARAM(LOWORD(sel), HIWORD(sel)));
	if (openDropdown) {
		SendMessageW(hCombo, CB_SHOWDROPDOWN, TRUE, 0);
		SetCursor(LoadCursor(NULL, IDC_ARROW));
	}
	g_isFiltering = false;
}

void FilterAdminCombo(HWND hWnd, const std::wstring& filter, bool openDropdown = false) {
	HWND hCombo = GetDlgItem(hWnd, ID_TRN_ADM);
	DWORD sel = (DWORD)SendMessageW(hCombo, CB_GETEDITSEL, 0, 0);
	g_isFiltering = true;
	SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
	for (const auto& admin : adminController.index()) {
		std::wstring item = admin.adminID + L" | " + admin.fullName + L" (" + admin.position + L")";
		if (ContainsIgnoreCase(item, filter)) {
			SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)item.c_str());
		}
	}
	SetWindowTextW(hCombo, filter.c_str());
	SendMessageW(hCombo, CB_SETEDITSEL, 0, MAKELPARAM(LOWORD(sel), HIWORD(sel)));
	if (openDropdown) {
		SendMessageW(hCombo, CB_SHOWDROPDOWN, TRUE, 0);
		SetCursor(LoadCursor(NULL, IDC_ARROW));
	}
	g_isFiltering = false;
}

void RefreshTransactionDropdowns(HWND hWnd) {
	FilterBookCombo(hWnd, GetInput(hWnd, ID_TRN_BOOK), false);
	FilterStudentCombo(hWnd, GetInput(hWnd, ID_TRN_STU), false);
	FilterAdminCombo(hWnd, GetInput(hWnd, ID_TRN_ADM), false);
}

void SwitchTab(HWND hWnd, int tabIndex) {
	for (HWND h : g_bookControls)        ShowWindow(h, tabIndex == 0 ? SW_SHOW : SW_HIDE);
	for (HWND h : g_adminControls)       ShowWindow(h, tabIndex == 1 ? SW_SHOW : SW_HIDE);
	for (HWND h : g_studentControls)     ShowWindow(h, tabIndex == 2 ? SW_SHOW : SW_HIDE);
	for (HWND h : g_transactionControls) ShowWindow(h, tabIndex == 3 ? SW_SHOW : SW_HIDE);
	if (tabIndex == 3) RefreshTransactionDropdowns(hWnd);
}

// --- CLEAR & REFRESH HELPERS ---

void ClearBookFields(HWND hWnd) {
	SetDlgItemTextW(hWnd, ID_TITLE, L"");
	SetDlgItemTextW(hWnd, ID_AUTHOR, L"");
	SetDlgItemTextW(hWnd, ID_ISBN, L"");
}

void RefreshBookList(HWND hWnd) {
	HWND hList = GetDlgItem(hWnd, ID_LIST);
	SendMessageW(hList, LB_RESETCONTENT, 0, 0);
	for (const auto& book : bookController.index()) {
		std::wstring row = book.title + L"   |   Author: " + book.author + L"   |   ISBN: " + book.isbn;
		SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)row.c_str());
	}
	RefreshTransactionDropdowns(hWnd);
}

void ClearAdminFields(HWND hWnd) {
	SetDlgItemTextW(hWnd, ID_ADM_NAME, L"");
	SetDlgItemTextW(hWnd, ID_ADM_POS, L"");
}

void RefreshAdminList(HWND hWnd) {
	HWND hList = GetDlgItem(hWnd, ID_ADM_LIST);
	SendMessageW(hList, LB_RESETCONTENT, 0, 0);
	for (const auto& admin : adminController.index()) {
		std::wstring row = admin.adminID + L"   |   " + admin.fullName + L"   (" + admin.position + L")";
		SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)row.c_str());
	}
	RefreshTransactionDropdowns(hWnd);
}

void ClearStudentFields(HWND hWnd) {
	SetDlgItemTextW(hWnd, ID_STU_NAME, L"");
	SetDlgItemTextW(hWnd, ID_STU_COURSE, L"");
	SetDlgItemTextW(hWnd, ID_STU_YEAR, L"");
	SetDlgItemTextW(hWnd, ID_STU_DEPT, L"");
}

void RefreshStudentList(HWND hWnd) {
	HWND hList = GetDlgItem(hWnd, ID_STU_LIST);
	SendMessageW(hList, LB_RESETCONTENT, 0, 0);
	for (const auto& student : studentController.index()) {
		std::wstring row = student.studentID + L"   |   " + student.fullName + L"   |   " +
			student.course + L" - " + student.yearLevel + L"   (" + student.department + L")";
		SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)row.c_str());
	}
	RefreshTransactionDropdowns(hWnd);
}

void ClearTransactionFields(HWND hWnd) {
	FilterBookCombo(hWnd, L"", false);
	FilterStudentCombo(hWnd, L"", false);
	FilterAdminCombo(hWnd, L"", false);
	SetDatePickerToday(hWnd, ID_TRN_BORROW_DATE);
	SetDatePickerToday(hWnd, ID_TRN_RETURN_DATE);
}

void RefreshTransactionList(HWND hWnd) {
	HWND hList = GetDlgItem(hWnd, ID_TRN_LIST);
	SendMessageW(hList, LB_RESETCONTENT, 0, 0);

	for (const auto& trn : transactionController.index()) {
		std::wstring bookTitle = trn.bookISBN;
		for (const auto& b : bookController.index()) {
			if (b.isbn == trn.bookISBN) { bookTitle = b.title + L" [" + b.isbn + L"]"; break; }
		}

		std::wstring studentName = trn.studentID;
		for (const auto& s : studentController.index()) {
			if (s.studentID == trn.studentID) { studentName = s.fullName + L" (" + s.studentID + L")"; break; }
		}

		std::wstring returnInfo = trn.isReturned
			? (L"Returned: " + trn.returnDate)
			: L"Returned: Not yet [ACTIVE]";

		std::wstring row = trn.transactionID + L"   |   " + bookTitle + L"   |   " +
			studentName + L"   |   Admin: " + trn.adminID + L"   |   Borrowed: " +
			trn.borrowDate + L"   |   " + returnInfo;
		SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)row.c_str());
	}
}

// --- BUILD 720p UI (1280 x 720) ---

void CreateControls(HWND hWnd) {
	HWND hTab = CreateWindowW(WC_TABCONTROLW, L"", WS_CHILD | WS_CLIPSIBLINGS | WS_VISIBLE,
		15, 15, 1235, 650, hWnd, (HMENU)ID_TAB, NULL, NULL);
	SendMessageW(hTab, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

	TCITEMW tie = {};
	tie.mask = TCIF_TEXT;
	tie.pszText = (LPWSTR)L"Books";       TabCtrl_InsertItem(hTab, 0, &tie);
	tie.pszText = (LPWSTR)L"Admin";       TabCtrl_InsertItem(hTab, 1, &tie);
	tie.pszText = (LPWSTR)L"Student";     TabCtrl_InsertItem(hTab, 2, &tie);
	tie.pszText = (LPWSTR)L"Transaction"; TabCtrl_InsertItem(hTab, 3, &tie);

	// TAB 0: BOOKS
	AddControl(g_bookControls, L"STATIC", L"Title:", WS_VISIBLE | WS_CHILD, 40, 68, 90, 22, hWnd);
	AddControl(g_bookControls, L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 135, 65, 500, 26, hWnd, ID_TITLE);
	AddControl(g_bookControls, L"STATIC", L"Author:", WS_VISIBLE | WS_CHILD, 40, 108, 90, 22, hWnd);
	AddControl(g_bookControls, L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 135, 105, 500, 26, hWnd, ID_AUTHOR);
	AddControl(g_bookControls, L"STATIC", L"ISBN:", WS_VISIBLE | WS_CHILD, 40, 148, 90, 22, hWnd);
	AddControl(g_bookControls, L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 135, 145, 500, 26, hWnd, ID_ISBN);
	AddControl(g_bookControls, L"BUTTON", L"Add Book", WS_VISIBLE | WS_CHILD, 135, 188, 110, 32, hWnd, ID_ADD);
	AddControl(g_bookControls, L"BUTTON", L"Update", WS_VISIBLE | WS_CHILD, 255, 188, 110, 32, hWnd, ID_UPDATE);
	AddControl(g_bookControls, L"BUTTON", L"Delete", WS_VISIBLE | WS_CHILD, 375, 188, 110, 32, hWnd, ID_DELETE);
	AddControl(g_bookControls, L"LISTBOX", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL,
		40, 240, 1185, 405, hWnd, ID_LIST);

	// TAB 1: ADMIN
	AddControl(g_adminControls, L"STATIC", L"Full Name:", WS_CHILD, 40, 68, 95, 22, hWnd);
	AddControl(g_adminControls, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 140, 65, 500, 26, hWnd, ID_ADM_NAME);
	AddControl(g_adminControls, L"STATIC", L"Position:", WS_CHILD, 40, 108, 95, 22, hWnd);
	AddControl(g_adminControls, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 140, 105, 500, 26, hWnd, ID_ADM_POS);
	AddControl(g_adminControls, L"STATIC", L"(Admin ID auto-generates as ADM_001, ADM_002...)", WS_CHILD, 140, 142, 450, 22, hWnd);
	AddControl(g_adminControls, L"BUTTON", L"Add Admin", WS_CHILD, 140, 178, 110, 32, hWnd, ID_ADM_ADD);
	AddControl(g_adminControls, L"BUTTON", L"Update", WS_CHILD, 260, 178, 110, 32, hWnd, ID_ADM_UPDATE);
	AddControl(g_adminControls, L"BUTTON", L"Delete", WS_CHILD, 380, 178, 110, 32, hWnd, ID_ADM_DELETE);
	AddControl(g_adminControls, L"LISTBOX", L"", WS_CHILD | WS_BORDER | LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL,
		40, 230, 1185, 415, hWnd, ID_ADM_LIST);

	// TAB 2: STUDENT
	AddControl(g_studentControls, L"STATIC", L"Full Name:", WS_CHILD, 40, 63, 100, 22, hWnd);
	AddControl(g_studentControls, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 145, 60, 500, 26, hWnd, ID_STU_NAME);
	AddControl(g_studentControls, L"STATIC", L"Course:", WS_CHILD, 40, 101, 100, 22, hWnd);
	AddControl(g_studentControls, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 145, 98, 500, 26, hWnd, ID_STU_COURSE);
	AddControl(g_studentControls, L"STATIC", L"Year Level:", WS_CHILD, 40, 139, 100, 22, hWnd);
	AddControl(g_studentControls, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 145, 136, 500, 26, hWnd, ID_STU_YEAR);
	AddControl(g_studentControls, L"STATIC", L"Department:", WS_CHILD, 40, 177, 100, 22, hWnd);
	AddControl(g_studentControls, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 145, 174, 500, 26, hWnd, ID_STU_DEPT);
	AddControl(g_studentControls, L"BUTTON", L"Add Student", WS_CHILD, 145, 215, 115, 32, hWnd, ID_STU_ADD);
	AddControl(g_studentControls, L"BUTTON", L"Update", WS_CHILD, 270, 215, 110, 32, hWnd, ID_STU_UPDATE);
	AddControl(g_studentControls, L"BUTTON", L"Delete", WS_CHILD, 390, 215, 110, 32, hWnd, ID_STU_DELETE);
	AddControl(g_studentControls, L"LISTBOX", L"", WS_CHILD | WS_BORDER | LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL,
		40, 265, 1185, 380, hWnd, ID_STU_LIST);

	// TAB 3: TRANSACTION (SEARCHABLE DROPDOWNS + CALENDAR DATE PICKERS)
	DWORD comboStyle = WS_CHILD | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL;

	// Left Column: Searchable Book, Student, Admin ComboBoxes
	AddControl(g_transactionControls, L"STATIC", L"Book:", WS_CHILD, 40, 63, 85, 22, hWnd);
	AddControl(g_transactionControls, L"COMBOBOX", L"", comboStyle, 130, 60, 485, 260, hWnd, ID_TRN_BOOK);

	AddControl(g_transactionControls, L"STATIC", L"Student:", WS_CHILD, 40, 103, 85, 22, hWnd);
	AddControl(g_transactionControls, L"COMBOBOX", L"", comboStyle, 130, 100, 485, 260, hWnd, ID_TRN_STU);

	AddControl(g_transactionControls, L"STATIC", L"Admin:", WS_CHILD, 40, 143, 85, 22, hWnd);
	AddControl(g_transactionControls, L"COMBOBOX", L"", comboStyle, 130, 140, 485, 260, hWnd, ID_TRN_ADM);

	// Right Column: Native Win32 Calendar Date Pickers (DATETIMEPICK_CLASSW)
	AddControl(g_transactionControls, L"STATIC", L"Borrow Date:", WS_CHILD, 650, 63, 95, 22, hWnd);
	HWND hBorrowDtp = AddControl(g_transactionControls, DATETIMEPICK_CLASSW, L"", WS_CHILD | DTS_SHORTDATECENTURYFORMAT,
		750, 60, 220, 26, hWnd, ID_TRN_BORROW_DATE);
	DateTime_SetFormat(hBorrowDtp, L"yyyy-MM-dd");

	AddControl(g_transactionControls, L"STATIC", L"Return Date:", WS_CHILD, 650, 103, 95, 22, hWnd);
	HWND hReturnDtp = AddControl(g_transactionControls, DATETIMEPICK_CLASSW, L"", WS_CHILD | DTS_SHORTDATECENTURYFORMAT,
		750, 100, 220, 26, hWnd, ID_TRN_RETURN_DATE);
	DateTime_SetFormat(hReturnDtp, L"yyyy-MM-dd");

	AddControl(g_transactionControls, L"STATIC", L"Tip: Type to search Book/Student/Admin, or click the date arrow to pick from the calendar.",
		WS_CHILD, 650, 143, 565, 22, hWnd);

	// Action Buttons & History List
	AddControl(g_transactionControls, L"BUTTON", L"Borrow Book", WS_CHILD, 130, 185, 125, 32, hWnd, ID_TRN_BORROW);
	AddControl(g_transactionControls, L"BUTTON", L"Return Selected", WS_CHILD, 265, 185, 135, 32, hWnd, ID_TRN_RETURN);
	AddControl(g_transactionControls, L"BUTTON", L"Delete Record", WS_CHILD, 410, 185, 125, 32, hWnd, ID_TRN_DELETE);

	AddControl(g_transactionControls, L"LISTBOX", L"", WS_CHILD | WS_BORDER | LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL,
		40, 232, 1185, 413, hWnd, ID_TRN_LIST);

	SwitchTab(hWnd, 0);
}

// --- WINDOW PROCEDURE ---

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	switch (message) {
	case WM_CREATE:
		CreateControls(hWnd);
		return 0;

	case WM_NOTIFY: {
		LPNMHDR pnm = (LPNMHDR)lParam;
		if (pnm->idFrom == ID_TAB && pnm->code == TCN_SELCHANGE) {
			SwitchTab(hWnd, TabCtrl_GetCurSel(pnm->hwndFrom));
		}
		return 0;
	}

	case WM_COMMAND: {
		int wmId = LOWORD(wParam);
		int wmEvent = HIWORD(wParam);

		// Searchable ComboBox Live Filtering
		if (wmEvent == CBN_EDITCHANGE && !g_isFiltering) {
			if (wmId == ID_TRN_BOOK) FilterBookCombo(hWnd, GetInput(hWnd, ID_TRN_BOOK), true);
			else if (wmId == ID_TRN_STU) FilterStudentCombo(hWnd, GetInput(hWnd, ID_TRN_STU), true);
			else if (wmId == ID_TRN_ADM) FilterAdminCombo(hWnd, GetInput(hWnd, ID_TRN_ADM), true);
			break;
		}

		// ListBox Selection Handlers
		if (wmEvent == LBN_SELCHANGE) {
			if (wmId == ID_LIST) {
				int sel = (int)SendDlgItemMessageW(hWnd, ID_LIST, LB_GETCURSEL, 0, 0);
				const auto& books = bookController.index();
				if (sel >= 0 && sel < static_cast<int>(books.size())) {
					SetDlgItemTextW(hWnd, ID_TITLE, books[sel].title.c_str());
					SetDlgItemTextW(hWnd, ID_AUTHOR, books[sel].author.c_str());
					SetDlgItemTextW(hWnd, ID_ISBN, books[sel].isbn.c_str());
				}
			}
			else if (wmId == ID_ADM_LIST) {
				int sel = (int)SendDlgItemMessageW(hWnd, ID_ADM_LIST, LB_GETCURSEL, 0, 0);
				const auto& admins = adminController.index();
				if (sel >= 0 && sel < static_cast<int>(admins.size())) {
					SetDlgItemTextW(hWnd, ID_ADM_NAME, admins[sel].fullName.c_str());
					SetDlgItemTextW(hWnd, ID_ADM_POS, admins[sel].position.c_str());
				}
			}
			else if (wmId == ID_STU_LIST) {
				int sel = (int)SendDlgItemMessageW(hWnd, ID_STU_LIST, LB_GETCURSEL, 0, 0);
				const auto& students = studentController.index();
				if (sel >= 0 && sel < static_cast<int>(students.size())) {
					SetDlgItemTextW(hWnd, ID_STU_NAME, students[sel].fullName.c_str());
					SetDlgItemTextW(hWnd, ID_STU_COURSE, students[sel].course.c_str());
					SetDlgItemTextW(hWnd, ID_STU_YEAR, students[sel].yearLevel.c_str());
					SetDlgItemTextW(hWnd, ID_STU_DEPT, students[sel].department.c_str());
				}
			}
			else if (wmId == ID_TRN_LIST) {
				int sel = (int)SendDlgItemMessageW(hWnd, ID_TRN_LIST, LB_GETCURSEL, 0, 0);
				const auto& trns = transactionController.index();
				if (sel >= 0 && sel < static_cast<int>(trns.size())) {
					FilterBookCombo(hWnd, trns[sel].bookISBN, false);
					FilterStudentCombo(hWnd, trns[sel].studentID, false);
					FilterAdminCombo(hWnd, trns[sel].adminID, false);
					SetDatePickerFromString(hWnd, ID_TRN_BORROW_DATE, trns[sel].borrowDate);
					if (trns[sel].isReturned) {
						SetDatePickerFromString(hWnd, ID_TRN_RETURN_DATE, trns[sel].returnDate);
					}
					else {
						SetDatePickerToday(hWnd, ID_TRN_RETURN_DATE);
					}
				}
			}
			break;
		}

		// Button Actions
		switch (wmId) {
			// BOOKS
		case ID_ADD:
			if (!bookController.store(GetInput(hWnd, ID_TITLE), GetInput(hWnd, ID_AUTHOR), GetInput(hWnd, ID_ISBN))) {
				MessageBoxW(hWnd, L"Please fill in all book fields.", L"Warning", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearBookFields(hWnd);
			RefreshBookList(hWnd);
			break;

		case ID_UPDATE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_LIST, LB_GETCURSEL, 0, 0);
			if (!bookController.update(sel, GetInput(hWnd, ID_TITLE), GetInput(hWnd, ID_AUTHOR), GetInput(hWnd, ID_ISBN))) {
				MessageBoxW(hWnd, L"Select a book and fill in all fields.", L"Warning", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearBookFields(hWnd);
			RefreshBookList(hWnd);
			RefreshTransactionList(hWnd);
			break;
		}

		case ID_DELETE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_LIST, LB_GETCURSEL, 0, 0);
			if (!bookController.destroy(sel)) {
				MessageBoxW(hWnd, L"Please select a book to delete.", L"Warning", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearBookFields(hWnd);
			RefreshBookList(hWnd);
			break;
		}

					  // ADMIN
		case ID_ADM_ADD:
			if (!adminController.store(GetInput(hWnd, ID_ADM_NAME), GetInput(hWnd, ID_ADM_POS))) {
				MessageBoxW(hWnd, L"Please fill in all admin fields.", L"Warning", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearAdminFields(hWnd);
			RefreshAdminList(hWnd);
			break;

		case ID_ADM_UPDATE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_ADM_LIST, LB_GETCURSEL, 0, 0);
			if (!adminController.update(sel, GetInput(hWnd, ID_ADM_NAME), GetInput(hWnd, ID_ADM_POS))) {
				MessageBoxW(hWnd, L"Select an admin and fill in all fields.", L"Warning", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearAdminFields(hWnd);
			RefreshAdminList(hWnd);
			break;
		}

		case ID_ADM_DELETE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_ADM_LIST, LB_GETCURSEL, 0, 0);
			if (!adminController.destroy(sel)) {
				MessageBoxW(hWnd, L"Please select an admin to delete.", L"Warning", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearAdminFields(hWnd);
			RefreshAdminList(hWnd);
			break;
		}

						  // STUDENT
		case ID_STU_ADD:
			if (!studentController.store(GetInput(hWnd, ID_STU_NAME), GetInput(hWnd, ID_STU_COURSE),
				GetInput(hWnd, ID_STU_YEAR), GetInput(hWnd, ID_STU_DEPT))) {
				MessageBoxW(hWnd, L"Please fill in all student fields.", L"Warning", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearStudentFields(hWnd);
			RefreshStudentList(hWnd);
			break;

		case ID_STU_UPDATE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_STU_LIST, LB_GETCURSEL, 0, 0);
			if (!studentController.update(sel, GetInput(hWnd, ID_STU_NAME), GetInput(hWnd, ID_STU_COURSE),
				GetInput(hWnd, ID_STU_YEAR), GetInput(hWnd, ID_STU_DEPT))) {
				MessageBoxW(hWnd, L"Select a student and fill in all fields.", L"Warning", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearStudentFields(hWnd);
			RefreshStudentList(hWnd);
			RefreshTransactionList(hWnd);
			break;
		}

		case ID_STU_DELETE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_STU_LIST, LB_GETCURSEL, 0, 0);
			if (!studentController.destroy(sel)) {
				MessageBoxW(hWnd, L"Please select a student to delete.", L"Warning", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearStudentFields(hWnd);
			RefreshStudentList(hWnd);
			break;
		}

						  // TRANSACTION
		case ID_TRN_BORROW: {
			std::wstring isbn = ExtractCode(GetInput(hWnd, ID_TRN_BOOK));
			std::wstring stuID = ExtractCode(GetInput(hWnd, ID_TRN_STU));
			std::wstring admID = ExtractCode(GetInput(hWnd, ID_TRN_ADM));
			std::wstring borrowDate = GetDatePickerString(hWnd, ID_TRN_BORROW_DATE);

			if (!transactionController.borrowBook(isbn, stuID, admID, borrowDate)) {
				MessageBoxW(hWnd,
					L"Borrow failed. Check that:\n- Valid Book, Student, and Admin are selected\n- The book is not already borrowed",
					L"Borrow Error", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearTransactionFields(hWnd);
			RefreshTransactionList(hWnd);
			break;
		}

		case ID_TRN_RETURN: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_TRN_LIST, LB_GETCURSEL, 0, 0);
			std::wstring returnDate = GetDatePickerString(hWnd, ID_TRN_RETURN_DATE);

			if (!transactionController.returnBook(sel, returnDate)) {
				MessageBoxW(hWnd, L"Select an active borrowed record to mark it as returned.", L"Return Error", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearTransactionFields(hWnd);
			RefreshTransactionList(hWnd);
			break;
		}

		case ID_TRN_DELETE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_TRN_LIST, LB_GETCURSEL, 0, 0);
			if (!transactionController.destroy(sel)) {
				MessageBoxW(hWnd, L"Please select a transaction record to delete.", L"Warning", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearTransactionFields(hWnd);
			RefreshTransactionList(hWnd);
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

// --- ENTRY POINT ---

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
	INITCOMMONCONTROLSEX icex = {};
	icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
	icex.dwICC = ICC_TAB_CLASSES | ICC_DATE_CLASSES;
	InitCommonControlsEx(&icex);

	WNDCLASSW wc = {};
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = L"BookManagerWindow";
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	RegisterClassW(&wc);

	HWND hWnd = CreateWindowW(
		L"BookManagerWindow", L"Library Manager (MVC)",
		WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 720,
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