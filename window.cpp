#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>

#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

#include "storage.h"

namespace {

constexpr int addButtonId = 100;
constexpr COLORREF sidebarColor = RGB(23, 35, 54);

std::filesystem::path journalPath() {
    wchar_t folder[MAX_PATH]{};

    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr,
                               SHGFP_TYPE_CURRENT, folder))) {
        throw std::runtime_error("Could not find LocalAppData");
    }

    return std::filesystem::path(folder) / L"Gradebook25943" / L"journal.txt";
}

std::wstring toWide(const std::string& value) {
    if (value.empty()) {
        return {};
    }

    const int size = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0);

    if (size == 0) {
        throw std::runtime_error("Invalid UTF-8 text");
    }

    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                        static_cast<int>(value.size()), result.data(), size);
    return result;
}

std::string readField(HWND field) {
    wchar_t text[201]{};
    const int length = GetWindowTextW(field, text, 201);
    std::wstring value(text, length);

    const std::size_t first = value.find_first_not_of(L" \t");
    if (first == std::wstring::npos) {
        return {};
    }

    value = value.substr(first, value.find_last_not_of(L" \t") - first + 1);

    const int size = WideCharToMultiByte(
        CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);

    if (size == 0) {
        throw std::runtime_error("Invalid Unicode text");
    }

    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
                        static_cast<int>(value.size()), result.data(), size,
                        nullptr, nullptr);
    return result;
}

class JournalWindow {
public:
    explicit JournalWindow(const JournalStorage& storage)
        : storage_(storage), journal_(storage.load()) {
    }

    ~JournalWindow() {
        DeleteObject(font_);
        DeleteObject(titleFont_);
        DeleteObject(sidebarBrush_);
    }

    static LRESULT CALLBACK handleMessage(
        HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        JournalWindow* self = reinterpret_cast<JournalWindow*>(
            GetWindowLongPtrW(window, GWLP_USERDATA));

        if (message == WM_NCCREATE) {
            const CREATESTRUCTW* creation =
                reinterpret_cast<const CREATESTRUCTW*>(lParam);
            self = static_cast<JournalWindow*>(creation->lpCreateParams);
            self->window_ = window;
            SetWindowLongPtrW(window, GWLP_USERDATA,
                              reinterpret_cast<LONG_PTR>(self));
        }

        if (self == nullptr) {
            return DefWindowProcW(window, message, wParam, lParam);
        }

        try {
            switch (message) {
            case WM_CREATE:
                self->createControls();
                return 0;

            case WM_COMMAND:
                if (LOWORD(wParam) == addButtonId && HIWORD(wParam) == BN_CLICKED) {
                    self->addStudent();
                    return 0;
                }
                break;

            case WM_CTLCOLORSTATIC: {
                const HWND label = reinterpret_cast<HWND>(lParam);
                if (label == self->brand_ || label == self->section_) {
                    const HDC dc = reinterpret_cast<HDC>(wParam);
                    SetTextColor(dc, RGB(245, 248, 252));
                    SetBkColor(dc, sidebarColor);
                    return reinterpret_cast<LRESULT>(self->sidebarBrush_);
                }
                break;
            }

            case WM_PAINT: {
                PAINTSTRUCT paint{};
                const HDC dc = BeginPaint(window, &paint);
                const RECT sidebar{0, 0, 205, 600};
                FillRect(dc, &sidebar, self->sidebarBrush_);
                EndPaint(window, &paint);
                return 0;
            }

            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            }
        } catch (const std::exception&) {
            MessageBoxW(window, L"Не удалось выполнить операцию с журналом.",
                        L"Электронный журнал", MB_OK | MB_ICONERROR);
            return message == WM_CREATE ? -1 : 0;
        }

        return DefWindowProcW(window, message, wParam, lParam);
    }

private:
    HWND control(const wchar_t* type, const wchar_t* text, DWORD style,
                 int x, int y, int width, int height, int id = 0,
                 DWORD extendedStyle = 0) {
        HWND child = CreateWindowExW(
            extendedStyle, type, text, WS_CHILD | WS_VISIBLE | style,
            x, y, width, height, window_,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr), nullptr);

        if (child == nullptr) {
            throw std::runtime_error("Could not create a window control");
        }

        SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
        return child;
    }

    void createControls() {
        sidebarBrush_ = CreateSolidBrush(sidebarColor);
        font_ = CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, 0, 0, 0, 0, L"Segoe UI");
        titleFont_ = CreateFontW(-30, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, 0, 0, 0, 0, L"Segoe UI");

        brand_ = control(L"STATIC", L"Электронный журнал", 0, 20, 32, 180, 26);
        section_ = control(L"STATIC", L"Студенты", 0, 20, 88, 180, 26);

        const HWND title = control(L"STATIC", L"Студенты", 0, 235, 27, 600, 42);
        SendMessageW(title, WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);

        table_ = control(WC_LISTVIEWW, L"",
                         LVS_REPORT | LVS_SINGLESEL | WS_TABSTOP,
                         235, 82, 610, 300, 0, WS_EX_CLIENTEDGE);

        ListView_SetExtendedListViewStyle(
            table_, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);

        wchar_t number[] = L"№";
        wchar_t name[] = L"Имя студента";
        wchar_t group[] = L"Группа";
        addColumn(0, number, 70);
        addColumn(1, name, 355);
        addColumn(2, group, 155);

        control(L"STATIC", L"Имя студента", 0, 235, 400, 290, 22);
        control(L"STATIC", L"Группа", 0, 550, 400, 150, 22);

        nameField_ = control(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
                             235, 425, 295, 30, 0, WS_EX_CLIENTEDGE);
        groupField_ = control(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
                              550, 425, 150, 30, 0, WS_EX_CLIENTEDGE);

        SendMessageW(nameField_, EM_SETLIMITTEXT, 200, 0);
        SendMessageW(groupField_, EM_SETLIMITTEXT, 200, 0);

        control(L"BUTTON", L"Добавить", WS_TABSTOP | BS_PUSHBUTTON,
                715, 425, 130, 30, addButtonId);

        status_ = control(L"STATIC", L"", 0, 235, 475, 610, 25);
        refreshTable();
    }

    void addColumn(int index, wchar_t* text, int width) {
        LVCOLUMNW column{};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.pszText = text;
        column.cx = width;
        ListView_InsertColumn(table_, index, &column);
    }

    void refreshTable() {
        ListView_DeleteAllItems(table_);
        int index = 0;

        for (const Student& student : journal_.getStudents()) {
            std::wstring id = std::to_wstring(student.getId());
            std::wstring name = toWide(student.getName());
            std::wstring group = toWide(student.getGroup());

            LVITEMW item{};
            item.mask = LVIF_TEXT;
            item.iItem = index;
            item.pszText = id.data();

            ListView_InsertItem(table_, &item);
            ListView_SetItemText(table_, index, 1, name.data());
            ListView_SetItemText(table_, index, 2, group.data());
            ++index;
        }

        SetWindowTextW(
            status_, (L"Всего студентов: " + std::to_wstring(index)).c_str());
    }

    void addStudent() {
        const std::string name = readField(nameField_);
        const std::string group = readField(groupField_);

        if (name.empty() || group.empty()) {
            SetWindowTextW(status_, L"Заполни имя и группу.");
            return;
        }

        int lastId = 0;
        for (const Student& student : journal_.getStudents()) {
            if (student.getId() > lastId) {
                lastId = student.getId();
            }
        }

        if (lastId == std::numeric_limits<int>::max()) {
            throw std::overflow_error("No student IDs remain");
        }

        Journal updated = journal_;
        updated.addStudent(Student(lastId + 1, name, group));
        storage_.save(updated);
        journal_ = std::move(updated);

        refreshTable();
        SetWindowTextW(nameField_, L"");
        SetWindowTextW(groupField_, L"");
        SetFocus(nameField_);
    }

    const JournalStorage& storage_;
    Journal journal_;

    HWND window_ = nullptr;
    HWND brand_ = nullptr;
    HWND section_ = nullptr;
    HWND table_ = nullptr;
    HWND nameField_ = nullptr;
    HWND groupField_ = nullptr;
    HWND status_ = nullptr;

    HBRUSH sidebarBrush_ = nullptr;
    HFONT font_ = nullptr;
    HFONT titleFont_ = nullptr;
};

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    try {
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
        definition.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        definition.lpszClassName = L"GradebookWindow";

        if (!RegisterClassW(&definition)) {
            throw std::runtime_error("Could not register the window");
        }

        HWND window = CreateWindowExW(
            0, definition.lpszClassName, L"Электронный журнал успеваемости",
            WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
            CW_USEDEFAULT, CW_USEDEFAULT, 895, 570,
            nullptr, nullptr, instance, &app);

        if (window == nullptr) {
            return 1;
        }

        ShowWindow(window, showCommand);
        MSG message{};
        BOOL result = 0;

        while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
            if (!IsDialogMessageW(window, &message)) {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        }

        return result == -1 ? 1 : static_cast<int>(message.wParam);
    } catch (const std::exception&) {
        MessageBoxW(nullptr, L"Не удалось открыть журнал.",
                    L"Электронный журнал", MB_OK | MB_ICONERROR);
        return 1;
    }
}