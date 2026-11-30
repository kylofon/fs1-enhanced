// launcher.h -- the launcher window: choose the disk image and the program, then Play. The Game settings
// menu shows a page in the window in place of the main one: Flight (where to start), Graphics, Sound and
// Key bindings (the game's keys).
#pragma once

#include <wx/frame.h>

#include <vector>

#include "keys.h"

class wxButton;
class wxCheckBox;
class wxChoice;
class wxNotebook;
class wxSimplebook;
class wxSizer;
class wxSpinCtrl;
class wxStaticBitmap;
class wxStaticText;
class wxTextCtrl;

extern const char* const APP_TITLE;

class LauncherFrame : public wxFrame {
public:
    LauncherFrame();

private:
    wxWindow* CreateMainPage(wxWindow* parent);
    wxWindow* CreateFlightPage(wxWindow* parent);
    wxWindow* CreateGraphicsPage(wxWindow* parent);
    wxWindow* CreateSoundPage(wxWindow* parent);
    wxWindow* CreateKeysPage(wxWindow* parent);
    // Apply and Cancel for the bottom of a settings page.
    wxSizer* PageButtons(wxWindow* page);
    void CreateMenus();
#ifdef __WXMSW__
    WXLRESULT MSWWindowProc(WXUINT msg, WXWPARAM wParam, WXLPARAM lParam) override;
#endif

    // Checks the disk image and the program and enables Play to match.
    void UpdateState();
    void BrowseDisk();
    void BrowseProgram();
    void Play();
    void About();
    void Preferences();
    void SetTopmost(bool on);
    void Save();

    void FitPage();
    // A settings page (PAGE_*) in place of the main one, and back: Apply keeps and saves its changes,
    // Cancel puts back the values it had when opened.
    void OpenPage(int page);
    void ClosePage(bool apply);
    // The start location's own tooltip.
    void ShowStartTip();
    // Key bindings: a new key for action i, the buttons from edited_.
    void ChangeKey(int action);
    void ShowEditedKeys();

    wxSimplebook* book_ = nullptr;
    wxTextCtrl* disk_ = nullptr;
    wxTextCtrl* program_ = nullptr;
    wxStaticBitmap* statusIcon_ = nullptr;
    wxStaticText* statusNote_ = nullptr;
    wxChoice* start_ = nullptr;
    wxSpinCtrl* lineWidth_ = nullptr;
    wxCheckBox* smooth_ = nullptr;
    wxCheckBox* rgb_ = nullptr;
    wxCheckBox* sound_ = nullptr;
    wxButton* play_ = nullptr;
    // The Key bindings page: one button per action.
    wxNotebook* keyTabs_ = nullptr;
    std::vector<wxButton*> keyButtons_;
    keys::Bindings bindings_;  // saved
    keys::Bindings edited_;    // on the Key bindings page
    // The page's check boxes, choices and spin controls when it was opened, for Cancel.
    std::vector<int> pageValues_;
    bool topmost_ = false;
    bool loading_ = true;  // no edits are recorded while the window is built
};
