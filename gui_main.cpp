#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>

#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "Date.h"
#include "HotelManager.h"
#include "Money.h"

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

namespace Color {
    const COLORREF Sidebar     = RGB(17, 24, 39);
    const COLORREF SidebarText = RGB(209, 213, 219);
    const COLORREF SidebarMute = RGB(107, 114, 128);
    const COLORREF Page        = RGB(243, 244, 246);
    const COLORREF Card        = RGB(255, 255, 255);
    const COLORREF Border      = RGB(226, 232, 240);
    const COLORREF Text        = RGB(17, 24, 39);
    const COLORREF Muted       = RGB(107, 114, 128);
    const COLORREF Blue        = RGB(37, 99, 235);
    const COLORREF Green       = RGB(22, 163, 74);
    const COLORREF Red         = RGB(220, 38, 38);
    const COLORREF Amber       = RGB(217, 119, 6);
    const COLORREF Purple      = RGB(124, 58, 237);
    const COLORREF Disabled    = RGB(229, 231, 235);
}

static const int CLIENT_W  = 1240;
static const int CLIENT_H  = 768;
static const int SIDEBAR_W = 210;
static const int LEFT      = 230;
static const int RIGHT     = CLIENT_W - 20;
static const int TOP       = 84;

enum Page { PAGE_DASHBOARD, PAGE_BOOK, PAGE_BOOKINGS, PAGE_ROOMS, PAGE_COUNT };

enum {
    IDC_NAV = 100,
    IDC_NAME = 200, IDC_PHONE, IDC_LOYALTY, IDC_CHECKIN, IDC_CHECKOUT, IDC_ROOM,
    IDC_EXTRA1, IDC_EXTRA2, IDC_EXTRA3, IDC_EXTRA4, IDC_PAYMENT, IDC_BOOK,
    IDC_BOOKINGS = 300, IDC_SEARCH, IDC_BTN_CHECKIN, IDC_BTN_CHECKOUT, IDC_BTN_CANCEL, IDC_BTN_DETAILS,
    IDC_ROOMS = 400, IDC_BTN_BOOK_ROOM,
    IDC_UPCOMING = 500, IDC_TODAY, IDC_LOG
};

struct Card { RECT r; std::wstring title; };

static HWND   g_hwnd = nullptr;
static double g_scale = 1.0;
static int    g_page = PAGE_DASHBOARD;
static std::vector<HWND> g_pageControls[PAGE_COUNT];
static std::vector<Card> g_cards[PAGE_COUNT];
static HWND   g_nav[PAGE_COUNT];

static std::map<HWND, COLORREF> g_textColor;
static std::map<HWND, COLORREF> g_buttonColor;
static std::map<HWND, int>      g_statusColumn;

struct Fonts { HFONT normal, bold, caption, title, big, nav, brand, total; };
static Fonts f{};

struct BookPage {
    HWND name, phone, customer, loyalty, checkIn, checkOut, stay, room, extras[4], payment;
    HWND roomTitle, roomDesc, roomInfo, roomStatus;
    HWND sumRoomL, sumRoomR, sumExtrasL, sumExtrasR, sumDiscL, sumDiscR, sumTotalR, note, book;
};
static BookPage bp{};

static bool g_autoLoyalty = false;
static int  g_savedBookings = 0;
static HWND g_bookings, g_search, g_selTitle, g_selInfo, g_btnCheckIn, g_btnCheckOut, g_btnCancel, g_btnDetails;
static HWND g_rooms, g_roomTitle, g_roomDesc, g_roomInfo, g_roomNext, g_btnBookRoom;
static HWND g_upcoming, g_today, g_log;

static std::ostringstream g_logBuffer;
static std::streambuf*    g_oldCout = nullptr;

static int S(int v) { return static_cast<int>(v * g_scale + 0.5); }
static RECT R(int x, int y, int w, int h) { RECT r{S(x), S(y), S(x + w), S(y + h)}; return r; }

static std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

static std::string narrow(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), &s[0], n, nullptr, nullptr);
    return s;
}

static std::wstring W(const Date& d) { return widen(d.toString()); }
static std::wstring egp(double v)    { return widen(money(v)) + L" EGP"; }
static const wchar_t* ARROW = L" \u2192 ";
static const wchar_t* DOT   = L"  \u00B7  ";

static std::wstring getText(HWND h) {
    int n = GetWindowTextLengthW(h);
    std::wstring s(n + 1, L'\0');
    GetWindowTextW(h, &s[0], n + 1);
    s.resize(n);
    return s;
}

static std::wstring trim(const std::wstring& s) {
    size_t a = s.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) return L"";
    size_t b = s.find_last_not_of(L" \t\r\n");
    return s.substr(a, b - a + 1);
}

static void setText(HWND h, const std::wstring& text, COLORREF color = Color::Text) {
    g_textColor[h] = color;
    SetWindowTextW(h, text.c_str());
    InvalidateRect(h, nullptr, TRUE);
}

static bool isChecked(HWND h) { return SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED; }

static void message(const std::wstring& text, const wchar_t* title, UINT icon) {
    MessageBoxW(g_hwnd, text.c_str(), title, MB_OK | icon);
}

static COLORREF statusColor(const std::wstring& s) {
    if (s == L"Available" || s == L"Vacant" || s == L"Checked in") return Color::Green;
    if (s == L"Confirmed")                                          return Color::Blue;
    if (s == L"Pending" || s.compare(0, 6, L"Booked") == 0)         return Color::Amber;
    if (s == L"Occupied" || s == L"Cancelled")                      return Color::Red;
    if (s == L"Checked out")                                        return Color::Muted;
    return Color::Text;
}

static HWND add(int page, const wchar_t* cls, const wchar_t* text, DWORD style,
                int x, int y, int w, int h, int id = 0, HFONT font = nullptr, DWORD exStyle = 0) {
    HWND hwnd = CreateWindowExW(exStyle, cls, text, WS_CHILD | WS_VISIBLE | style,
                                S(x), S(y), S(w), S(h), g_hwnd,
                                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                GetModuleHandleW(nullptr), nullptr);
    SendMessageW(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(font ? font : f.normal), TRUE);
    if (page >= 0) g_pageControls[page].push_back(hwnd);
    return hwnd;
}

static HWND label(int page, const std::wstring& text, int x, int y, int w, int h = 22,
                  HFONT font = nullptr, COLORREF color = Color::Text, DWORD align = SS_LEFT) {
    HWND hwnd = add(page, L"STATIC", text.c_str(), align | SS_NOPREFIX, x, y, w, h, 0, font);
    g_textColor[hwnd] = color;
    return hwnd;
}

static HWND button(int page, const wchar_t* text, int x, int y, int w, int h, int id, COLORREF color) {
    HWND hwnd = add(page, L"BUTTON", text, WS_TABSTOP | BS_OWNERDRAW, x, y, w, h, id, f.bold);
    g_buttonColor[hwnd] = color;
    return hwnd;
}

static void card(int page, int x, int y, int w, int h, const std::wstring& title) {
    g_cards[page].push_back({R(x, y, w, h), title});
}

static Date pickerDate(HWND h) {
    SYSTEMTIME st{};
    SendMessageW(h, DTM_GETSYSTEMTIME, 0, reinterpret_cast<LPARAM>(&st));
    return Date(st.wYear, st.wMonth, st.wDay);
}

static SYSTEMTIME toSystemTime(const Date& d) {
    SYSTEMTIME st{};
    st.wYear  = static_cast<WORD>(d.year);
    st.wMonth = static_cast<WORD>(d.month);
    st.wDay   = static_cast<WORD>(d.day);
    return st;
}

static void setPickerDate(HWND h, const Date& d) {
    SYSTEMTIME st = toSystemTime(d);
    SendMessageW(h, DTM_SETSYSTEMTIME, GDT_VALID, reinterpret_cast<LPARAM>(&st));
}

static void setPickerMin(HWND h, const Date& d) {
    SYSTEMTIME range[2] = {toSystemTime(d), SYSTEMTIME{}};
    SendMessageW(h, DTM_SETRANGE, GDTR_MIN, reinterpret_cast<LPARAM>(range));
}

static HWND makeList(int page, int x, int y, int w, int h, int id,
                     const std::vector<std::pair<const wchar_t*, int>>& columns, int statusColumn) {
    HWND lv = add(page, WC_LISTVIEWW, L"", WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                  x, y, w, h, id);
    SetWindowTheme(lv, L"Explorer", nullptr);
    SendMessageW(lv, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES);
    HIMAGELIST rowHeight = ImageList_Create(1, S(30), ILC_COLOR32, 1, 1);
    SendMessageW(lv, LVM_SETIMAGELIST, LVSIL_SMALL, reinterpret_cast<LPARAM>(rowHeight));
    for (size_t i = 0; i < columns.size(); ++i) {
        LVCOLUMNW c{};
        c.mask     = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        c.pszText  = const_cast<LPWSTR>(columns[i].first);
        c.cx       = S(columns[i].second);
        c.iSubItem = static_cast<int>(i);
        SendMessageW(lv, LVM_INSERTCOLUMNW, i, reinterpret_cast<LPARAM>(&c));
    }
    if (statusColumn >= 0) g_statusColumn[lv] = statusColumn;
    return lv;
}

static void addRow(HWND lv, const std::vector<std::wstring>& cells, int key) {
    LVITEMW item{};
    item.mask    = LVIF_TEXT | LVIF_PARAM;
    item.iItem   = static_cast<int>(SendMessageW(lv, LVM_GETITEMCOUNT, 0, 0));
    item.pszText = const_cast<LPWSTR>(cells[0].c_str());
    item.lParam  = key;
    int row = static_cast<int>(SendMessageW(lv, LVM_INSERTITEMW, 0, reinterpret_cast<LPARAM>(&item)));
    for (size_t i = 1; i < cells.size(); ++i) {
        LVITEMW sub{};
        sub.iSubItem = static_cast<int>(i);
        sub.pszText  = const_cast<LPWSTR>(cells[i].c_str());
        SendMessageW(lv, LVM_SETITEMTEXTW, row, reinterpret_cast<LPARAM>(&sub));
    }
}

static std::wstring cellText(HWND lv, int row, int column) {
    wchar_t buf[256] = L"";
    LVITEMW item{};
    item.iSubItem   = column;
    item.pszText    = buf;
    item.cchTextMax = 256;
    SendMessageW(lv, LVM_GETITEMTEXTW, row, reinterpret_cast<LPARAM>(&item));
    return buf;
}

static int selectedKey(HWND lv) {
    int row = static_cast<int>(SendMessageW(lv, LVM_GETNEXTITEM, static_cast<WPARAM>(-1), LVNI_SELECTED));
    if (row < 0) return -1;
    LVITEMW item{};
    item.mask  = LVIF_PARAM;
    item.iItem = row;
    SendMessageW(lv, LVM_GETITEMW, 0, reinterpret_cast<LPARAM>(&item));
    return static_cast<int>(item.lParam);
}

static void selectKey(HWND lv, int key) {
    LVFINDINFOW find{};
    find.flags  = LVFI_PARAM;
    find.lParam = key;
    int row = static_cast<int>(SendMessageW(lv, LVM_FINDITEMW, static_cast<WPARAM>(-1), reinterpret_cast<LPARAM>(&find)));
    if (row < 0) return;
    LVITEMW state{};
    state.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
    state.state     = LVIS_SELECTED | LVIS_FOCUSED;
    SendMessageW(lv, LVM_SETITEMSTATE, row, reinterpret_cast<LPARAM>(&state));
    SendMessageW(lv, LVM_ENSUREVISIBLE, row, FALSE);
}

static void appendLog(const std::wstring& text) {
    std::wstring crlf;
    for (wchar_t c : text) {
        if (c == L'\n') crlf += L"\r\n";
        else crlf += c;
    }
    int len = GetWindowTextLengthW(g_log);
    SendMessageW(g_log, EM_SETSEL, len, len);
    SendMessageW(g_log, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(crlf.c_str()));
    SendMessageW(g_log, EM_SCROLLCARET, 0, 0);
}

static void flushLog(const std::string& header) {
    std::string text = g_logBuffer.str();
    g_logBuffer.str("");
    g_logBuffer.clear();
    if (text.empty()) return;
    appendLog(widen(header + text + "\n"));
}

static int selectedRoomNumber() {
    LRESULT i = SendMessageW(bp.room, CB_GETCURSEL, 0, 0);
    if (i == CB_ERR) return -1;
    return static_cast<int>(SendMessageW(bp.room, CB_GETITEMDATA, i, 0));
}

static void selectRoomInCombo(int number) {
    int count = static_cast<int>(SendMessageW(bp.room, CB_GETCOUNT, 0, 0));
    for (int i = 0; i < count; ++i)
        if (static_cast<int>(SendMessageW(bp.room, CB_GETITEMDATA, i, 0)) == number)
            SendMessageW(bp.room, CB_SETCURSEL, i, 0);
}

static std::vector<int> selectedServices() {
    std::vector<int> services;
    for (int i = 0; i < 4; ++i)
        if (isChecked(bp.extras[i])) services.push_back(i + 1);
    return services;
}

static std::unique_ptr<Reservation> buildReservation(const Room& room, const Date& in, const Date& out) {
    return makeReservation(room, in, out, selectedServices());
}

static std::string enteredPhone() { return HotelManager::normalizePhone(narrow(getText(bp.phone))); }

static void updateCustomerInfo() {
    HotelManager& hotel = HotelManager::getInstance();
    std::string phone = enteredPhone();
    bool returning = false;
    if (trim(getText(bp.phone)).empty()) {
        setText(bp.customer, L"", Color::Muted);
    } else if (!HotelManager::isValidPhone(phone)) {
        setText(bp.customer, L"Enter an 11-digit mobile number, for example 01012345678.", Color::Red);
    } else {
        std::vector<const Booking*> history = hotel.bookingsForPhone(phone);
        returning = !history.empty();
        if (returning) {
            std::wstring name = widen(history.back()->getGuest());
            setText(bp.customer, L"Returning customer (" + name + L", " + std::to_wstring(history.size()) +
                                 (history.size() == 1 ? L" booking" : L" bookings") + L"): 15% loyalty discount",
                    Color::Green);
            if (trim(getText(bp.name)).empty()) SetWindowTextW(bp.name, name.c_str());
        } else {
            setText(bp.customer, L"New customer: no previous bookings with this number.", Color::Muted);
        }
    }
    if (returning && !isChecked(bp.loyalty)) {
        SendMessageW(bp.loyalty, BM_SETCHECK, BST_CHECKED, 0);
        g_autoLoyalty = true;
    } else if (!returning && g_autoLoyalty) {
        SendMessageW(bp.loyalty, BM_SETCHECK, BST_UNCHECKED, 0);
        g_autoLoyalty = false;
    }
}

static std::shared_ptr<PricingStrategy> selectedPricing() {
    if (isChecked(bp.loyalty)) return std::make_shared<LoyaltyMemberPricing>();
    return std::make_shared<RegularPricing>();
}

static std::unique_ptr<PaymentStrategy> selectedPayment() {
    switch (SendMessageW(bp.payment, CB_GETCURSEL, 0, 0)) {
        case 1:  return std::make_unique<CreditCardPayment>();
        case 2:  return std::make_unique<MobileWalletPayment>();
        default: return std::make_unique<CashPayment>();
    }
}

static std::wstring checkDates(const Date& in, const Date& out) {
    int nights = nightsBetween(in, out);
    if (in < Date::today()) return L"Check-in cannot be in the past.";
    if (nights < 1)         return L"Check-out must be after check-in.";
    if (nights > 30)        return L"The maximum stay is 30 nights.";
    return L"";
}

static std::wstring extrasNames(const std::string& description) {
    size_t plus = description.find(" + ");
    if (plus == std::string::npos) return L"none";
    std::wstring names = widen(description.substr(plus + 3));
    for (size_t p = names.find(L" + "); p != std::wstring::npos; p = names.find(L" + "))
        names.replace(p, 3, L", ");
    return names;
}

static void updateBookingPreview() {
    HotelManager& hotel = HotelManager::getInstance();
    Date in  = pickerDate(bp.checkIn);
    Date out = pickerDate(bp.checkOut);
    std::wstring dateError = checkDates(in, out);
    int nights = nightsBetween(in, out);

    setText(bp.stay, dateError.empty()
        ? std::to_wstring(nights) + (nights == 1 ? L" night" : L" nights") + L"   (" + W(in) + ARROW + W(out) + L")"
        : dateError, dateError.empty() ? Color::Muted : Color::Red);

    int number = selectedRoomNumber();
    Room* room = number > 0 ? hotel.findRoom(number) : nullptr;
    const Booking* conflict = (room && dateError.empty()) ? hotel.findConflict(number, in, out) : nullptr;
    if (room) {
        setText(bp.roomTitle, L"Room " + std::to_wstring(number) + DOT + widen(room->getType()));
        setText(bp.roomDesc, widen(room->getDescription()), Color::Muted);
        setText(bp.roomInfo, L"Up to " + std::to_wstring(room->getCapacity()) + L" guest(s)" + DOT +
                             egp(room->getPricePerNight()) + L" / night");
        if (!dateError.empty())
            setText(bp.roomStatus, L"Choose valid dates first.", Color::Muted);
        else if (conflict)
            setText(bp.roomStatus, L"Not available: booked " + W(conflict->getCheckIn()) + ARROW +
                                   W(conflict->getCheckOut()), Color::Red);
        else
            setText(bp.roomStatus, L"\u2713  Available for your dates", Color::Green);
    }

    if (!room || !dateError.empty() || conflict) {
        for (HWND h : {bp.sumRoomR, bp.sumExtrasR, bp.sumDiscR, bp.sumTotalR}) setText(h, L"-", Color::Muted);
        setText(bp.sumRoomL, L"Room", Color::Muted);
        setText(bp.sumExtrasL, L"Extra services", Color::Muted);
        setText(bp.sumDiscL, L"Discount", Color::Muted);
        setText(bp.note, conflict ? L"This room is already booked on these dates. Choose another room or other dates."
                                  : dateError, Color::Red);
        return;
    }
    BasicReservation roomOnly(*room, in, out);
    std::unique_ptr<Reservation> r = buildReservation(*room, in, out);
    std::shared_ptr<PricingStrategy> pricing = selectedPricing();
    double subtotal = r->getCost();
    double total    = pricing->apply(subtotal);

    setText(bp.sumRoomL, widen(room->getType()) + L" room, " + std::to_wstring(nights) + L" \u00D7 " +
                         egp(room->getPricePerNight()));
    setText(bp.sumRoomR, egp(roomOnly.getCost()));
    setText(bp.sumExtrasL, L"Extras: " + extrasNames(r->getDescription()));
    setText(bp.sumExtrasR, egp(subtotal - roomOnly.getCost()));
    bool loyal = isChecked(bp.loyalty);
    setText(bp.sumDiscL, loyal ? L"Loyalty discount (15%)" : L"Discount (loyalty members only)",
            loyal ? Color::Green : Color::Muted);
    setText(bp.sumDiscR, loyal ? L"- " + egp(subtotal - total) : egp(0), loyal ? Color::Green : Color::Muted);
    setText(bp.sumTotalR, egp(total), Color::Blue);
    setText(bp.note, L"", Color::Muted);
}

static void refreshRoomCombo() {
    HotelManager& hotel = HotelManager::getInstance();
    Date in  = pickerDate(bp.checkIn);
    Date out = pickerDate(bp.checkOut);
    bool datesOk = nightsBetween(in, out) >= 1;
    int keep = selectedRoomNumber();
    SendMessageW(bp.room, CB_RESETCONTENT, 0, 0);
    int keepIndex = -1, firstFree = -1;
    for (const auto& r : hotel.getRooms()) {
        const Booking* c = datesOk ? hotel.findConflict(r->getNumber(), in, out) : nullptr;
        std::wstring item = L"Room " + std::to_wstring(r->getNumber()) + DOT + widen(r->getType()) + DOT +
                            egp(r->getPricePerNight()) + L" / night" + (c ? L"   (not available)" : L"");
        int i = static_cast<int>(SendMessageW(bp.room, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.c_str())));
        SendMessageW(bp.room, CB_SETITEMDATA, i, r->getNumber());
        if (r->getNumber() == keep && !c) keepIndex = i;
        if (!c && firstFree < 0) firstFree = i;
    }
    SendMessageW(bp.room, CB_SETCURSEL, keepIndex >= 0 ? keepIndex : (firstFree >= 0 ? firstFree : 0), 0);
}

static void updateSelectionBar() {
    int id = selectedKey(g_bookings);
    Booking* b = id > 0 ? HotelManager::getInstance().findBooking(id) : nullptr;
    if (!b) {
        setText(g_selTitle, L"No booking selected");
        setText(g_selInfo, L"Click a booking in the table above to check it in, check it out or cancel it.", Color::Muted);
    } else {
        setText(g_selTitle, L"Booking #" + std::to_wstring(id) + DOT + widen(b->getGuest()) + DOT + widen(b->getPhone()));
        setText(g_selInfo, L"Room " + std::to_wstring(b->getRoom().getNumber()) + DOT + W(b->getCheckIn()) + ARROW +
                           W(b->getCheckOut()) + DOT + egp(b->getTotal()) + DOT + widen(toString(b->getStatus())),
                statusColor(widen(toString(b->getStatus()))));
    }
    BookingStatus s = b ? b->getStatus() : BookingStatus::CheckedOut;
    EnableWindow(g_btnCheckIn,  b && s == BookingStatus::Confirmed);
    EnableWindow(g_btnCheckOut, b && s == BookingStatus::CheckedIn);
    EnableWindow(g_btnCancel,   b && (s == BookingStatus::Pending || s == BookingStatus::Confirmed));
    EnableWindow(g_btnDetails,  b != nullptr);
}

static void refreshBookingsList(int selectId = -1) {
    HotelManager& hotel = HotelManager::getInstance();
    if (selectId < 0) selectId = selectedKey(g_bookings);
    SendMessageW(g_bookings, LVM_DELETEALLITEMS, 0, 0);
    std::string query = narrow(trim(getText(g_search)));
    std::vector<const Booking*> list;
    if (query.empty()) { for (const auto& b : hotel.getBookings()) list.push_back(b.get()); }
    else list = hotel.search(query);
    for (const Booking* b : list)
        addRow(g_bookings, {L"#" + std::to_wstring(b->getId()), widen(b->getGuest()), widen(b->getPhone()),
                            std::to_wstring(b->getRoom().getNumber()), W(b->getCheckIn()), W(b->getCheckOut()),
                            std::to_wstring(b->getNights()), widen(b->getPricingName()),
                            widen(money(b->getTotal())), widen(toString(b->getStatus()))}, b->getId());
    if (selectId > 0) selectKey(g_bookings, selectId);
    updateSelectionBar();
}

static void updateRoomDetails() {
    HotelManager& hotel = HotelManager::getInstance();
    int number = selectedKey(g_rooms);
    Room* room = number > 0 ? hotel.findRoom(number) : nullptr;
    if (!room) {
        setText(g_roomTitle, L"Select a room");
        setText(g_roomDesc, L"Click a room in the table above to see its description and bookings.", Color::Muted);
        setText(g_roomInfo, L"");
        setText(g_roomNext, L"");
        EnableWindow(g_btnBookRoom, FALSE);
        return;
    }
    setText(g_roomTitle, L"Room " + std::to_wstring(number) + DOT + widen(room->getType()));
    setText(g_roomDesc, widen(room->getDescription()), Color::Muted);
    setText(g_roomInfo, L"Up to " + std::to_wstring(room->getCapacity()) + L" guest(s)" + DOT +
                        egp(room->getPricePerNight()) + L" / night" + DOT +
                        (hotel.isOccupied(number) ? L"Occupied right now" : L"Vacant right now"));
    std::wstring stays;
    for (const auto& b : hotel.getBookings())
        if (b->getRoom().getNumber() == number && b->isActive())
            stays += (stays.empty() ? L"" : L"\n") + W(b->getCheckIn()) + ARROW + W(b->getCheckOut()) +
                     L"   " + widen(b->getGuest()) + L"  (" + widen(toString(b->getStatus())) + L")";
    setText(g_roomNext, stays.empty() ? L"Upcoming stays: none" : L"Upcoming stays:\n" + stays);
    EnableWindow(g_btnBookRoom, TRUE);
}

static void refreshRoomsList() {
    HotelManager& hotel = HotelManager::getInstance();
    int keep = selectedKey(g_rooms);
    Date today = Date::today();
    SendMessageW(g_rooms, LVM_DELETEALLITEMS, 0, 0);
    for (const auto& r : hotel.getRooms()) {
        const Booking* next = hotel.nextBooking(r->getNumber(), today);
        addRow(g_rooms, {std::to_wstring(r->getNumber()), widen(r->getType()), std::to_wstring(r->getCapacity()),
                         egp(r->getPricePerNight()), hotel.isOccupied(r->getNumber()) ? L"Occupied" : L"Vacant",
                         next ? W(next->getCheckIn()) + ARROW + W(next->getCheckOut()) : L"-",
                         widen(r->getView())}, r->getNumber());
    }
    if (keep > 0) selectKey(g_rooms, keep);
    updateRoomDetails();
}

static void refreshDashboard() {
    HotelManager& hotel = HotelManager::getInstance();
    Date today = Date::today(), tomorrow = today.addDays(1);

    SendMessageW(g_upcoming, LVM_DELETEALLITEMS, 0, 0);
    std::vector<const Booking*> active;
    for (const auto& b : hotel.getBookings()) if (b->isActive()) active.push_back(b.get());
    std::sort(active.begin(), active.end(),
              [](const Booking* a, const Booking* b) { return a->getCheckIn() < b->getCheckIn(); });
    for (const Booking* b : active)
        addRow(g_upcoming, {L"#" + std::to_wstring(b->getId()), widen(b->getGuest()),
                            std::to_wstring(b->getRoom().getNumber()), W(b->getCheckIn()), W(b->getCheckOut()),
                            widen(toString(b->getStatus()))}, b->getId());

    SendMessageW(g_today, LVM_DELETEALLITEMS, 0, 0);
    for (const auto& r : hotel.getRooms()) {
        std::wstring status = hotel.isOccupied(r->getNumber()) ? L"Occupied"
                            : hotel.findConflict(r->getNumber(), today, tomorrow) ? L"Booked tonight"
                            : L"Available";
        addRow(g_today, {std::to_wstring(r->getNumber()), widen(r->getType()), status}, r->getNumber());
    }
    InvalidateRect(g_hwnd, nullptr, FALSE);
}

static void refreshAll(int selectBooking = -1) {
    refreshRoomCombo();
    updateBookingPreview();
    refreshBookingsList(selectBooking);
    refreshRoomsList();
    refreshDashboard();
}

static void showPage(int page) {
    g_page = page;
    for (int p = 0; p < PAGE_COUNT; ++p)
        for (HWND h : g_pageControls[p]) ShowWindow(h, p == page ? SW_SHOW : SW_HIDE);
    for (HWND h : g_nav) InvalidateRect(h, nullptr, TRUE);
    if (page == PAGE_DASHBOARD) SendMessageW(g_log, WM_VSCROLL, SB_BOTTOM, 0);
    InvalidateRect(g_hwnd, nullptr, FALSE);
}

static void onDatesChanged(bool checkInChanged) {
    Date in  = pickerDate(bp.checkIn);
    Date out = pickerDate(bp.checkOut);
    if (checkInChanged) {
        setPickerMin(bp.checkOut, in.addDays(1));
        if (out <= in) setPickerDate(bp.checkOut, in.addDays(1));
    }
    refreshRoomCombo();
    updateBookingPreview();
}

static void onBook() {
    HotelManager& hotel = HotelManager::getInstance();
    std::wstring name = trim(getText(bp.name));
    if (name.empty()) {
        message(L"Please enter the guest name.", L"Missing information", MB_ICONWARNING);
        SetFocus(bp.name);
        return;
    }
    std::string phone = enteredPhone();
    if (!HotelManager::isValidPhone(phone)) {
        message(L"Please enter the guest's 11-digit mobile number, for example 01012345678.",
                L"Missing information", MB_ICONWARNING);
        SetFocus(bp.phone);
        return;
    }
    Date in  = pickerDate(bp.checkIn);
    Date out = pickerDate(bp.checkOut);
    std::wstring dateError = checkDates(in, out);
    if (!dateError.empty()) { message(dateError, L"Check the dates", MB_ICONWARNING); return; }

    int number = selectedRoomNumber();
    Room* room = number > 0 ? hotel.findRoom(number) : nullptr;
    if (!room) { message(L"Please choose a room.", L"Missing information", MB_ICONWARNING); return; }

    if (const Booking* c = hotel.findConflict(number, in, out)) {
        message(L"Sorry, Room " + std::to_wstring(number) + L" is not available from " + W(in) + L" to " + W(out) +
                L".\nIt is already booked from " + W(c->getCheckIn()) + L" to " + W(c->getCheckOut()) +
                L".\n\nPlease choose another room or other dates.", L"Room not available", MB_ICONWARNING);
        return;
    }

    std::unique_ptr<Reservation>     reservation = buildReservation(*room, in, out);
    std::shared_ptr<PricingStrategy> pricing     = selectedPricing();
    std::unique_ptr<PaymentStrategy> payment     = selectedPayment();

    std::wstring confirm =
        L"Guest:  " + name + L"\nMobile:  " + widen(phone) + L"\nStay:  " + W(in) + ARROW + W(out) +
        L"\n\n" + widen(reservation->getDescription()) +
        L"\n\nSubtotal:  " + egp(reservation->getCost()) +
        L"\nCustomer:  " + widen(pricing->getName()) +
        L"\nTotal:  " + egp(pricing->apply(reservation->getCost())) +
        L"\nPayment:  " + widen(payment->getName()) +
        L"\n\nConfirm and pay?";
    if (MessageBoxW(g_hwnd, confirm.c_str(), L"Confirm booking", MB_YESNO | MB_ICONQUESTION) != IDYES) return;

    Booking* booking = hotel.createBooking(narrow(name), phone, *room, in, out, selectedServices(), pricing);
    if (!booking) { message(L"The booking could not be created.", L"Error", MB_ICONERROR); return; }
    int id = booking->getId();
    hotel.confirmBooking(id, *payment);
    flushLog("--- New booking #" + std::to_string(id) + " ---\n");

    SetWindowTextW(bp.name, L"");
    SetWindowTextW(bp.phone, L"");
    SendMessageW(bp.loyalty, BM_SETCHECK, BST_UNCHECKED, 0);
    g_autoLoyalty = false;
    updateCustomerInfo();
    for (HWND box : bp.extras) SendMessageW(box, BM_SETCHECK, BST_UNCHECKED, 0);
    refreshAll(id);
    message(L"Booking #" + std::to_wstring(id) + L" is confirmed.\nTotal paid: " + egp(booking->getTotal()),
            L"Booked", MB_ICONINFORMATION);
    showPage(PAGE_BOOKINGS);
    selectKey(g_bookings, id);
    updateSelectionBar();
}

static void onChangeStatus(int buttonId) {
    HotelManager& hotel = HotelManager::getInstance();
    int id = selectedKey(g_bookings);
    Booking* b = id > 0 ? hotel.findBooking(id) : nullptr;
    if (!b) { message(L"Click a booking in the table first.", L"No booking selected", MB_ICONINFORMATION); return; }

    std::wstring who = L"booking #" + std::to_wstring(id) + L" for " + widen(b->getGuest()) +
                       L"\n(Room " + std::to_wstring(b->getRoom().getNumber()) + L", " +
                       W(b->getCheckIn()) + ARROW + W(b->getCheckOut()) + L")";
    bool ok = false;
    std::string header;
    if (buttonId == IDC_BTN_CHECKIN) {
        ok = hotel.checkIn(id);
        header = "--- Check in: booking #" + std::to_string(id) + " ---\n";
    } else if (buttonId == IDC_BTN_CHECKOUT) {
        ok = hotel.checkOut(id);
        header = "--- Check out: booking #" + std::to_string(id) + " ---\n";
    } else {
        std::wstring ask = L"Cancel " + who + L"?\n\nThe room becomes free again for these dates.";
        if (MessageBoxW(g_hwnd, ask.c_str(), L"Cancel booking", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
        ok = hotel.cancelBooking(id);
        header = "--- Cancel: booking #" + std::to_string(id) + " ---\n";
    }
    if (!ok) {
        message(L"This action is not possible for a booking that is " + widen(toString(b->getStatus())) + L".",
                L"Not possible", MB_ICONWARNING);
        return;
    }
    flushLog(header);
    refreshAll(id);
}

static void onDetails() {
    int id = selectedKey(g_bookings);
    Booking* b = id > 0 ? HotelManager::getInstance().findBooking(id) : nullptr;
    if (b) message(widen(b->summary()), L"Booking details", MB_ICONINFORMATION);
}

static void onBookThisRoom() {
    int number = selectedKey(g_rooms);
    if (number < 0) return;
    showPage(PAGE_BOOK);
    selectRoomInCombo(number);
    updateBookingPreview();
    SetFocus(bp.name);
}

static void buildDashboard() {
    const int P = PAGE_DASHBOARD;
    card(P, LEFT, TOP + 128, 600, 300, L"Upcoming stays   (double-click to open)");
    g_upcoming = makeList(P, LEFT + 14, TOP + 168, 572, 248, IDC_UPCOMING,
                          {{L"Booking", 70}, {L"Guest", 140}, {L"Room", 60}, {L"Check-in", 100},
                           {L"Check-out", 100}, {L"Status", 95}}, 5);
    card(P, LEFT + 616, TOP + 128, RIGHT - LEFT - 616, 300, L"Rooms tonight");
    g_today = makeList(P, LEFT + 630, TOP + 168, RIGHT - LEFT - 644, 248, IDC_TODAY,
                       {{L"Room", 70}, {L"Type", 90}, {L"Status", 145}}, 2);
    card(P, LEFT, TOP + 444, RIGHT - LEFT, CLIENT_H - TOP - 444 - 20,
         L"Recent activity   (Observer pattern: guest SMS, housekeeping, accounting)");
    g_log = add(P, L"EDIT", L"", WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                LEFT + 14, TOP + 484, RIGHT - LEFT - 28, CLIENT_H - TOP - 484 - 34, IDC_LOG, f.normal);
    SendMessageW(g_log, EM_SETLIMITTEXT, 0, 0);
}

static void buildBookPage() {
    const int P = PAGE_BOOK;
    const int x = LEFT + 20, w = 440;

    card(P, LEFT, TOP, 480, CLIENT_H - TOP - 20, L"Guest and stay");
    label(P, L"Guest name", x, TOP + 46, w, 20, f.caption, Color::Muted);
    bp.name = add(P, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, x, TOP + 68, w, 30, IDC_NAME, nullptr, WS_EX_CLIENTEDGE);
    label(P, L"Mobile number", x, TOP + 106, w, 20, f.caption, Color::Muted);
    bp.phone = add(P, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, x, TOP + 128, w, 30, IDC_PHONE, nullptr, WS_EX_CLIENTEDGE);
    SendMessageW(bp.phone, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"01xxxxxxxxx"));
    SendMessageW(bp.phone, EM_SETLIMITTEXT, 16, 0);
    bp.customer = label(P, L"", x, TOP + 164, w, 20, f.caption, Color::Muted);
    bp.loyalty = add(P, L"BUTTON", L"Loyalty member  (15% discount)", WS_TABSTOP | BS_AUTOCHECKBOX,
                     x, TOP + 190, w, 24, IDC_LOYALTY);

    label(P, L"Check-in", x, TOP + 228, 210, 20, f.caption, Color::Muted);
    label(P, L"Check-out", x + 230, TOP + 228, 210, 20, f.caption, Color::Muted);
    bp.checkIn  = add(P, DATETIMEPICK_CLASSW, L"", WS_TABSTOP | DTS_SHORTDATEFORMAT, x, TOP + 250, 210, 30, IDC_CHECKIN);
    bp.checkOut = add(P, DATETIMEPICK_CLASSW, L"", WS_TABSTOP | DTS_SHORTDATEFORMAT, x + 230, TOP + 250, 210, 30, IDC_CHECKOUT);
    bp.stay = label(P, L"", x, TOP + 286, w, 22, f.caption, Color::Muted);

    label(P, L"Room", x, TOP + 318, w, 20, f.caption, Color::Muted);
    bp.room = add(P, WC_COMBOBOXW, L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, x, TOP + 340, w, 300, IDC_ROOM);

    label(P, L"Extra services  (tick as many as you like)", x, TOP + 384, w, 20, f.caption, Color::Muted);
    const std::wstring extras[4] = {
        L"Breakfast   (" + egp(BreakfastDecorator::PRICE_PER_NIGHT) + L" / night)",
        L"Spa access   (" + egp(SpaDecorator::PRICE) + L")",
        L"Airport pickup   (" + egp(AirportPickupDecorator::PRICE) + L")",
        L"Late checkout   (" + egp(LateCheckoutDecorator::PRICE) + L")"};
    for (int i = 0; i < 4; ++i)
        bp.extras[i] = add(P, L"BUTTON", extras[i].c_str(), WS_TABSTOP | BS_AUTOCHECKBOX,
                           x, TOP + 408 + i * 30, w, 26, IDC_EXTRA1 + i);

    label(P, L"Payment method", x, TOP + 540, w, 20, f.caption, Color::Muted);
    bp.payment = add(P, WC_COMBOBOXW, L"", WS_TABSTOP | CBS_DROPDOWNLIST, x, TOP + 562, w, 200, IDC_PAYMENT);
    label(P, L"Returning customers are found by their mobile number and get the loyalty discount automatically. "
             L"A room can never be booked twice for the same night.",
          x, TOP + 604, w, 60, f.caption, Color::Muted);
    for (const wchar_t* s : {L"Cash", L"Credit card", L"Mobile wallet"})
        SendMessageW(bp.payment, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s));
    SendMessageW(bp.payment, CB_SETCURSEL, 0, 0);

    const int rx = LEFT + 496, rw = RIGHT - rx;
    card(P, rx, TOP, rw, 250, L"Selected room");
    bp.roomTitle  = label(P, L"", rx + 20, TOP + 46, rw - 40, 30, f.total);
    bp.roomDesc   = label(P, L"", rx + 20, TOP + 84, rw - 40, 66);
    bp.roomInfo   = label(P, L"", rx + 20, TOP + 156, rw - 40, 24);
    bp.roomStatus = label(P, L"", rx + 20, TOP + 194, rw - 40, 26, f.bold);

    const int sy = TOP + 266;
    card(P, rx, sy, rw, CLIENT_H - sy - 20, L"Price summary");
    bp.sumRoomL   = label(P, L"", rx + 20, sy + 50, rw - 200, 24);
    bp.sumRoomR   = label(P, L"", rx + rw - 180, sy + 50, 160, 24, nullptr, Color::Text, SS_RIGHT);
    bp.sumExtrasL = label(P, L"", rx + 20, sy + 82, rw - 200, 44);
    bp.sumExtrasR = label(P, L"", rx + rw - 180, sy + 82, 160, 24, nullptr, Color::Text, SS_RIGHT);
    bp.sumDiscL   = label(P, L"", rx + 20, sy + 132, rw - 200, 24);
    bp.sumDiscR   = label(P, L"", rx + rw - 180, sy + 132, 160, 24, nullptr, Color::Text, SS_RIGHT);
    label(P, L"Total", rx + 20, sy + 184, 200, 34, f.total);
    bp.sumTotalR  = label(P, L"", rx + rw - 260, sy + 180, 240, 40, f.big, Color::Blue, SS_RIGHT);
    bp.note       = label(P, L"", rx + 20, sy + 232, rw - 40, 44, f.caption, Color::Red);
    bp.book = button(P, L"Book && Pay", rx + 20, CLIENT_H - 20 - 74, rw - 40, 50, IDC_BOOK, Color::Blue);

    Date today = Date::today();
    for (HWND h : {bp.checkIn, bp.checkOut})
        SendMessageW(h, DTM_SETFORMATW, 0, reinterpret_cast<LPARAM>(L"yyyy'-'MM'-'dd"));
    setPickerMin(bp.checkIn, today);
    setPickerDate(bp.checkIn, today);
    setPickerMin(bp.checkOut, today.addDays(1));
    setPickerDate(bp.checkOut, today.addDays(1));
}

static void buildBookingsPage() {
    const int P = PAGE_BOOKINGS;
    const int h = CLIENT_H - TOP - 20 - 140 - 16;
    card(P, LEFT, TOP, RIGHT - LEFT, h, L"All bookings   (click one to select it)");
    g_search = add(P, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, RIGHT - 14 - 320, TOP + 8, 320, 28, IDC_SEARCH,
                   nullptr, WS_EX_CLIENTEDGE);
    SendMessageW(g_search, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Search by name or mobile number"));
    g_bookings = makeList(P, LEFT + 14, TOP + 44, RIGHT - LEFT - 28, h - 58, IDC_BOOKINGS,
                          {{L"Booking", 70}, {L"Guest", 130}, {L"Mobile", 115}, {L"Room", 55}, {L"Check-in", 95},
                           {L"Check-out", 95}, {L"Nights", 55}, {L"Customer", 135}, {L"Total (EGP)", 95},
                           {L"Status", 95}}, 9);

    const int y = TOP + h + 16;
    card(P, LEFT, y, RIGHT - LEFT, 140, L"Selected booking");
    const int bx = RIGHT - 20 - 4 * 130 - 3 * 10;
    g_selTitle = label(P, L"", LEFT + 20, y + 44, bx - LEFT - 40, 30, f.total);
    g_selInfo  = label(P, L"", LEFT + 20, y + 80, bx - LEFT - 40, 46);
    g_btnCheckIn  = button(P, L"Check in",       bx,           y + 60, 130, 44, IDC_BTN_CHECKIN,  Color::Green);
    g_btnCheckOut = button(P, L"Check out",      bx + 140,     y + 60, 130, 44, IDC_BTN_CHECKOUT, Color::Blue);
    g_btnCancel   = button(P, L"Cancel booking", bx + 280,     y + 60, 130, 44, IDC_BTN_CANCEL,   Color::Red);
    g_btnDetails  = button(P, L"Details",        bx + 420,     y + 60, 130, 44, IDC_BTN_DETAILS,  Color::Card);
}

static void buildRoomsPage() {
    const int P = PAGE_ROOMS;
    card(P, LEFT, TOP, RIGHT - LEFT, 330, L"Rooms   (click one to see its description)");
    g_rooms = makeList(P, LEFT + 14, TOP + 44, RIGHT - LEFT - 28, 272, IDC_ROOMS,
                       {{L"Room", 70}, {L"Type", 90}, {L"Guests", 70}, {L"Price / night", 120},
                        {L"Right now", 100}, {L"Next stay", 210}, {L"View", 280}}, 4);

    const int y = TOP + 346;
    card(P, LEFT, y, RIGHT - LEFT, CLIENT_H - y - 20, L"Room details");
    g_roomTitle = label(P, L"", LEFT + 20, y + 44, 700, 32, f.total);
    g_roomDesc  = label(P, L"", LEFT + 20, y + 84, 700, 48);
    g_roomInfo  = label(P, L"", LEFT + 20, y + 138, 700, 24, f.bold);
    g_roomNext  = label(P, L"", LEFT + 20, y + 172, 700, CLIENT_H - y - 20 - 186, nullptr, Color::Muted);
    g_btnBookRoom = button(P, L"Book this room", RIGHT - 20 - 200, y + 44, 200, 48, IDC_BTN_BOOK_ROOM, Color::Blue);
}

static void buildSidebar() {
    const wchar_t* names[PAGE_COUNT] = {L"Dashboard", L"New booking", L"Bookings", L"Rooms"};
    for (int i = 0; i < PAGE_COUNT; ++i) {
        g_nav[i] = add(-1, L"BUTTON", names[i], BS_OWNERDRAW, 12, 120 + i * 52, SIDEBAR_W - 24, 44, IDC_NAV + i, f.nav);
    }
}

static void fill(HDC dc, const RECT& r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

static void roundRect(HDC dc, const RECT& r, COLORREF fillColor, COLORREF border, int radius) {
    HBRUSH b = CreateSolidBrush(fillColor);
    HPEN p = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, S(radius), S(radius));
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(b); DeleteObject(p);
}

static void text(HDC dc, const std::wstring& s, RECT r, HFONT font, COLORREF color,
                 UINT flags = DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS) {
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    HGDIOBJ old = SelectObject(dc, font);
    DrawTextW(dc, s.c_str(), -1, &r, flags | DT_NOPREFIX);
    SelectObject(dc, old);
}

static void paintDashboardCards(HDC dc) {
    HotelManager& hotel = HotelManager::getInstance();
    Date today = Date::today();
    int rooms = static_cast<int>(hotel.getRooms().size());
    struct Stat { std::wstring title, value, note; COLORREF color; };
    Stat stats[5] = {
        {L"Available tonight", std::to_wstring(hotel.countAvailableRooms(today, today.addDays(1))),
         L"of " + std::to_wstring(rooms) + L" rooms", Color::Green},
        {L"Occupied now", std::to_wstring(hotel.countOccupied()), L"guests checked in", Color::Red},
        {L"Arrivals today", std::to_wstring(hotel.countArrivals(today)), L"waiting for check-in", Color::Amber},
        {L"Active bookings", std::to_wstring(hotel.countActiveBookings()), L"pending, confirmed, in house", Color::Blue},
        {L"Revenue", widen(money(hotel.totalRevenue())), L"EGP from paid bookings", Color::Purple},
    };
    const int gap = 16, w = (RIGHT - LEFT - 4 * gap) / 5;
    for (int i = 0; i < 5; ++i) {
        int x = LEFT + i * (w + gap);
        roundRect(dc, R(x, TOP, w, 112), Color::Card, Color::Border, 14);
        fill(dc, R(x + 18, TOP + 18, 4, 22), stats[i].color);
        text(dc, stats[i].title, R(x + 30, TOP + 16, w - 40, 26), f.caption, Color::Muted);
        text(dc, stats[i].value, R(x + 18, TOP + 44, w - 30, 40), f.big, stats[i].color);
        text(dc, stats[i].note, R(x + 18, TOP + 84, w - 30, 20), f.caption, Color::Muted);
    }
}

static void paintWindow(HDC dc, const RECT& client) {
    static const wchar_t* titles[PAGE_COUNT] = {L"Dashboard", L"New booking", L"Bookings", L"Rooms"};
    static const wchar_t* subtitles[PAGE_COUNT] = {
        L"Today's overview of the hotel",
        L"Fill in the guest, the dates and the room. The price updates as you go.",
        L"Every booking. Select one to check it in, check it out or cancel it.",
        L"All rooms with their description and upcoming stays"};

    fill(dc, client, Color::Page);

    RECT side{0, 0, S(SIDEBAR_W), client.bottom};
    fill(dc, side, Color::Sidebar);
    text(dc, L"Nile View", R(24, 26, SIDEBAR_W - 30, 34), f.brand, RGB(255, 255, 255));
    text(dc, L"Hotel booking system", R(24, 60, SIDEBAR_W - 30, 22), f.caption, Color::SidebarMute);
    RECT foot{S(24), client.bottom - S(70), S(SIDEBAR_W - 10), client.bottom - S(20)};
    text(dc, L"Today\n" + W(Date::today()), foot, f.caption, Color::SidebarMute, DT_LEFT | DT_WORDBREAK);

    text(dc, titles[g_page], R(LEFT, 14, 600, 38), f.title, Color::Text);
    text(dc, subtitles[g_page], R(LEFT, 50, RIGHT - LEFT, 24), f.normal, Color::Muted);

    if (g_page == PAGE_DASHBOARD) paintDashboardCards(dc);
    for (const Card& c : g_cards[g_page]) {
        roundRect(dc, c.r, Color::Card, Color::Border, 14);
        RECT t{c.r.left + S(20), c.r.top + S(10), c.r.right - S(20), c.r.top + S(38)};
        text(dc, c.title, t, f.bold, Color::Text);
    }
}

static void drawButton(const DRAWITEMSTRUCT* d) {
    HDC dc = d->hDC;
    RECT r = d->rcItem;
    bool pressed  = (d->itemState & ODS_SELECTED) != 0;
    bool disabled = (d->itemState & ODS_DISABLED) != 0;
    std::wstring caption = getText(d->hwndItem);

    for (int i = 0; i < PAGE_COUNT; ++i) {
        if (d->hwndItem != g_nav[i]) continue;
        fill(dc, r, Color::Sidebar);
        bool active = (i == g_page);
        if (active || pressed) roundRect(dc, r, active ? Color::Blue : RGB(31, 41, 55),
                                         active ? Color::Blue : RGB(31, 41, 55), 10);
        RECT t = r; t.left += S(18);
        text(dc, caption, t, f.nav, active ? RGB(255, 255, 255) : Color::SidebarText);
        return;
    }

    fill(dc, r, Color::Card);
    COLORREF base = g_buttonColor.count(d->hwndItem) ? g_buttonColor[d->hwndItem] : Color::Blue;
    bool outline = (base == Color::Card);
    COLORREF bg, fg, border;
    if (disabled)      { bg = Color::Disabled; fg = RGB(156, 163, 175); border = Color::Disabled; }
    else if (outline)  { bg = pressed ? Color::Page : Color::Card; fg = Color::Text; border = RGB(203, 213, 225); }
    else {
        bg = pressed ? RGB(GetRValue(base) * 4 / 5, GetGValue(base) * 4 / 5, GetBValue(base) * 4 / 5) : base;
        fg = RGB(255, 255, 255); border = bg;
    }
    roundRect(dc, r, bg, border, 10);
    std::wstring shown;
    for (size_t i = 0; i < caption.size(); ++i) {
        shown += caption[i];
        if (caption[i] == L'&' && i + 1 < caption.size() && caption[i + 1] == L'&') ++i;
    }
    text(dc, shown, r, f.bold, fg, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
}

static LRESULT customDrawList(NMLVCUSTOMDRAW* cd) {
    switch (cd->nmcd.dwDrawStage) {
        case CDDS_PREPAINT:     return CDRF_NOTIFYITEMDRAW;
        case CDDS_ITEMPREPAINT: return CDRF_NOTIFYSUBITEMDRAW;
        case CDDS_ITEMPREPAINT | CDDS_SUBITEM: {
            HWND lv = cd->nmcd.hdr.hwndFrom;
            cd->clrText = Color::Text;
            auto it = g_statusColumn.find(lv);
            if (it != g_statusColumn.end() && cd->iSubItem == it->second)
                cd->clrText = statusColor(cellText(lv, static_cast<int>(cd->nmcd.dwItemSpec), cd->iSubItem));
            return CDRF_NEWFONT;
        }
    }
    return CDRF_DODEFAULT;
}

static void createControls() {
    buildSidebar();
    buildDashboard();
    buildBookPage();
    buildBookingsPage();
    buildRoomsPage();
    appendLog(L"Welcome! Every time a booking changes, the guest, housekeeping and accounting are notified here.\n");
    appendLog(L"Saved bookings loaded: " + std::to_wstring(g_savedBookings) + L"\n\n");
    refreshAll();
    showPage(PAGE_DASHBOARD);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            g_hwnd = hwnd;
            createControls();
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            HDC mem = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            HGDIOBJ old = SelectObject(mem, bmp);
            paintWindow(mem, rc);
            BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
            SelectObject(mem, old);
            DeleteObject(bmp);
            DeleteDC(mem);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DRAWITEM:
            drawButton(reinterpret_cast<const DRAWITEMSTRUCT*>(lParam));
            return TRUE;

        case WM_CTLCOLORSTATIC: {
            HDC dc = reinterpret_cast<HDC>(wParam);
            HWND ctl = reinterpret_cast<HWND>(lParam);
            auto it = g_textColor.find(ctl);
            SetTextColor(dc, it != g_textColor.end() ? it->second : Color::Text);
            SetBkColor(dc, Color::Card);
            return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam), code = HIWORD(wParam);
            if (id >= IDC_NAV && id < IDC_NAV + PAGE_COUNT) showPage(id - IDC_NAV);
            else if (id == IDC_ROOM && code == CBN_SELCHANGE) updateBookingPreview();
            else if (id == IDC_PHONE && code == EN_CHANGE) { updateCustomerInfo(); updateBookingPreview(); }
            else if (id == IDC_SEARCH && code == EN_CHANGE) refreshBookingsList();
            else if (id == IDC_LOYALTY && code == BN_CLICKED) { g_autoLoyalty = false; updateBookingPreview(); }
            else if (id >= IDC_EXTRA1 && id <= IDC_EXTRA4 && code == BN_CLICKED) updateBookingPreview();
            else if (id == IDC_BOOK) onBook();
            else if (id == IDC_BTN_CHECKIN || id == IDC_BTN_CHECKOUT || id == IDC_BTN_CANCEL) onChangeStatus(id);
            else if (id == IDC_BTN_DETAILS) onDetails();
            else if (id == IDC_BTN_BOOK_ROOM) onBookThisRoom();
            return 0;
        }

        case WM_NOTIFY: {
            NMHDR* n = reinterpret_cast<NMHDR*>(lParam);
            if (n->code == NM_CUSTOMDRAW && g_statusColumn.count(n->hwndFrom))
                return customDrawList(reinterpret_cast<NMLVCUSTOMDRAW*>(lParam));
            if (n->code == DTN_DATETIMECHANGE && (n->idFrom == IDC_CHECKIN || n->idFrom == IDC_CHECKOUT))
                onDatesChanged(n->idFrom == IDC_CHECKIN);
            else if (n->code == LVN_ITEMCHANGED && n->idFrom == IDC_BOOKINGS)
                updateSelectionBar();
            else if (n->code == LVN_ITEMCHANGED && n->idFrom == IDC_ROOMS)
                updateRoomDetails();
            else if (n->code == NM_DBLCLK && n->idFrom == IDC_BOOKINGS)
                onDetails();
            else if (n->code == NM_DBLCLK && n->idFrom == IDC_ROOMS)
                onBookThisRoom();
            else if (n->code == NM_DBLCLK && n->idFrom == IDC_UPCOMING) {
                int id = selectedKey(g_upcoming);
                if (id > 0) { showPage(PAGE_BOOKINGS); selectKey(g_bookings, id); updateSelectionBar(); }
            }
            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static HFONT makeFont(int size, int weight) {
    return CreateFontW(-S(size), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}

int main() {
    DWORD processes[2];
    if (GetConsoleProcessList(processes, 2) == 1) FreeConsole();

    SetProcessDPIAware();
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_DATE_CLASSES | ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);

    g_oldCout = std::cout.rdbuf(g_logBuffer.rdbuf());

    HotelManager::getInstance().addDefaultRooms();
    g_savedBookings = HotelManager::getInstance().useStorage("bookings.csv");

    HDC screen = GetDC(nullptr);
    double dpiScale = GetDeviceCaps(screen, LOGPIXELSY) / 96.0;
    ReleaseDC(nullptr, screen);
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    double fit = std::min((work.right - work.left - 20) / static_cast<double>(CLIENT_W),
                          (work.bottom - work.top - 50) / static_cast<double>(CLIENT_H));
    g_scale = std::min(dpiScale, fit);

    f.normal = makeFont(15, FW_NORMAL);
    f.bold   = makeFont(15, FW_SEMIBOLD);
    f.caption  = makeFont(13, FW_NORMAL);
    f.nav    = makeFont(16, FW_SEMIBOLD);
    f.title  = makeFont(28, FW_SEMIBOLD);
    f.brand  = makeFont(24, FW_BOLD);
    f.total  = makeFont(20, FW_SEMIBOLD);
    f.big    = makeFont(30, FW_SEMIBOLD);

    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = inst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon         = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"NileViewHotelWindow";
    RegisterClassExW(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT rc{0, 0, S(CLIENT_W), S(CLIENT_H)};
    AdjustWindowRect(&rc, style, FALSE);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Nile View Hotel  -  Booking System", style,
                                work.left + (work.right - work.left - w) / 2, work.top + (work.bottom - work.top - h) / 2,
                                w, h, nullptr, nullptr, inst, nullptr);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    std::cout.rdbuf(g_oldCout);
    for (HFONT font : {f.normal, f.bold, f.caption, f.nav, f.title, f.brand, f.total, f.big}) DeleteObject(font);
    return 0;
}
