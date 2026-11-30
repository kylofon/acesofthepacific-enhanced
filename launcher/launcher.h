// launcher.h -- the launcher window: choose the game folder and the program, then Play. Game settings >
// Options (the game's speed and sound), > Graphics (the display options and the enhanced view's), > Aircraft
// size and > Key bindings show their page in the window.
#pragma once

#include <wx/frame.h>

#include <vector>

#include "game.h"
#include "keys.h"

class wxButton;
class wxCheckBox;
class wxChoice;
class wxSimplebook;
class wxSlider;
class wxSpinCtrl;
class wxStaticBitmap;
class wxGenericStaticBitmap;
class wxStaticText;
class wxTextCtrl;

extern const char* const APP_TITLE;

// Game settings > Options and the display options on > Graphics, as the game takes them (GameOptions).
struct Options {
    int frameTicks = 16;      // --frame-ticks
    bool aspect43 = true;     // --aspect 4:3 | 1:1
    int scale = 3;            // --scale
    bool fullscreen = false;  // --fullscreen
    bool sound = true;        // false: SDL_AUDIO_DRIVER=dummy
};

class LauncherFrame : public wxFrame {
public:
    LauncherFrame();

private:
    wxWindow* CreateMainPage(wxWindow* parent);
    wxWindow* CreateOptionsPage(wxWindow* parent);
    wxWindow* CreateKeysPage(wxWindow* parent);
    wxWindow* CreateGraphicsPage(wxWindow* parent);
    wxWindow* CreateAircraftPage(wxWindow* parent);
    void CreateMenus();
#ifdef __WXMSW__
    WXLRESULT MSWWindowProc(WXUINT msg, WXWPARAM wParam, WXLPARAM lParam) override;
#endif

    // Checks the folder and the program and enables Play to match.
    void UpdateState();
    // Relabels the window sizes for the chosen aspect.
    void FillScales();
    void BrowseFolder();
    void BrowseProgram();
    void Play();
    void About();
    void Preferences();
    void SetTopmost(bool on);
    void Save();
    void SaveOptions();

    // The window's width for a page (the same on every page that fits it), and the window fitted to the page.
    int FitWidth(wxWindow* page) const;
    void FitPage();
    // A settings page in place of the main one, and back.
    void OpenPage(int page);
    void ClosePage();
    // Options and Graphics' display options: the controls from / to an Options.
    void ShowOptions(const Options& o);
    Options EditedOptions() const;
    // Key bindings: a new key for action i, the buttons from edited_.
    void ChangeKey(int action);
    void ShowEditedKeys();
    // Graphics: the controls from / to a Graphics.
    void ShowGraphics(const Graphics& g);
    Graphics EditedGraphics() const;
    void UpdateGraphicsState();
    // Aircraft size: the controls from / to an AircraftSize.
    void ShowAircraft(const AircraftSize& d);
    AircraftSize EditedAircraft() const;

    wxSimplebook* book_ = nullptr;
    wxTextCtrl* folder_ = nullptr;
    wxTextCtrl* program_ = nullptr;
    wxGenericStaticBitmap* statusIcon_ = nullptr;  // a click opens GAME_FILES when the game's files are wrong
    bool filesWrong_ = false;
    wxStaticText* statusNote_ = nullptr;
    wxButton* play_ = nullptr;
    // The Options page.
    wxSpinCtrl* speed_ = nullptr;
    wxCheckBox* sound_ = nullptr;
    // The Graphics page: the display options (in options_).
    wxChoice* aspect_ = nullptr;
    wxChoice* scale_ = nullptr;
    wxCheckBox* fullscreen_ = nullptr;
    Options options_;  // saved
    // The Key bindings page: one button per action.
    std::vector<wxButton*> keyButtons_;
    keys::Bindings bindings_;  // saved
    keys::Bindings edited_;    // on the Key bindings page
    // The Graphics page's ground dots: a slider and a number field for each value (DOT_VALUES).
    wxCheckBox* smoothDots_ = nullptr;
    std::vector<wxSlider*> dotSliders_;
    std::vector<wxSpinCtrl*> dotFields_;
    Graphics graphics_;  // saved
    // The Aircraft size page.
    wxSlider* planeSlider_ = nullptr;
    wxSpinCtrl* planeField_ = nullptr;
    wxSlider* hitboxSlider_ = nullptr;
    wxSpinCtrl* hitboxField_ = nullptr;
    AircraftSize aircraft_;  // saved
    bool topmost_ = false;
    bool loading_ = true;  // no edits are recorded while the window is built
};
