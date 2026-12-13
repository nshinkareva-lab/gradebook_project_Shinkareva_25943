#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef WINVER
#define WINVER _WIN32_WINNT
#endif
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>

#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "report_factory.h"
#include "storage.h"

namespace {

enum Page { students, subjects, grades, reports };
enum ControlId { firstPageId = 100, addId = 200, reportId, tableId, removeId };

constexpr COLORREF canvasColor = RGB(245, 247, 250);
constexpr COLORREF railColor = RGB(236, 243, 241);
constexpr COLORREF ink = RGB(23, 35, 44);
constexpr COLORREF muted = RGB(68, 87, 100);
constexpr COLORREF green = RGB(19, 99, 85);
constexpr COLORREF rule = RGB(218, 227, 233);
constexpr COLORREF white = RGB(255, 255, 255);
constexpr COLORREF selection = RGB(223, 239, 234);
constexpr int tableTop = 317;

constexpr const wchar_t* pageNames[] = {
    L"Студенты", L"Дисциплины", L"Оценки и отчёты"
};
constexpr int pageCount = 3;
constexpr int tableColumnCount = 4;

struct ScoreColors {
    COLORREF text;
    COLORREF background;
};

ScoreColors scoreColors(double score) {
    if (score < 2.5) {
        return {RGB(158, 33, 39), RGB(255, 233, 234)};
    }
    if (score < 3.5) {
        return {RGB(137, 65, 16), RGB(254, 234, 215)};
    }
    if (score < 4.5) {
        return {RGB(100, 70, 0), RGB(255, 243, 181)};
    }
    return {RGB(21, 100, 57), RGB(220, 244, 230)};
}

std::string today() {
    SYSTEMTIME now{};
    GetLocalTime(&now);

    std::ostringstream date;
    date << std::setfill('0') << std::setw(4) << now.wYear << '-'
         << std::setw(2) << now.wMonth << '-' << std::setw(2) << now.wDay;
    return date.str();
}

std::filesystem::path journalPath() {
    wchar_t folder[MAX_PATH]{};

    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr,
                               SHGFP_TYPE_CURRENT, folder))) {
        throw std::runtime_error("Could not locate LocalAppData");
    }

    return std::filesystem::path(folder) / L"Gradebook25943" / L"journal.txt";
}

std::wstring wide(const std::string& value) {
    if (value.empty()) {
        return {};
    }

    const int size = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0);

    if (!size) {
        throw std::runtime_error("Invalid UTF-8 text");
    }

    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                        static_cast<int>(value.size()), result.data(), size);
    return result;
}

std::string readField(HWND field) {
    wchar_t text[201]{};
    std::wstring value(text, GetWindowTextW(field, text, 201));

    const std::size_t first = value.find_first_not_of(L" \t");
    if (first == std::wstring::npos) {
        return {};
    }

    value = value.substr(first, value.find_last_not_of(L" \t") - first + 1);

    const int size = WideCharToMultiByte(
        CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);

    if (!size) {
        throw std::runtime_error("Invalid Unicode text");
    }

    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
                        static_cast<int>(value.size()), result.data(), size,
                        nullptr, nullptr);
    return result;
}

template <typename Records>
int nextId(const Records& records) {
    int last = 0;
    for (const auto& record : records) {
        last = std::max(last, record.getId());
    }

    if (last == std::numeric_limits<int>::max()) {
        throw std::overflow_error("No record IDs remain");
    }

    return last + 1;
}

void addDefaultSubjects(Journal& journal, const JournalStorage& storage) {
    const char* names[] = {
        "Методы алгебры и анализа", "Основы ООП", "Операционные системы"
    };
    bool added = false;

    for (const char* name : names) {
        const std::vector<Subject>& subjects = journal.getSubjects();
        const bool exists = std::any_of(subjects.begin(), subjects.end(),
            [name](const Subject& subject) { return subject.getName() == name; });

        if (!exists) {
            journal.addSubject(Subject(nextId(subjects), name));
            added = true;
        }
    }

    if (added) {
        storage.save(journal);
    }
}

void addOption(HWND combo, const std::wstring& label, int value) {
    const LRESULT index = SendMessageW(
        combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));

    if (index < 0 || SendMessageW(combo, CB_SETITEMDATA, index, value) == CB_ERR) {
        throw std::runtime_error("Could not add an option");
    }
}

int selectedValue(HWND combo) {
    const LRESULT index = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    return index == CB_ERR ? -1
                           : static_cast<int>(SendMessageW(combo, CB_GETITEMDATA, index, 0));
}

void roundedRect(HDC dc, const RECT& rect, int radius, COLORREF fill, COLORREF outline) {
    const int saved = SaveDC(dc);
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SelectObject(dc, GetStockObject(DC_PEN));
    SetDCBrushColor(dc, fill);
    SetDCPenColor(dc, outline);
    RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, radius, radius);
    RestoreDC(dc, saved);
}

class JournalWindow {
public:
    explicit JournalWindow(const JournalStorage& storage)
        : storage_(storage), journal_(storage.load()) {
        addDefaultSubjects(journal_, storage_);
    }

    ~JournalWindow() {
        DeleteObject(font_);
        DeleteObject(labelFont_);
        DeleteObject(titleFont_);
        DeleteObject(metricFont_);
        DeleteObject(canvasBrush_);
        DeleteObject(railBrush_);
    }

    static LRESULT CALLBACK handleMessage(
        HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        JournalWindow* self = reinterpret_cast<JournalWindow*>(
            GetWindowLongPtrW(window, GWLP_USERDATA));

        if (message == WM_NCCREATE) {
            const auto* creation = reinterpret_cast<const CREATESTRUCTW*>(lParam);
            self = static_cast<JournalWindow*>(creation->lpCreateParams);
            self->window_ = window;
            self->dpi_ = GetDpiForWindow(window);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }

        if (self == nullptr) {
            return DefWindowProcW(window, message, wParam, lParam);
        }

        try {
            return self->dispatch(message, wParam, lParam);
        } catch (const std::exception&) {
            MessageBoxW(window, L"Не удалось выполнить операцию с журналом.",
                        L"Электронный журнал", MB_OK | MB_ICONERROR);
            return message == WM_CREATE ? -1 : 0;
        }
    }

private:
    int px(int logical) const {
        return MulDiv(logical, dpi_, 96);
    }

    RECT rect(int x, int y, int width, int height) const {
        return {px(x), px(y), px(x + width), px(y + height)};
    }

    void place(HWND control, int x, int y, int width, int height) const {
        MoveWindow(control, px(x), px(y), px(width), px(height), TRUE);
    }

    HWND control(const wchar_t* type, const wchar_t* title, DWORD style,
                 int id = 0, DWORD extended = 0) {
        const HWND result = CreateWindowExW(
            extended, type, title, WS_CHILD | style, 0, 0, 0, 0,
            window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr), nullptr);

        if (!result) {
            throw std::runtime_error("Could not create a window control");
        }

        return result;
    }

    HFONT makeFont(int size, int weight) const {
        return CreateFontW(-px(size), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    }

    void updateFonts() {
        const HFONT oldFont = font_;
        const HFONT oldLabel = labelFont_;
        const HFONT oldTitle = titleFont_;
        const HFONT oldMetric = metricFont_;

        font_ = makeFont(16, FW_NORMAL);
        labelFont_ = makeFont(15, FW_SEMIBOLD);
        titleFont_ = makeFont(33, FW_SEMIBOLD);
        metricFont_ = makeFont(27, FW_SEMIBOLD);

        for (HWND child = GetWindow(window_, GW_CHILD); child;
             child = GetWindow(child, GW_HWNDNEXT)) {
            SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(font_), FALSE);
        }

        SendMessageW(title_, WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), FALSE);
        SendMessageW(brand_, WM_SETFONT, reinterpret_cast<WPARAM>(labelFont_), FALSE);

        for (HWND header : headers_) {
            SendMessageW(header, WM_SETFONT, reinterpret_cast<WPARAM>(labelFont_), FALSE);
        }
        for (HWND metric : metrics_) {
            SendMessageW(metric, WM_SETFONT, reinterpret_cast<WPARAM>(metricFont_), FALSE);
        }

        for (HWND field : fields_) {
            SendMessageW(field, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                         MAKELPARAM(px(8), px(8)));
        }

        DeleteObject(oldFont);
        DeleteObject(oldLabel);
        DeleteObject(oldTitle);
        DeleteObject(oldMetric);
    }

    void createControls() {
        canvasBrush_ = CreateSolidBrush(canvasColor);
        railBrush_ = CreateSolidBrush(railColor);
        brand_ = control(L"STATIC", L"Журнал успеваемости", WS_VISIBLE | SS_CENTERIMAGE);
        title_ = control(L"STATIC", L"", WS_VISIBLE | SS_CENTERIMAGE);
        status_ = control(L"STATIC", L"", WS_VISIBLE | SS_CENTERIMAGE);

        for (int i = 0; i < pageCount; ++i) {
            navigation_[i] = control(L"BUTTON", pageNames[i], WS_VISIBLE | WS_TABSTOP |
                                      BS_OWNERDRAW, firstPageId + i);
        }

        constexpr const wchar_t* metricNames[] = {L"Студентов", L"Оценок", L"Средний балл"};
        for (int i = 0; i < 3; ++i) {
            metricLabels_[i] = control(L"STATIC", metricNames[i], WS_VISIBLE | SS_CENTERIMAGE);
            metrics_[i] = control(L"STATIC", L"", WS_VISIBLE | SS_CENTERIMAGE);
        }

        table_ = control(WC_LISTVIEWW, L"", WS_VISIBLE | WS_TABSTOP | LVS_REPORT |
                         LVS_SINGLESEL | LVS_NOCOLUMNHEADER | LVS_SHOWSELALWAYS |
                         LVS_OWNERDRAWFIXED, tableId);
        ListView_SetExtendedListViewStyle(table_, LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT);
        ListView_SetTextColor(table_, ink);
        ListView_SetBkColor(table_, white);
        ListView_SetTextBkColor(table_, CLR_NONE);

        for (HWND& header : headers_) {
            header = control(L"STATIC", L"", SS_CENTERIMAGE);
        }

        for (int i = 0; i < 3; ++i) {
            labels_[i] = control(L"STATIC", L"", SS_CENTERIMAGE);
            gradeFields_[i] = control(L"COMBOBOX", L"",
                                      WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST);

            if (i < 2) {
                fields_[i] = control(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
                                     0, WS_EX_CLIENTEDGE);
                SendMessageW(fields_[i], EM_SETLIMITTEXT, 200, 0);
            }
        }

        add_ = control(L"BUTTON", L"Добавить", WS_TABSTOP | BS_OWNERDRAW, addId);
        remove_ = control(L"BUTTON", L"Удалить", WS_TABSTOP | BS_OWNERDRAW, removeId);
        reportChoice_ = control(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST, reportId);

        addOption(reportChoice_, L"Журнал оценок", grades);
        addOption(reportChoice_, L"Средние по студентам", reports);
        addOption(reportChoice_, L"Средние по дисциплинам", reports);
        SendMessageW(reportChoice_, CB_SETCURSEL, 0, 0);

        updateFonts();
        showPage();
    }

    void layout() {
        if (!table_ || !remove_) {
            return;
        }

        RECT bounds{};
        GetClientRect(window_, &bounds);
        const int right = MulDiv(bounds.right, 96, dpi_);
        const int bottom = MulDiv(bounds.bottom, 96, dpi_);
        constexpr int left = 30;
        const int width = right - 2 * left;
        const int tableEnd = bottom - (page_ == reports ? 51 : 151);

        place(brand_, left, 19, 186, 36);
        for (int i = 0; i < pageCount; ++i) {
            place(navigation_[i], left + 202 + i * 166, 17, 158, 40);
        }
        place(title_, left, 93, width - 230, 48);
        place(reportChoice_, right - left - 213, 106, 213, 150);

        const int cardWidth = (width - 32) / 3;
        for (int i = 0; i < 3; ++i) {
            const int x = left + i * (cardWidth + 16) + 18;
            place(metricLabels_[i], x, 175, cardWidth - 36, 22);
            place(metrics_[i], x, 198, cardWidth - 36, 43);
        }

        place(table_, left + 9, tableTop, width - 18, tableEnd - tableTop - 8);
        place(status_, left + 3, bottom - 35, width - 6, 25);

        const int dataWidth = width - 41;
        const int ratios[][4] = {
            {12, 62, 26, 0}, {12, 88, 0, 0}, {30, 39, 12, 19}, {60, 16, 24, 0}
        };
        int columnX = left + 9;

        for (int i = 0; i < columnCount_; ++i) {
            const int columnWidth = dataWidth * ratios[page_][i] / 100;
            ListView_SetColumnWidth(table_, i, px(columnWidth));
            place(headers_[i], columnX + 12, 278, columnWidth - 14, 33);
            columnX += columnWidth;
        }

        const int formY = bottom - 131;
        const int addX = right - left - (page_ == grades ? 229 : 120);
        const int inputWidth = addX - left - 46;
        const int first = page_ == grades ? (inputWidth - 82) / 2 : (inputWidth * 62) / 100;
        const int second = page_ == grades ? first : inputWidth - first - 12;
        const int x[] = {left + 16, left + 28 + first, left + 40 + first + second};
        const int fieldWidth[] = {first, second, 70};

        for (int i = 0; i < 3; ++i) {
            place(labels_[i], x[i], formY + 9, fieldWidth[i], 21);
            place(gradeFields_[i], x[i], formY + 35, fieldWidth[i], 180);

            if (i < 2) {
                const int editWidth = page_ == subjects ? inputWidth : fieldWidth[i];
                place(fields_[i], x[i], formY + 35, editWidth, 34);
            }
        }

        place(add_, addX, formY + 34, 102, 36);
        place(remove_, addX + 110, formY + 34, 102, 36);
        InvalidateRect(window_, nullptr, FALSE);
    }

    void paint() {
        PAINTSTRUCT state{};
        const HDC dc = BeginPaint(window_, &state);

        RECT bounds{};
        GetClientRect(window_, &bounds);
        FillRect(dc, &bounds, canvasBrush_);

        const RECT header{0, 0, bounds.right, px(74)};
        FillRect(dc, &header, railBrush_);

        const int right = MulDiv(bounds.right, 96, dpi_);
        const int bottom = MulDiv(bounds.bottom, 96, dpi_);
        constexpr int left = 30;
        const int width = right - 2 * left;
        const int tableEnd = bottom - (page_ == reports ? 51 : 151);
        const int cardWidth = (width - 32) / 3;

        for (int i = 0; i < 3; ++i) {
            const int x = left + i * (cardWidth + 16);
            roundedRect(dc, rect(x, 160, cardWidth, 92), px(18), white, rule);
        }

        roundedRect(dc, rect(left, 270, width, tableEnd - 270), px(18), white, rule);

        if (page_ != reports) {
            roundedRect(dc, rect(left, bottom - 131, width, 87), px(18), white, rule);
        }

        EndPaint(window_, &state);
    }

    LRESULT colorLabel(HDC dc, HWND label) const {
        if (label == brand_) {
            SetTextColor(dc, ink);
            SetBkColor(dc, railColor);
            return reinterpret_cast<LRESULT>(railBrush_);
        }

        if (label == title_ || label == status_) {
            SetTextColor(dc, label == title_ ? ink : muted);
            SetBkColor(dc, canvasColor);
            return reinterpret_cast<LRESULT>(canvasBrush_);
        }

        const bool metric = std::find(std::begin(metrics_), std::end(metrics_), label) !=
                            std::end(metrics_);
        SetTextColor(dc, metric ? ink : muted);
        SetBkColor(dc, white);
        return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
    }

    bool drawButton(const DRAWITEMSTRUCT& item) const {
        const int id = static_cast<int>(item.CtlID);
        const bool nav = id >= firstPageId && id < firstPageId + pageCount;

        if (!nav && id != addId && id != removeId) {
            return false;
        }

        const bool disabled = (item.itemState & ODS_DISABLED) != 0;
        const bool pressed = (item.itemState & ODS_SELECTED) != 0;
        const bool active = nav && id - firstPageId == navigationPage();
        const HDC dc = item.hDC;

        FillRect(dc, &item.rcItem, nav ? railBrush_ :
                static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));

        COLORREF fill = disabled ? RGB(224, 232, 232) : green;
        if (nav) {
            fill = active || pressed ? RGB(209, 229, 222) : railColor;
        } else if (id == removeId) {
            fill = disabled ? RGB(241, 243, 245) : RGB(255, 238, 238);
        } else if (pressed) {
            fill = RGB(12, 80, 68);
        }

        const COLORREF outline = id == removeId && !disabled ? RGB(238, 199, 199) : fill;
        roundedRect(dc, item.rcItem, px(13), fill, outline);

        RECT text = item.rcItem;
        text.left += nav ? px(15) : 0;
        SetBkMode(dc, TRANSPARENT);

        COLORREF textColor = disabled ? muted : white;
        if (nav) {
            textColor = active ? green : ink;
        } else if (id == removeId && !disabled) {
            textColor = RGB(145, 42, 44);
        }
        SetTextColor(dc, textColor);

        const HGDIOBJ previous = SelectObject(dc, labelFont_);
        const wchar_t* wording = nav ? pageNames[id - firstPageId] :
                                   (id == removeId ? L"Удалить" : L"Добавить");
        DrawTextW(dc, wording, -1, &text,
                  (nav ? DT_LEFT : DT_CENTER) | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dc, previous);

        if (item.itemState & ODS_FOCUS) {
            RECT focus = item.rcItem;
            InflateRect(&focus, -px(4), -px(4));
            DrawFocusRect(dc, &focus);
        }

        return true;
    }

    void drawTableRow(const DRAWITEMSTRUCT& item) const {
        if (item.itemID == static_cast<UINT>(-1)) {
            return;
        }

        const int row = static_cast<int>(item.itemID);
        const HDC dc = item.hDC;
        const int saved = SaveDC(dc);
        const bool selected = (item.itemState & ODS_SELECTED) != 0;
        const COLORREF background = selected ? selection :
                                    (row % 2 == 0 ? white : RGB(247, 250, 249));

        SetDCBrushColor(dc, background);
        FillRect(dc, &item.rcItem, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        SetBkMode(dc, TRANSPARENT);
        SelectObject(dc, font_);

        int x = item.rcItem.left;

        for (int column = 0; column < columnCount_; ++column) {
            const int width = ListView_GetColumnWidth(table_, column);
            RECT cell{x + px(12), item.rcItem.top, x + width - px(8), item.rcItem.bottom};
            x += width;

            wchar_t label[256]{};
            ListView_GetItemText(table_, row, column, label, 256);

            if (column == scoreColumn_ && item.itemID < scores_.size() && scores_[row]) {
                const ScoreColors colors = scoreColors(*scores_[row]);
                RECT badge = cell;
                badge.top += px(5);
                badge.bottom -= px(5);
                badge.right = std::min(badge.right, badge.left + px(61));

                roundedRect(dc, badge, px(12), colors.background, colors.background);
                SetTextColor(dc, colors.text);
                DrawTextW(dc, label, -1, &badge, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            } else {
                SetTextColor(dc, ink);
                DrawTextW(dc, label, -1, &cell,
                          DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            }
        }

        RestoreDC(dc, saved);
    }

    void refreshMetrics() const {
        SetWindowTextW(metrics_[0], std::to_wstring(journal_.getStudents().size()).c_str());
        const std::vector<Grade>& scores = journal_.getGrades();
        SetWindowTextW(metrics_[1], std::to_wstring(scores.size()).c_str());

        if (scores.empty()) {
            SetWindowTextW(metrics_[2], L"—");
            return;
        }

        double sum = 0.0;
        for (const Grade& grade : scores) {
            sum += grade.getValue();
        }

        std::ostringstream average;
        average << std::fixed << std::setprecision(2) << sum / scores.size();
        SetWindowTextW(metrics_[2], wide(average.str()).c_str());
    }

    void updateRemoveButton() const {
        if (remove_) {
            EnableWindow(remove_, page_ == grades &&
                                  ListView_GetNextItem(table_, -1, LVNI_SELECTED) >= 0);
        }
    }

    void removeSelectedGrade() {
        const int row = ListView_GetNextItem(table_, -1, LVNI_SELECTED);
        if (page_ != grades || row < 0) {
            return;
        }

        if (MessageBoxW(window_, L"Удалить выбранную оценку?", L"Удаление оценки",
                        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
            return;
        }

        Journal updated = journal_;
        updated.removeGrade(static_cast<std::size_t>(row));
        storage_.save(updated);
        journal_ = std::move(updated);

        refreshTable();
        SetWindowTextW(status_, L"Оценка удалена.");
    }

    Page navigationPage() const {
        return page_ == reports ? grades : page_;
    }

    void showPage() {
        SetWindowTextW(title_, pageNames[navigationPage()]);

        for (HWND button : navigation_) {
            InvalidateRect(button, nullptr, TRUE);
        }

        constexpr const wchar_t* captions[][3] = {
            {L"Имя студента", L"Группа", L""}, {L"Название дисциплины", L"", L""},
            {L"Студент", L"Дисциплина", L"Балл"}, {L"", L"", L""}
        };
        constexpr int fieldCounts[] = {2, 1, 3, 0};

        for (int i = 0; i < 3; ++i) {
            SetWindowTextW(labels_[i], captions[page_][i]);
            ShowWindow(labels_[i], i < fieldCounts[page_] ? SW_SHOW : SW_HIDE);
            ShowWindow(gradeFields_[i], page_ == grades ? SW_SHOW : SW_HIDE);

            if (i < 2) {
                SetWindowTextW(fields_[i], L"");
                const bool shown = page_ != grades && i < fieldCounts[page_];
                ShowWindow(fields_[i], shown ? SW_SHOW : SW_HIDE);
            }
        }

        ShowWindow(add_, page_ == reports ? SW_HIDE : SW_SHOW);
        ShowWindow(remove_, page_ == grades ? SW_SHOW : SW_HIDE);
        ShowWindow(reportChoice_, navigationPage() == grades ? SW_SHOW : SW_HIDE);

        if (page_ == grades) {
            prepareGradeFields();
        } else {
            EnableWindow(add_, TRUE);
        }

        refreshTable();
    }

    void prepareGradeFields() {
        for (HWND field : gradeFields_) {
            SendMessageW(field, CB_RESETCONTENT, 0, 0);
        }

        for (const Student& student : journal_.getStudents()) {
            addOption(gradeFields_[0], wide(student.getName()) + L" · №" +
                       std::to_wstring(student.getId()), student.getId());
        }

        for (const Subject& subject : journal_.getSubjects()) {
            addOption(gradeFields_[1], wide(subject.getName()) + L" · №" +
                       std::to_wstring(subject.getId()), subject.getId());
        }

        for (int value = 2; value <= 5; ++value) {
            addOption(gradeFields_[2], std::to_wstring(value), value);
        }

        for (HWND field : gradeFields_) {
            SendMessageW(field, CB_SETCURSEL, 0, 0);
        }

        SendMessageW(gradeFields_[2], CB_SETCURSEL, 3, 0);
        EnableWindow(add_, !journal_.getStudents().empty() && !journal_.getSubjects().empty());
    }

    void setColumns(std::initializer_list<const wchar_t*> names, int scoreColumn = -1) {
        scoreColumn_ = scoreColumn;
        scores_.clear();
        ListView_DeleteAllItems(table_);

        while (ListView_DeleteColumn(table_, 0)) {
        }

        columnCount_ = static_cast<int>(names.size());
        int index = 0;

        for (const wchar_t* name : names) {
            LVCOLUMNW column{};
            column.mask = LVCF_WIDTH;
            column.cx = px(85);
            ListView_InsertColumn(table_, index, &column);
            SetWindowTextW(headers_[index], name);
            ++index;
        }

        for (int i = 0; i < tableColumnCount; ++i) {
            ShowWindow(headers_[i], i < columnCount_ ? SW_SHOW : SW_HIDE);
        }
    }

    void addRow(std::initializer_list<std::wstring> cells,
                std::optional<double> score = std::nullopt) {
        const int row = ListView_GetItemCount(table_);
        scores_.push_back(score);
        int column = 0;

        for (const std::wstring& cell : cells) {
            LVITEMW item{};
            item.mask = LVIF_TEXT;
            item.iItem = row;
            item.iSubItem = column;
            item.pszText = const_cast<wchar_t*>(cell.c_str());

            if (column++ == 0) {
                ListView_InsertItem(table_, &item);
            } else {
                ListView_SetItem(table_, &item);
            }
        }
    }

    void refreshTable() {
        switch (page_) {
        case students:
            setColumns({L"№", L"Имя студента", L"Группа"});
            for (const Student& student : journal_.getStudents()) {
                addRow({std::to_wstring(student.getId()), wide(student.getName()),
                        wide(student.getGroup())});
            }
            break;

        case subjects:
            setColumns({L"№", L"Дисциплина"});
            for (const Subject& subject : journal_.getSubjects()) {
                addRow({std::to_wstring(subject.getId()), wide(subject.getName())});
            }
            break;

        case grades:
            setColumns({L"Студент", L"Дисциплина", L"Балл", L"Дата"}, 2);
            for (const Grade& grade : journal_.getGrades()) {
                const Student* student = journal_.findStudent(grade.getStudentId());
                const Subject* subject = journal_.findSubject(grade.getSubjectId());
                const std::wstring date = grade.getDate().empty() ? L"—" : wide(grade.getDate());

                addRow({wide(student->getName()), wide(subject->getName()),
                        std::to_wstring(grade.getValue()), date}, grade.getValue());
            }
            break;

        case reports:
            showReport();
            break;
        }

        const int count = ListView_GetItemCount(table_);
        if (page_ == grades && !IsWindowEnabled(add_)) {
            SetWindowTextW(status_, L"Сначала добавь студента и дисциплину.");
        } else {
            SetWindowTextW(status_, (L"Записей: " + std::to_wstring(count)).c_str());
        }

        refreshMetrics();
        updateRemoveButton();
        layout();
    }

    void showReport() {
        const bool bySubject = SendMessageW(reportChoice_, CB_GETCURSEL, 0, 0) == 2;
        const StudentReportFactory byStudent;
        const SubjectReportFactory byDiscipline;
        const ReportFactory* factory = &byStudent;

        if (bySubject) {
            factory = &byDiscipline;
        }

        setColumns({bySubject ? L"Дисциплина" : L"Студент", L"Оценок", L"Средний балл"}, 2);

        for (const ReportRow& row : factory->build(journal_)) {
            std::string average = "—";

            if (row.average) {
                std::ostringstream text;
                text << std::fixed << std::setprecision(2) << *row.average;
                average = text.str();
            }

            addRow({wide(row.name), std::to_wstring(row.gradeCount), wide(average)}, row.average);
        }
    }

    void addRecord() {
        Journal updated = journal_;

        switch (page_) {
        case students: {
            const std::string name = readField(fields_[0]);
            const std::string group = readField(fields_[1]);

            if (name.empty() || group.empty()) {
                SetWindowTextW(status_, L"Заполни имя и группу.");
                return;
            }

            updated.addStudent(Student(nextId(updated.getStudents()), name, group));
            break;
        }

        case subjects: {
            const std::string name = readField(fields_[0]);

            if (name.empty()) {
                SetWindowTextW(status_, L"Введи название дисциплины.");
                return;
            }

            updated.addSubject(Subject(nextId(updated.getSubjects()), name));
            break;
        }

        case grades: {
            const int student = selectedValue(gradeFields_[0]);
            const int subject = selectedValue(gradeFields_[1]);
            const int value = selectedValue(gradeFields_[2]);

            if (student < 1 || subject < 1 || value < 2) {
                SetWindowTextW(status_, L"Выбери студента, дисциплину и балл.");
                return;
            }

            updated.addGrade(Grade(student, subject, value, today()));
            break;
        }

        case reports:
            return;
        }

        storage_.save(updated);
        journal_ = std::move(updated);

        if (page_ != grades) {
            SetWindowTextW(fields_[0], L"");
            SetWindowTextW(fields_[1], L"");
            SetFocus(fields_[0]);
        }

        refreshTable();
    }

    LRESULT dispatch(UINT message, WPARAM wParam, LPARAM lParam) {
        switch (message) {
        case WM_CREATE:
            createControls();
            return 0;

        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            const int event = HIWORD(wParam);

            if (id >= firstPageId && id < firstPageId + pageCount && event == BN_CLICKED) {
                page_ = static_cast<Page>(id - firstPageId);
                if (page_ == grades) {
                    page_ = static_cast<Page>(selectedValue(reportChoice_));
                }
                showPage();
            } else if (id == addId && event == BN_CLICKED) {
                addRecord();
            } else if (id == removeId && event == BN_CLICKED) {
                removeSelectedGrade();
            } else if (id == reportId && event == CBN_SELCHANGE) {
                page_ = static_cast<Page>(selectedValue(reportChoice_));
                showPage();
            }
            return 0;
        }

        case WM_CTLCOLORSTATIC:
            return colorLabel(reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam));

        case WM_MEASUREITEM: {
            auto* item = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
            if (item->CtlID == tableId) {
                item->itemHeight = px(36);
                return TRUE;
            }
            break;
        }

        case WM_DRAWITEM: {
            const auto& item = *reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            if (item.CtlID == tableId) {
                drawTableRow(item);
                return TRUE;
            }
            if (drawButton(item)) {
                return TRUE;
            }
            break;
        }

        case WM_NOTIFY: {
            const auto* notice = reinterpret_cast<const NMHDR*>(lParam);
            if (notice->hwndFrom == table_ && notice->code == LVN_ITEMCHANGED) {
                updateRemoveButton();
                return 0;
            }
            break;
        }

        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED) {
                layout();
            }
            return 0;

        case WM_GETMINMAXINFO: {
            auto* limits = reinterpret_cast<MINMAXINFO*>(lParam);
            limits->ptMinTrackSize = {px(870), px(655)};
            return 0;
        }

        case WM_DPICHANGED: {
            dpi_ = HIWORD(wParam);
            const auto* proposed = reinterpret_cast<const RECT*>(lParam);
            updateFonts();

            SetWindowPos(window_, nullptr, proposed->left, proposed->top,
                         proposed->right - proposed->left, proposed->bottom - proposed->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            layout();
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT:
            paint();
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }

        return DefWindowProcW(window_, message, wParam, lParam);
    }

    const JournalStorage& storage_;
    Journal journal_;
    Page page_ = students;
    UINT dpi_ = 96;
    int columnCount_ = 0;
    int scoreColumn_ = -1;
    std::vector<std::optional<double>> scores_;

    HWND window_ = nullptr;
    HWND brand_ = nullptr;
    HWND title_ = nullptr;
    HWND table_ = nullptr;
    HWND status_ = nullptr;
    HWND add_ = nullptr;
    HWND remove_ = nullptr;
    HWND reportChoice_ = nullptr;
    HWND navigation_[pageCount]{};
    HWND headers_[tableColumnCount]{};
    HWND metrics_[3]{};
    HWND metricLabels_[3]{};
    HWND labels_[3]{};
    HWND fields_[2]{};
    HWND gradeFields_[3]{};

    HFONT font_ = nullptr;
    HFONT labelFont_ = nullptr;
    HFONT titleFont_ = nullptr;
    HFONT metricFont_ = nullptr;
    HBRUSH canvasBrush_ = nullptr;
    HBRUSH railBrush_ = nullptr;
};

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    try {
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_LISTVIEW_CLASSES};
        if (!InitCommonControlsEx(&controls)) {
            throw std::runtime_error("Could not initialize the table");
        }

        const FileJournalStorage storage(journalPath());
        JournalWindow app(storage);

        WNDCLASSW definition{};
        definition.lpfnWndProc = JournalWindow::handleMessage;
        definition.hInstance = instance;
        definition.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        definition.lpszClassName = L"GradebookWindow";

        if (!RegisterClassW(&definition)) {
            throw std::runtime_error("Could not register the window");
        }

        const UINT dpi = GetDpiForSystem();
        const HWND window = CreateWindowExW(
            0, definition.lpszClassName, L"Журнал успеваемости",
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            CW_USEDEFAULT, CW_USEDEFAULT, MulDiv(1080, dpi, 96), MulDiv(755, dpi, 96),
            nullptr, nullptr, instance, &app);

        if (!window) {
            return 1;
        }

        ShowWindow(window, showCommand);

        MSG message{};
        BOOL result;
        while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
            if (!IsDialogMessageW(window, &message)) {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        }

        return result == -1 ? 1 : static_cast<int>(message.wParam);
    } catch (const std::exception&) {
        MessageBoxW(nullptr, L"Не удалось открыть журнал.",
                    L"Журнал успеваемости", MB_OK | MB_ICONERROR);
        return 1;
    }
}