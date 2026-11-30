// launcher.cpp -- the launcher window.
#include "launcher.h"

#include <wx/artprov.h>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/hyperlink.h>
#include <wx/menu.h>
#include <wx/msgdlg.h>
#include <wx/notebook.h>
#include <wx/panel.h>
#include <wx/settings.h>
#include <wx/simplebook.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/statbmp.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#ifdef __WXMSW__
#include <wx/msw/wrapcctl.h>
#include <shellapi.h>
#endif

#include "game.h"
#include "icon.h"
#include "settings.h"
#include "version.h"

const char* const APP_TITLE = "FS1 Enhanced";

namespace {

const char* const WEBSITE = "https://kkania.com";
const char* const SUPPORT = "https://buymeacoffee.com/krzysztofkania";
const char* const SECTION = "Game";

const int ID_KEY_BINDINGS = wxID_HIGHEST + 1, ID_ABOUT = wxID_HIGHEST + 2, ID_FLIGHT = wxID_HIGHEST + 3,
          ID_GRAPHICS = wxID_HIGHEST + 4, ID_SOUND = wxID_HIGHEST + 5;
// The book's pages.
const int PAGE_MAIN = 0, PAGE_KEYS = 1, PAGE_FLIGHT = 2, PAGE_GRAPHICS = 3, PAGE_SOUND = 4;
// The Game settings menu's items, disabled while a page is open.
const int SETTINGS_ITEMS[] = {ID_FLIGHT, ID_GRAPHICS, ID_SOUND, ID_KEY_BINDINGS};
// The window's client width (DIP) on every page, and on the pages that need more (Key bindings).
const int PAGE_WIDTH = 520, WIDE_PAGE_WIDTH = 780;
const int MAX_LINE_WIDTH = 8, DEFAULT_LINE_WIDTH = 2;

#ifdef __WXMSW__
HRESULT CALLBACK AboutCallback(HWND hwnd, UINT msg, WPARAM, LPARAM lp, LONG_PTR) {
    if (msg == TDN_HYPERLINK_CLICKED)
        ShellExecuteW(hwnd, L"open", reinterpret_cast<LPCWSTR>(lp), nullptr, nullptr, SW_SHOWNORMAL);
    return S_OK;
}
#else
// A label and a link on one line, for the portable About box.
void AddLink(wxWindow* parent, wxSizer* sizer, const wxString& label, const wxString& text, const wxString& url) {
    auto* line = new wxBoxSizer(wxHORIZONTAL);
    line->Add(new wxStaticText(parent, wxID_ANY, label + " "), 0, wxALIGN_CENTER_VERTICAL);
    line->Add(new wxHyperlinkCtrl(parent, wxID_ANY, text, url), 0, wxALIGN_CENTER_VERTICAL);
    sizer->Add(line);
}
#endif

// The blue (i) icon with `text` as its tooltip, for explanations that would otherwise be extra lines.
wxStaticBitmap* InfoIcon(wxWindow* parent, const wxString& text) {
    auto* icon = new wxStaticBitmap(parent, wxID_ANY, wxArtProvider::GetBitmapBundle(wxART_INFORMATION, wxART_MENU));
    icon->SetToolTip(text);
    return icon;
}

// Adds an (i) icon at the end of a row.
void AddInfo(wxWindow* parent, wxSizer* row, const wxString& text) {
    row->Add(InfoIcon(parent, text), 0, wxALIGN_CENTER_VERTICAL | wxLEFT, parent->FromDIP(6));
}

// A label, a text field and a Browse button in a row of a two-column grid.
wxTextCtrl* PathRow(wxWindow* parent, wxFlexGridSizer* grid, const wxString& label, const wxString& tip,
                    wxButton** browse) {
    grid->Add(new wxStaticText(parent, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL);
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    auto* text = new wxTextCtrl(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(parent->FromDIP(300), -1));
    text->SetToolTip(tip);
    *browse = new wxButton(parent, wxID_ANY, "B&rowse...");
    row->Add(text, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, parent->FromDIP(8));
    row->Add(*browse, 0, wxALIGN_CENTER_VERTICAL);
    grid->Add(row, 1, wxEXPAND);
    return text;
}

// A settings page with a single section: its controls from the top margin (no heading), then the buttons.
void LayoutPage(wxWindow* page, wxSizer* content, wxSizer* buttons) {
    const int margin = page->FromDIP(12);
    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(content, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(buttons, 0, wxEXPAND | wxALL, margin);
    page->SetSizer(all);
}

// The window's client size for a page: the same width on every page (the wide one where `wide`, more only if
// the page can't fit even in that) and the page's own height.
wxSize FitWidth(wxWindow* page, bool wide) {
    const wxSize best = page->GetBestSize();
    return wxSize(wxMax(best.x, page->FromDIP(wide ? WIDE_PAGE_WIDTH : PAGE_WIDTH)), best.y);
}

// The values of the check boxes, choices and spin controls in a window, in order, and putting them back.
void GetValues(wxWindow* window, std::vector<int>& values) {
    for (wxWindow* w : window->GetChildren()) {
        if (auto* check = wxDynamicCast(w, wxCheckBox))
            values.push_back(check->GetValue() ? 1 : 0);
        else if (auto* choice = wxDynamicCast(w, wxChoice))
            values.push_back(choice->GetSelection());
        else if (auto* spin = wxDynamicCast(w, wxSpinCtrl))
            values.push_back(spin->GetValue());
        GetValues(w, values);
    }
}

void SetValues(wxWindow* window, const std::vector<int>& values, size_t& next) {
    for (wxWindow* w : window->GetChildren()) {
        if (next >= values.size()) return;
        if (auto* check = wxDynamicCast(w, wxCheckBox))
            check->SetValue(values[next++] != 0);
        else if (auto* choice = wxDynamicCast(w, wxChoice))
            choice->SetSelection(values[next++]);
        else if (auto* spin = wxDynamicCast(w, wxSpinCtrl))
            spin->SetValue(values[next++]);
        SetValues(w, values, next);
    }
}

}  // namespace

LauncherFrame::LauncherFrame()
    : wxFrame(nullptr, wxID_ANY, APP_TITLE, wxDefaultPosition, wxDefaultSize,
              wxDEFAULT_FRAME_STYLE & ~(wxRESIZE_BORDER | wxMAXIMIZE_BOX)) {
    SetIcons(AppIcons());
    topmost_ = settings::GetInt("Preferences", "AlwaysOnTop", 0) != 0;
    if (topmost_) SetWindowStyleFlag(GetWindowStyleFlag() | wxSTAY_ON_TOP);

    bindings_ = keys::Load();
    edited_ = bindings_;

    // The launcher and, in its place while one is open, the settings pages (PAGE_*).
    book_ = new wxSimplebook(this);
    book_->AddPage(CreateMainPage(book_), "Game");
    book_->AddPage(CreateKeysPage(book_), "Key bindings");
    book_->AddPage(CreateFlightPage(book_), "Flight");
    book_->AddPage(CreateGraphicsPage(book_), "Graphics");
    book_->AddPage(CreateSoundPage(book_), "Sound");
    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(book_, 1, wxEXPAND);
    SetSizer(all);
    CreateMenus();

    // Settings from the last run.
    wxString disk = settings::GetString(SECTION, "Disk", "");
    wxString program = settings::GetString(SECTION, "Program", "");
    disk_->ChangeValue(disk.empty() ? DefaultDisk() : disk);
    program_->ChangeValue(program.empty() ? DefaultProgram() : program);
    const int mode = settings::GetInt(SECTION, "StartMode", 0);
    start_->SetSelection(0);
    for (int i = 0; i < START_LOCATION_COUNT; ++i)
        if (START_LOCATIONS[i].mode == mode) start_->SetSelection(i);
    lineWidth_->SetValue(wxMax(0, wxMin(MAX_LINE_WIDTH, settings::GetInt(SECTION, "LineWidth", DEFAULT_LINE_WIDTH))));
    smooth_->SetValue(settings::GetInt(SECTION, "Smooth", 1) != 0);
    rgb_->SetValue(settings::GetInt(SECTION, "Rgb", 0) != 0);
    sound_->SetValue(settings::GetInt(SECTION, "Sound", 1) != 0);
    ShowEditedKeys();
    loading_ = false;
    UpdateState();

    Bind(wxEVT_ACTIVATE, [this](wxActivateEvent& event) {
        if (event.GetActive()) UpdateState();  // files may have been copied in meanwhile
        event.Skip();
    });
    Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent&) {
        Save();
        Destroy();
    });
    // Esc on a settings page is Cancel (a frame has no Esc of its own, as a dialog has).
    Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& event) {
        if (event.GetKeyCode() == WXK_ESCAPE && !event.HasAnyModifiers() && book_->GetSelection() != PAGE_MAIN)
            ClosePage(false);
        else
            event.Skip();
    });

    FitPage();
    if (!settings::RestoreWindowPosition(SECTION, this)) Centre();
}

wxWindow* LauncherFrame::CreateMainPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(12), gap = FromDIP(8), small = FromDIP(4);

    // Game files
    auto* filesBox = new wxStaticBoxSizer(wxVERTICAL, page, "Game files");
    wxWindow* fb = filesBox->GetStaticBox();
    auto* filesGrid = new wxFlexGridSizer(2, gap, gap);
    filesGrid->AddGrowableCol(1);
    wxButton* browseDisk = nullptr;
    wxButton* browseProgram = nullptr;
    disk_ = PathRow(fb, filesGrid, "&Disk image:",
                    "The 160K PC disk image of Microsoft Flight Simulator 1.05 (.ima or .img, 163840 bytes).",
                    &browseDisk);
    program_ = PathRow(fb, filesGrid, "&Program:", "fs1-enhanced, the game.", &browseProgram);
    auto* statusRow = new wxBoxSizer(wxHORIZONTAL);
    statusIcon_ = new wxStaticBitmap(fb, wxID_ANY, wxArtProvider::GetBitmapBundle(wxART_WARNING, wxART_MENU));
    statusNote_ = new wxStaticText(fb, wxID_ANY, wxEmptyString);
    statusRow->Add(statusIcon_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, small);
    statusRow->Add(statusNote_, 1, wxALIGN_CENTER_VERTICAL);
    filesBox->Add(filesGrid, 0, wxEXPAND | wxALL, gap);
    filesBox->Add(statusRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, gap);
    disk_->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
        if (!loading_) UpdateState();
    });
    program_->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
        if (!loading_) UpdateState();
    });
    browseDisk->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { BrowseDisk(); });
    browseProgram->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { BrowseProgram(); });

    // Buttons
    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    play_ = new wxButton(page, wxID_ANY, "&Play");
    auto* close = new wxButton(page, wxID_CLOSE, "Close");
    buttons->AddStretchSpacer();
    buttons->Add(play_, 0, wxRIGHT, gap);
    buttons->Add(close);
    play_->SetDefault();
    play_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Play(); });
    close->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Close(); });

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(filesBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(buttons, 0, wxEXPAND | wxALL, margin);
    page->SetSizer(all);
    return page;
}

wxWindow* LauncherFrame::CreateFlightPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int gap = FromDIP(8);

    auto* content = new wxBoxSizer(wxVERTICAL);
    auto* flightGrid = new wxFlexGridSizer(2, gap, gap);
    flightGrid->AddGrowableCol(1);
    flightGrid->Add(new wxStaticText(page, wxID_ANY, "&Start location:"), 0, wxALIGN_CENTER_VERTICAL);
    start_ = new wxChoice(page, wxID_ANY);
    for (int i = 0; i < START_LOCATION_COUNT; ++i) start_->Append(wxString::FromUTF8(START_LOCATIONS[i].label));
    start_->SetToolTip("Where the flight starts: one of the game's user modes (position, altitude, time and "
                       "weather). The game recalls it as soon as the start-up menus are over; you can still pick "
                       "another in the editor (Esc).");
    auto* startRow = new wxBoxSizer(wxHORIZONTAL);
    startRow->Add(start_, 1, wxALIGN_CENTER_VERTICAL);
    AddInfo(page, startRow,
            "Where the flight starts. Pick A and B in the game's own menus as usual; the location is set after them.");
    flightGrid->Add(startRow, 1, wxEXPAND);
    content->Add(flightGrid, 0, wxEXPAND);
    start_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { ShowStartTip(); });

    LayoutPage(page, content, PageButtons(page));
    return page;
}

wxWindow* LauncherFrame::CreateGraphicsPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int gap = FromDIP(8);

    auto* content = new wxBoxSizer(wxVERTICAL);
    auto* grid = new wxFlexGridSizer(2, gap, gap);
    grid->Add(new wxStaticText(page, wxID_ANY, "&Line width:"), 0, wxALIGN_CENTER_VERTICAL);
    auto* widthRow = new wxBoxSizer(wxHORIZONTAL);
    lineWidth_ = new wxSpinCtrl(page, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(FromDIP(64), -1),
                                wxSP_ARROW_KEYS, 0, MAX_LINE_WIDTH, DEFAULT_LINE_WIDTH);
    lineWidth_->SetToolTip("The thickness of the lines in the sharp 3D view, in pixels of the window. 0 draws "
                           "one-pixel hairlines.");
    widthRow->Add(lineWidth_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap);
    widthRow->Add(new wxStaticText(page, wxID_ANY, "pixels of the window (0 = hairlines)"), 0, wxALIGN_CENTER_VERTICAL);
    AddInfo(page, widthRow, "The 3D view and the monitor the game starts on.");
    grid->Add(widthRow, 0, wxALIGN_CENTER_VERTICAL);
    content->Add(grid);
    smooth_ = new wxCheckBox(page, wxID_ANY, "Smooth &motion");
    smooth_->SetToolTip("The game draws its 3D view about 5 times a second. Smooth motion moves the view on at "
                        "every frame of the screen, between the last two pictures the game drew (shown one game "
                        "picture late). Off shows each picture until the next, as the original. The flight itself "
                        "is the same either way.");
    content->Add(smooth_, 0, wxTOP, gap);
    rgb_ = new wxCheckBox(page, wxID_ANY, "Start on the &RGB monitor (instead of the sharp view)");
    rgb_->SetToolTip("F11 in the game cycles the sharp view, the composite monitor and the RGB monitor.");
    content->Add(rgb_, 0, wxTOP, gap);

    LayoutPage(page, content, PageButtons(page));
    return page;
}

wxWindow* LauncherFrame::CreateSoundPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);

    auto* content = new wxBoxSizer(wxVERTICAL);
    sound_ = new wxCheckBox(page, wxID_ANY, "S&ound");
    sound_->SetToolTip("Off runs the game silently.");
    content->Add(sound_);

    LayoutPage(page, content, PageButtons(page));
    return page;
}

wxSizer* LauncherFrame::PageButtons(wxWindow* page) {
    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    auto* apply = new wxButton(page, wxID_APPLY, "&Apply");
    apply->SetToolTip("Keep these settings and go back.");
    auto* cancel = new wxButton(page, wxID_CANCEL, "Cancel");
    cancel->SetToolTip("Go back without changing the settings.");
    buttons->AddStretchSpacer();
    buttons->Add(apply, 0, wxRIGHT, FromDIP(8));
    buttons->Add(cancel);
    apply->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ClosePage(true); });
    cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ClosePage(false); });
    return buttons;
}

wxWindow* LauncherFrame::CreateKeysPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(12), gap = FromDIP(8), small = FromDIP(4);

    auto* heading = new wxStaticText(page, wxID_ANY, "Key bindings");
    heading->SetFont(GetFont().Bold().Scaled(1.2f));
    auto* headingRow = new wxBoxSizer(wxHORIZONTAL);
    headingRow->Add(heading, 0, wxALIGN_CENTER_VERTICAL);
    AddInfo(page, headingRow,
            "Click a key to change it. Keys are the keyboard's places, whatever its layout; the arrows, Home, End, "
            "Page Up, Page Down, Insert and Delete are the keypad's keys, as in the game. The new keys work in "
            "flight; the start-up menus and the editor keep the keys as they are.");

    // A tab per group, the actions in two columns of label and key button.
    keyButtons_.resize(keys::ACTION_COUNT);
    keyTabs_ = new wxNotebook(page, wxID_ANY);
    for (int g = 0; g < keys::GROUP_COUNT; ++g) {
        std::vector<int> mine;
        for (int i = 0; i < keys::ACTION_COUNT; ++i)
            if (keys::ACTIONS[i].group == g) mine.push_back(i);
        auto* tab = new wxPanel(keyTabs_);
        auto* grid = new wxFlexGridSizer(4, small, gap);
        grid->AddGrowableCol(1);  // the key buttons share the tab's width
        grid->AddGrowableCol(3);
        const int rows = static_cast<int>(mine.size() + 1) / 2;
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < 2; ++c) {
                const int at = r + c * rows;
                if (at >= static_cast<int>(mine.size())) {
                    grid->AddSpacer(0);
                    grid->AddSpacer(0);
                    continue;
                }
                const int i = mine[at];
                grid->Add(new wxStaticText(tab, wxID_ANY, keys::Label(i)), 0,
                          wxALIGN_CENTER_VERTICAL | (c ? wxLEFT : 0), margin);
                auto* button = new wxButton(tab, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(FromDIP(140), -1));
                button->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&) { ChangeKey(i); });
                grid->Add(button, 0, wxEXPAND);
                keyButtons_[i] = button;
            }
        }
        auto* tabSizer = new wxBoxSizer(wxVERTICAL);
        tabSizer->Add(grid, 0, wxEXPAND | wxALL, gap);
        tab->SetSizer(tabSizer);
        keyTabs_->AddPage(tab, keys::GROUP_TITLES[g]);
    }

    // The keys that can't be changed, in two columns of key and job.
    auto* fixedBox = new wxStaticBoxSizer(wxVERTICAL, page, "Keys that keep their job");
    wxWindow* xb = fixedBox->GetStaticBox();
    auto* fixedGrid = new wxFlexGridSizer(4, small, FromDIP(16));
    fixedGrid->AddGrowableCol(1);  // the two columns share the box's width
    fixedGrid->AddGrowableCol(3);
    const int fixedRows = (keys::FIXED_COUNT + 1) / 2;
    for (int r = 0; r < fixedRows; ++r) {
        for (int c = 0; c < 2; ++c) {
            const int i = r + c * fixedRows;
            if (i >= keys::FIXED_COUNT) {
                fixedGrid->AddSpacer(0);
                fixedGrid->AddSpacer(0);
                continue;
            }
            fixedGrid->Add(new wxStaticText(xb, wxID_ANY, keys::FIXED[i].keys), 0, c ? wxLEFT : 0, margin);
            fixedGrid->Add(new wxStaticText(xb, wxID_ANY, keys::FIXED[i].what));
        }
    }
    fixedBox->Add(fixedGrid, 0, wxEXPAND | wxALL, gap);

    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    auto* defaults = new wxButton(page, wxID_ANY, "&Default");
    defaults->SetToolTip("Put every key back as the game has it.");
    auto* apply = new wxButton(page, wxID_APPLY, "&Apply");
    apply->SetToolTip("Keep these keys and go back.");
    auto* cancel = new wxButton(page, wxID_CANCEL, "Cancel");
    cancel->SetToolTip("Go back without changing the keys.");
    buttons->Add(defaults);
    buttons->AddStretchSpacer();
    buttons->Add(apply, 0, wxRIGHT, gap);
    buttons->Add(cancel);
    defaults->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        edited_ = keys::Defaults();
        ShowEditedKeys();
    });
    apply->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ClosePage(true); });
    cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ClosePage(false); });

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(headingRow, 0, wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(keyTabs_, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(fixedBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(buttons, 0, wxEXPAND | wxALL, margin);
    page->SetSizer(all);
    return page;
}

void LauncherFrame::CreateMenus() {
    auto* file = new wxMenu;
    file->Append(wxID_PREFERENCES, wxString::FromUTF8("&Preferences…"));
    file->AppendSeparator();
    file->Append(wxID_EXIT, "E&xit\tAlt+F4");
    auto* settingsMenu = new wxMenu;
    settingsMenu->Append(ID_FLIGHT, wxString::FromUTF8("&Flight…"));
    settingsMenu->Append(ID_GRAPHICS, wxString::FromUTF8("&Graphics…"));
    settingsMenu->Append(ID_SOUND, wxString::FromUTF8("&Sound…"));
    settingsMenu->Append(ID_KEY_BINDINGS, wxString::FromUTF8("&Key bindings…"));

    auto* bar = new wxMenuBar;
    bar->Append(file, "&File");
    bar->Append(settingsMenu, "&Game settings");
#ifndef __WXMSW__
    auto* about = new wxMenu;
    about->Append(ID_ABOUT, wxString::FromUTF8("&About ") + APP_TITLE + wxString::FromUTF8("…"));
    bar->Append(about, "A&bout");
#endif
    SetMenuBar(bar);
#ifdef __WXMSW__
    // A top-level About item that acts straight away, which wxWidgets menus
    // can't express; MSWWindowProc handles its command.
    const HMENU native = static_cast<HMENU>(bar->GetHMenu());
    AppendMenuW(native, MF_STRING, ID_ABOUT, L"A&bout");
    DrawMenuBar(static_cast<HWND>(GetHWND()));
#endif

    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Preferences(); }, wxID_PREFERENCES);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenPage(PAGE_FLIGHT); }, ID_FLIGHT);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenPage(PAGE_GRAPHICS); }, ID_GRAPHICS);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenPage(PAGE_SOUND); }, ID_SOUND);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenPage(PAGE_KEYS); }, ID_KEY_BINDINGS);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { About(); }, ID_ABOUT);
}

#ifdef __WXMSW__
WXLRESULT LauncherFrame::MSWWindowProc(WXUINT msg, WXWPARAM wParam, WXLPARAM lParam) {
    if (msg == WM_COMMAND && LOWORD(wParam) == ID_ABOUT && lParam == 0) {
        CallAfter([this] { About(); });
        return 0;
    }
    return wxFrame::MSWWindowProc(msg, wParam, lParam);
}
#endif

void LauncherFrame::UpdateState() {
    const wxString disk = disk_->GetValue(), program = program_->GetValue();
    const bool haveProgram = wxFileName::FileExists(program);
    // An empty disk field leaves it to the game, which looks beside itself and in original/.
    const bool haveDisk = disk.empty() ? true : IsDiskImage(disk);
    wxString note;
    if (!haveDisk)
        note = wxFileName::FileExists(disk) ? "This isn't a 160K PC disk image (163840 bytes)."
                                            : "The disk image isn't there.";
    else if (!haveProgram)
        note = wxString::Format("%s isn't there.", wxFileName(program).GetFullName());
    else if (disk.empty())
        note = "No disk image chosen: the game will look for one beside itself.";
    else
        note = "Found the game's files.";
    const bool ok = haveProgram && haveDisk;
    statusIcon_->Show(!ok || disk.empty());
    statusNote_->SetLabel(note);
    // A long note takes two lines rather than widening the window.
    statusNote_->Wrap(FromDIP(PAGE_WIDTH - 80));
    play_->Enable(ok);
    play_->GetParent()->Layout();
}

void LauncherFrame::BrowseDisk() {
    wxFileName current(disk_->GetValue());
    wxFileDialog dialog(this, "Choose the Flight Simulator 1 disk image", current.GetPath(), current.GetFullName(),
                        "Disk images (*.ima;*.img)|*.ima;*.img|All files|*", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dialog.ShowModal() == wxID_OK) disk_->SetValue(dialog.GetPath());  // raises wxEVT_TEXT
}

void LauncherFrame::BrowseProgram() {
    wxFileName current(program_->GetValue());
#ifdef __WXMSW__
    const char* const filter = "Programs (*.exe)|*.exe|All files (*.*)|*.*";
#else
    const char* const filter = "All files|*";
#endif
    wxFileDialog dialog(this, "Choose fs1-enhanced", current.GetPath(), current.GetFullName(), filter,
                        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dialog.ShowModal() == wxID_OK) program_->SetValue(dialog.GetPath());  // raises wxEVT_TEXT
}

void LauncherFrame::Play() {
    Save();
    GameOptions options;
    options.program = wxFileName(program_->GetValue()).GetFullPath();
    options.disk = disk_->GetValue();
    const int i = start_->GetSelection();
    options.startMode = i >= 0 ? START_LOCATIONS[i].mode : 0;
    options.lineWidth = lineWidth_->GetValue();
    options.smooth = smooth_->GetValue();
    options.rgb = rgb_->GetValue();
    options.sound = sound_->GetValue();
    options.keys = keys::Argument(bindings_);
    wxString error;
    if (!LaunchGame(options, error)) wxMessageBox(error, APP_TITLE, wxOK | wxICON_ERROR, this);
}

void LauncherFrame::Save() {
    // A disk or program left at its default is stored empty, so it follows the launcher if it moves.
    const wxString disk = disk_->GetValue(), program = program_->GetValue();
    settings::SetString(SECTION, "Disk", disk == DefaultDisk() ? wxString() : disk);
    settings::SetString(SECTION, "Program",
                        wxFileName(program).SameAs(wxFileName(DefaultProgram())) ? wxString() : program);
    const int i = start_->GetSelection();
    settings::SetInt(SECTION, "StartMode", i >= 0 ? START_LOCATIONS[i].mode : 0);
    settings::SetInt(SECTION, "LineWidth", lineWidth_->GetValue());
    settings::SetInt(SECTION, "Smooth", smooth_->GetValue() ? 1 : 0);
    settings::SetInt(SECTION, "Rgb", rgb_->GetValue() ? 1 : 0);
    settings::SetInt(SECTION, "Sound", sound_->GetValue() ? 1 : 0);
    settings::SaveWindowPosition(SECTION, this);
}

void LauncherFrame::Preferences() {
    wxDialog dialog(this, wxID_ANY, "Preferences");
    auto* all = new wxBoxSizer(wxVERTICAL);
    auto* topmost = new wxCheckBox(&dialog, wxID_ANY, "Always on &top");
    topmost->SetValue(topmost_);
    topmost->SetToolTip("Keep the launcher above other windows.");
    all->Add(topmost, 0, wxALL, dialog.FromDIP(12));
    all->Add(dialog.CreateStdDialogButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
             dialog.FromDIP(12));
    dialog.SetSizerAndFit(all);
    dialog.SetMinSize(wxSize(dialog.FromDIP(300), -1));
    dialog.Fit();
    dialog.CentreOnParent();
    topmost->SetFocus();
    if (dialog.ShowModal() != wxID_OK) return;
    if (topmost->GetValue() != topmost_) SetTopmost(topmost->GetValue());
}

void LauncherFrame::SetTopmost(bool on) {
    topmost_ = on;
    const long style = GetWindowStyleFlag();
    SetWindowStyleFlag(on ? style | wxSTAY_ON_TOP : style & ~wxSTAY_ON_TOP);
    settings::SetInt("Preferences", "AlwaysOnTop", on ? 1 : 0);
}

// The window takes the height of the page shown (the book on its own would take the largest page's) and the
// same width on every page.
void LauncherFrame::FitPage() {
    SetClientSize(FitWidth(book_->GetCurrentPage(), book_->GetSelection() == PAGE_KEYS));
}

void LauncherFrame::ShowEditedKeys() {
    for (int i = 0; i < keys::ACTION_COUNT; ++i) {
        const wxString name = keys::Name(edited_[i]);
        // Buttons treat '&' as a mnemonic marker.
        wxString label = name;
        label.Replace("&", "&&");
        keyButtons_[i]->SetLabel(label);
        keyButtons_[i]->SetToolTip(wxString::Format("%s: %s. Click to change it.", keys::Label(i), name));
        // A key that differs from the game's own stands out.
        wxFont font = keyButtons_[i]->GetParent()->GetFont();
        if (edited_[i] != keys::ACTIONS[i].def) font.MakeBold();
        keyButtons_[i]->SetFont(font);
    }
    book_->GetPage(PAGE_KEYS)->Layout();
}

void LauncherFrame::OpenPage(int page) {
    if (book_->GetSelection() != PAGE_MAIN) return;
    wxWindow* focus = nullptr;
    if (page == PAGE_KEYS) {
        edited_ = bindings_;
        ShowEditedKeys();
        keyTabs_->ChangeSelection(0);
        focus = keyButtons_.front();
    } else {
        pageValues_.clear();
        GetValues(book_->GetPage(page), pageValues_);
        focus = page == PAGE_FLIGHT    ? static_cast<wxWindow*>(start_)
                : page == PAGE_GRAPHICS ? static_cast<wxWindow*>(lineWidth_)
                                        : sound_;
    }
    book_->ChangeSelection(page);
    FitPage();
    for (int id : SETTINGS_ITEMS) GetMenuBar()->Enable(id, false);
    SetDefaultItem(book_->GetPage(page)->FindWindow(wxID_APPLY));
    focus->SetFocus();
}

void LauncherFrame::ClosePage(bool apply) {
    const int page = book_->GetSelection();
    if (page == PAGE_MAIN) return;
    if (page == PAGE_KEYS) {
        if (apply) {
            bindings_ = edited_;
            keys::Save(bindings_);
        }
    } else if (!apply) {
        size_t next = 0;
        SetValues(book_->GetPage(page), pageValues_, next);
        if (page == PAGE_FLIGHT) ShowStartTip();
    }
    book_->ChangeSelection(PAGE_MAIN);
    FitPage();
    for (int id : SETTINGS_ITEMS) GetMenuBar()->Enable(id, true);
    SetDefaultItem(play_);
    play_->SetFocus();
    if (apply && page != PAGE_KEYS) Save();
}

void LauncherFrame::ShowStartTip() {
    const int i = start_->GetSelection();
    if (i >= 0) start_->SetToolTip(START_LOCATIONS[i].tip);
}

void LauncherFrame::ChangeKey(int action) {
    const wxString label = keys::Label(action);
    const int key = keys::AskKey(this, label);
    if (key < 0 || key == edited_[action]) return;
    if (key != 0) {
        for (int other = 0; other < keys::ACTION_COUNT; ++other) {
            if (other == action || edited_[other] != key) continue;
            const wxString question = wxString::Format(
                "%s is already the key for %s.\n\nUse it for %s instead? %s will have no key.", keys::Name(key),
                keys::Label(other), label, keys::Label(other));
            if (wxMessageBox(question, "Key bindings", wxYES_NO | wxICON_QUESTION, this) != wxYES) return;
            edited_[other] = 0;
        }
    }
    edited_[action] = key;
    ShowEditedKeys();
}

void LauncherFrame::About() {
    const wxString title = wxString("About ") + APP_TITLE;
    const wxString heading = wxString(APP_TITLE) + " " + APP_VERSION_TEXT;
    const wxString blurb = "Starts fs1-enhanced, the enhanced SDL3 port of Microsoft Flight Simulator 1.05 (1982).";
#ifdef __WXMSW__
    // The Windows task dialog.
    const wxString content = wxString::Format(
        "%s\n\n"
        "Author: Krzysztof Kania\n"
        "Website: <a href=\"%s\">kkania.com</a>\n"
        "Support: <a href=\"%s\">buymeacoffee.com/krzysztofkania</a>",
        blurb, WEBSITE, SUPPORT);
    wxIcon icon;
    icon.CopyFromBitmap(AppBitmap(FromDIP(32)));
    TASKDIALOGCONFIG dialog{};
    dialog.cbSize = sizeof dialog;
    dialog.hwndParent = static_cast<HWND>(GetHWND());
    dialog.dwFlags = TDF_ENABLE_HYPERLINKS | TDF_USE_HICON_MAIN | TDF_ALLOW_DIALOG_CANCELLATION |
                     TDF_POSITION_RELATIVE_TO_WINDOW;
    dialog.dwCommonButtons = TDCBF_OK_BUTTON;
    dialog.pszWindowTitle = title.wc_str();
    dialog.hMainIcon = static_cast<HICON>(icon.GetHICON());
    dialog.pszMainInstruction = heading.wc_str();
    dialog.pszContent = content.wc_str();
    dialog.pfCallback = AboutCallback;
    TaskDialogIndirect(&dialog, nullptr, nullptr, nullptr);
#else
    wxDialog dialog(this, wxID_ANY, title);
    auto* body = new wxBoxSizer(wxHORIZONTAL);
    body->Add(new wxStaticBitmap(&dialog, wxID_ANY, AppBitmap(dialog.FromDIP(48))), 0, wxALL, dialog.FromDIP(12));

    auto* text = new wxBoxSizer(wxVERTICAL);
    auto* headingText = new wxStaticText(&dialog, wxID_ANY, heading);
    headingText->SetFont(dialog.GetFont().Bold().Scaled(1.3f));
    text->Add(headingText, 0, wxBOTTOM, dialog.FromDIP(8));
    text->Add(new wxStaticText(&dialog, wxID_ANY, blurb), 0, wxBOTTOM, dialog.FromDIP(12));
    text->Add(new wxStaticText(&dialog, wxID_ANY, "Author: Krzysztof Kania"));
    AddLink(&dialog, text, "Website:", "kkania.com", WEBSITE);
    AddLink(&dialog, text, "Support:", "buymeacoffee.com/krzysztofkania", SUPPORT);
    body->Add(text, 1, wxTOP | wxRIGHT | wxBOTTOM, dialog.FromDIP(12));

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(body, 1, wxEXPAND);
    all->Add(dialog.CreateStdDialogButtonSizer(wxOK), 0, wxEXPAND | wxALL, dialog.FromDIP(8));
    dialog.SetSizerAndFit(all);
    dialog.CentreOnParent();
    dialog.ShowModal();
#endif
}
