// launcher.cpp -- the launcher window.
#include "launcher.h"

#include <wx/artprov.h>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/dirdlg.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/hyperlink.h>
#include <wx/menu.h>
#include <wx/msgdlg.h>
#include <wx/panel.h>
#include <wx/simplebook.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/spinctrl.h>
#include <wx/statbmp.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/utils.h>
#include <wx/generic/statbmpg.h>

#ifdef __WXMSW__
#include <wx/msw/wrapcctl.h>
#include <shellapi.h>
#endif

#include "icon.h"
#include "settings.h"
#include "version.h"

const char* const APP_TITLE = "Aces of the Pacific Enhanced";

namespace {

const char* const WEBSITE = "https://kkania.com";
const char* const SUPPORT = "https://buymeacoffee.com/krzysztofkania";
// The CD-ROM version 1.2 (with WWII: 1946) at the Internet Archive.
const char* const GAME_FILES = "https://archive.org/details/acesot-p";
const char* const SECTION = "Game";

const int ID_KEY_BINDINGS = wxID_HIGHEST + 1, ID_ABOUT = wxID_HIGHEST + 2, ID_GRAPHICS = wxID_HIGHEST + 3,
          ID_AIRCRAFT = wxID_HIGHEST + 4, ID_OPTIONS = wxID_HIGHEST + 5;
// The book's pages.
const int PAGE_MAIN = 0, PAGE_OPTIONS = 1, PAGE_GRAPHICS = 2, PAGE_AIRCRAFT = 3, PAGE_KEYS = 4;
// The Game settings menu: its items in order and the pages they open.
struct SettingsItem {
    int id;
    int page;
    const char* text;  // UTF-8
};
const SettingsItem SETTINGS_ITEMS[] = {
    {ID_OPTIONS, PAGE_OPTIONS, "&Options…"},
    {ID_GRAPHICS, PAGE_GRAPHICS, "&Graphics…"},
    {ID_AIRCRAFT, PAGE_AIRCRAFT, "&Aircraft size…"},
    {ID_KEY_BINDINGS, PAGE_KEYS, "&Key bindings…"},
};
const char* const GRAPHICS = "Graphics";
const char* const AIRCRAFT_SECTION = "Aircraft";
// Aircraft size page limits (aotp --plane-size, --hitbox-size: src/enhanced/enhanced.h).
const int MIN_PLANE_SIZE = 10, MAX_PLANE_SIZE = 100, MIN_HITBOX_SIZE = 10, MAX_HITBOX_SIZE = 400;

// The ground dots' values on the Graphics page: the settings.ini key, the field, the limits and the
// slider's page step (as aotp's --dots-* options, src/enhanced/enhanced.h), and the row's texts.
struct DotValue {
    const char* key;
    int Graphics::*field;
    int min, max, step;
    const char* label;
    const char* note;
    const char* tip;
};
const DotValue DOT_VALUES[] = {
    {"GroundDotsRange", &Graphics::dotsRange, 1, 64, 4, "&Range:", "cells of 1024 (original about 4)",
     "How far the dots reach from the view, in grid cells (the dots are 1024 units apart). Beyond, only "
     "the faint speckle (Horizon speckle) goes on to the horizon."},
    {"GroundDotsFade", &Graphics::dotsFade, 0, 100, 10, "Fade &out from:", "% of the range",
     "The dots thin out from this share of the range to its edge, where none are left, so the field has no "
     "hard edge. 100 = no fade."},
    {"GroundDotsSpeckle", &Graphics::dotsSpeckle, 0, 40, 1, "&Horizon speckle:", "% of the ground (0 = none)",
     "Beyond the range, out to the horizon: a faint speckle in the dots' colours, fixed on the ground, over "
     "this share of it. It fades in as the dots fade out."},
    {"GroundDotsFarBrightness", &Graphics::dotsFarBright, 0, 100, 10, "Far &brightness:", "% of the dots' colour",
     "Farther away the dots fade into the ground under them; only some, the larger wave crests, stay lighter, "
     "as does the horizon speckle: they show this share of the dots' colour over the ground (100 = the full "
     "dot colour, lower = closer to the sea's own colour)."},
    {"GroundDotsFarDensity", &Graphics::dotsFar, 0, 3, 1, "Far densit&y:", "x2 steps at the edge (0 = even)",
     "The dots get denser with the distance, densest at the edge of the range: their spacing is halved this "
     "many times from the view out to the edge (1 = twice as close, 2 = four times, 3 = eight times). "
     "0 keeps them evenly spaced, as the original."},
    {"GroundDotsMaxCoverage", &Graphics::dotsCover, 1, 50, 1, "&Max coverage:", "% of the ground",
     "Where the dots would crowd together (far away, low over the ground), some are skipped so they cover "
     "at most this share of the ground. Lower = fewer dots in the distance."},
    {"GroundDotsAltitude", &Graphics::dotsAlt, 0, 30000, 1000, "Al&titude:", "highest (original 4000)",
     "The dots are shown while the view is no higher than this."},
    {"GroundDotsSize", &Graphics::dotsSize, 10, 400, 50, "Si&ze:", "% of an original pixel",
     "The size of a dot at the full-size distance and beyond: 100 is one pixel of the original 320x200 picture."},
    {"GroundDotsFullSizeFrom", &Graphics::dotsFull, 0, 16384, 1024, "&Full size from:", "units away",
     "Dots nearer than this are drawn smaller, the nearer the smaller. 0 = every dot has the full size."},
    {"GroundDotsNearSize", &Graphics::dotsNear, 5, 100, 10, "&Nearest size:", "% of the size",
     "The size of the nearest dots, in percent of the full size."},
    {"GroundDotsEdgeSize", &Graphics::dotsEdge, 5, 100, 5, "&Edge size:", "% of the size at the range's edge",
     "Beyond the full-size distance the dots get smaller again with the distance, down to this percent of "
     "the size at the edge of the range. 100 = they keep the full size."},
    {"GroundDotsScatter", &Graphics::dotsScatter, 0, 100, 10, "S&catter:", "% (0 = straight rows)",
     "Moves each dot off its place in the grid, by up to this percent of half a cell, so the dots don't line "
     "up in straight rows. Each dot keeps its place: they don't jump around."},
};
const int DOT_VALUE_COUNT = static_cast<int>(sizeof DOT_VALUES / sizeof DOT_VALUES[0]);

// The window's client width on every page (DIP), and on a page whose content needs more.
const int PAGE_WIDTH = 520, WIDE_PAGE_WIDTH = 780;

const int MIN_SCALE = 1, MAX_SCALE = 6, DEFAULT_SCALE = 3;
// The game's speed: timer ticks (236.7 a second) per simulator frame (aotp --frame-ticks).
const int MIN_TICKS = 4, MAX_TICKS = 40, DEFAULT_TICKS = 16;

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

// A blue (i) whose tooltip explains the row or heading it ends.
wxStaticBitmap* InfoIcon(wxWindow* parent, const wxString& text) {
    auto* icon = new wxStaticBitmap(parent, wxID_ANY, wxArtProvider::GetBitmapBundle(wxART_INFORMATION, wxART_MENU));
    icon->SetToolTip(text);
    return icon;
}

const char* const NEXT_START = "These settings take effect the next time the game starts.";

// A label, a text field and a Browse button in a row of a two-column grid.
wxTextCtrl* PathRow(wxWindow* parent, wxFlexGridSizer* grid, const wxString& label, const wxString& tip,
                    wxButton** browse) {
    grid->Add(new wxStaticText(parent, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL);
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    // It takes the rest of the row (the window is PAGE_WIDTH wide).
    auto* text = new wxTextCtrl(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(parent->FromDIP(200), -1));
    text->SetToolTip(tip);
    *browse = new wxButton(parent, wxID_ANY, "B&rowse...");
    row->Add(text, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, parent->FromDIP(8));
    row->Add(*browse, 0, wxALIGN_CENTER_VERTICAL);
    grid->Add(row, 1, wxEXPAND);
    return text;
}

// A label, a slider, a number field and a note (with an (i) after it if `info` is given) in a row of a
// four-column grid; the slider and the field follow each other. The slider takes the width the grid has left.
void SliderRow(wxWindow* parent, wxFlexGridSizer* grid, const wxString& label, const wxString& note,
               const wxString& tip, int min, int max, int step, wxSlider** slider, wxSpinCtrl** spin,
               const wxString& info = wxEmptyString) {
    grid->Add(new wxStaticText(parent, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL);
    *slider = new wxSlider(parent, wxID_ANY, min, min, max, wxDefaultPosition, wxSize(parent->FromDIP(150), -1));
    (*slider)->SetPageSize(step);
    (*slider)->SetLineSize(step > 10 ? step / 10 : 1);
    (*slider)->SetToolTip(tip);
    *spin = new wxSpinCtrl(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(parent->FromDIP(80), -1),
                           wxSP_ARROW_KEYS, min, max, min);
    (*spin)->SetIncrement(step > 10 ? step / 10 : 1);
    (*spin)->SetToolTip(tip);
    grid->Add(*slider, 0, wxALIGN_CENTER_VERTICAL | wxEXPAND);
    grid->Add(*spin, 0, wxALIGN_CENTER_VERTICAL);
    auto* noteRow = new wxBoxSizer(wxHORIZONTAL);
    noteRow->Add(new wxStaticText(parent, wxID_ANY, note), 0, wxALIGN_CENTER_VERTICAL);
    if (!info.empty())
        noteRow->Add(InfoIcon(parent, info), 0, wxALIGN_CENTER_VERTICAL | wxLEFT, parent->FromDIP(6));
    grid->Add(noteRow, 0, wxALIGN_CENTER_VERTICAL);
    wxSlider* s = *slider;
    wxSpinCtrl* n = *spin;
    s->Bind(wxEVT_SLIDER, [s, n](wxCommandEvent&) { n->SetValue(s->GetValue()); });
    n->Bind(wxEVT_SPINCTRL, [s, n](wxSpinEvent&) { s->SetValue(n->GetValue()); });
    // A typed number moves the slider as it is typed (the field keeps it in range when it loses focus).
    n->Bind(wxEVT_TEXT, [s, n](wxCommandEvent& event) {
        long v;
        if (event.GetString().ToLong(&v) && v >= n->GetMin() && v <= n->GetMax()) s->SetValue(static_cast<int>(v));
        event.Skip();
    });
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
    graphics_.smoothDots = settings::GetInt(GRAPHICS, "SmoothGroundDots", 1) != 0;
    for (const DotValue& d : DOT_VALUES) {
        int& v = graphics_.*d.field;
        v = wxMax(d.min, wxMin(d.max, settings::GetInt(GRAPHICS, d.key, v)));
    }
    const int planeSize = settings::GetInt(AIRCRAFT_SECTION, "AircraftSize", aircraft_.planeSize);
    const int hitboxSize = settings::GetInt(AIRCRAFT_SECTION, "HitBoxSize", aircraft_.hitboxSize);
    aircraft_.planeSize = wxMax(MIN_PLANE_SIZE, wxMin(MAX_PLANE_SIZE, planeSize));
    aircraft_.hitboxSize = wxMax(MIN_HITBOX_SIZE, wxMin(MAX_HITBOX_SIZE, hitboxSize));
    options_.frameTicks = wxMax(MIN_TICKS, wxMin(MAX_TICKS, settings::GetInt(SECTION, "FrameTicks", DEFAULT_TICKS)));
    options_.aspect43 = settings::GetInt(SECTION, "Aspect43", 1) != 0;
    options_.scale = wxMax(MIN_SCALE, wxMin(MAX_SCALE, settings::GetInt(SECTION, "Scale", DEFAULT_SCALE)));
    options_.fullscreen = settings::GetInt(SECTION, "Fullscreen", 0) != 0;
    options_.sound = settings::GetInt(SECTION, "Sound", 1) != 0;

    // The launcher and, in its place while one is open, a settings page (PAGE_*).
    book_ = new wxSimplebook(this);
    book_->AddPage(CreateMainPage(book_), "Game");
    book_->AddPage(CreateOptionsPage(book_), "Options");
    book_->AddPage(CreateGraphicsPage(book_), "Graphics");
    book_->AddPage(CreateAircraftPage(book_), "Aircraft size");
    book_->AddPage(CreateKeysPage(book_), "Key bindings");
    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(book_, 1, wxEXPAND);
    SetSizer(all);
    CreateMenus();

    // Settings from the last run.
    wxString dir = settings::GetString(SECTION, "GameFolder", "");
    wxString program = settings::GetString(SECTION, "Program", "");
    folder_->ChangeValue(dir.empty() ? DefaultGameDir() : dir);
    program_->ChangeValue(program.empty() ? DefaultProgram() : program);
    ShowOptions(options_);
    ShowEditedKeys();
    ShowGraphics(graphics_);
    ShowAircraft(aircraft_);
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
    // Esc on a settings page is its Cancel (a frame has no Esc of its own, as a dialog has).
    Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& event) {
        wxWindow* cancel = book_->GetCurrentPage()->FindWindow(wxID_CANCEL);
        if (event.GetKeyCode() == WXK_ESCAPE && !event.HasAnyModifiers() && book_->GetSelection() != PAGE_MAIN &&
            cancel) {
            wxCommandEvent click(wxEVT_BUTTON, wxID_CANCEL);
            click.SetEventObject(cancel);
            cancel->ProcessWindowEvent(click);
        } else {
            event.Skip();
        }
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
    wxButton* browseFolder = nullptr;
    wxButton* browseProgram = nullptr;
    folder_ = PathRow(fb, filesGrid, "&Folder:",
                      "The folder with the original game's files (INTRO.EXE, PS.EXE, AP.EXE and the .DYN files). "
                      "The game saves its pilot roster, preferences and films in this folder, so it must be "
                      "writable (not under Program Files).",
                      &browseFolder);
    program_ = PathRow(fb, filesGrid, "&Program:", "aotp-enhanced, the game.", &browseProgram);
    auto* statusRow = new wxBoxSizer(wxHORIZONTAL);
    // The generic control: the native one gets no mouse clicks on Windows.
    statusIcon_ = new wxGenericStaticBitmap(fb, wxID_ANY, wxArtProvider::GetBitmapBundle(wxART_WARNING, wxART_MENU));
    statusIcon_->Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) {
        if (filesWrong_) wxLaunchDefaultBrowser(GAME_FILES);
    });
    statusNote_ = new wxStaticText(fb, wxID_ANY, wxEmptyString);
    statusRow->Add(statusIcon_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, small);
    statusRow->Add(statusNote_, 1, wxALIGN_CENTER_VERTICAL);
    filesBox->Add(filesGrid, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, gap);
    filesBox->Add(statusRow, 0, wxEXPAND | wxALL, gap);
    folder_->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
        if (!loading_) UpdateState();
    });
    program_->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
        if (!loading_) UpdateState();
    });
    browseFolder->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { BrowseFolder(); });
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
    all->Add(filesBox, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(buttons, 0, wxEXPAND | wxALL, margin);
    page->SetSizer(all);
    return page;
}

wxWindow* LauncherFrame::CreateOptionsPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(12), gap = FromDIP(8);

    auto* grid = new wxFlexGridSizer(2, gap, gap);
    grid->Add(new wxStaticText(page, wxID_ANY, "Game &speed:"), 0, wxALIGN_CENTER_VERTICAL);
    auto* speedRow = new wxBoxSizer(wxHORIZONTAL);
    speed_ = new wxSpinCtrl(page, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(FromDIP(64), -1),
                            wxSP_ARROW_KEYS, MIN_TICKS, MAX_TICKS, DEFAULT_TICKS);
    speed_->SetToolTip("Timer ticks (236.7 a second) per simulator frame. The simulator moves the world by a "
                       "step that grows with the ticks per frame, up to a limit, so fewer ticks per frame make "
                       "the world run faster than real time. 16 is about real time with the in-game TIME SCALE "
                       "at normal; 8 is what the original gives on a fast PC (the world about 1.45 times too "
                       "fast, the TIME SCALE slider without effect).");
    speedRow->Add(speed_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap);
    speedRow->Add(new wxStaticText(page, wxID_ANY, "ticks a frame: 16 = real time, lower = faster world"), 0,
                  wxALIGN_CENTER_VERTICAL);
    speedRow->Add(InfoIcon(page, NEXT_START), 0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(6));
    grid->Add(speedRow, 0, wxALIGN_CENTER_VERTICAL);
    sound_ = new wxCheckBox(page, wxID_ANY, "S&ound (AdLib music and effects)");
    sound_->SetToolTip("Off runs the game silently. Whatever sound device the game's install chose is played "
                       "as AdLib in this version.");

    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    auto* apply = new wxButton(page, wxID_APPLY, "&Apply");
    apply->SetToolTip("Keep these settings and go back.");
    auto* cancel = new wxButton(page, wxID_CANCEL, "Cancel");
    cancel->SetToolTip("Go back without changing the settings.");
    buttons->AddStretchSpacer();
    buttons->Add(apply, 0, wxRIGHT, gap);
    buttons->Add(cancel);
    // The Graphics page's controls show the saved settings while this page is open (OpenPage).
    apply->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        options_ = EditedOptions();
        SaveOptions();
        ClosePage();
    });
    cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        ShowOptions(options_);
        ClosePage();
    });

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(grid, 0, wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(sound_, 0, wxLEFT | wxRIGHT | wxTOP, margin);
    all->AddStretchSpacer();
    all->Add(buttons, 0, wxEXPAND | wxALL, margin);
    page->SetSizer(all);
    return page;
}

void LauncherFrame::ShowOptions(const Options& o) {
    speed_->SetValue(o.frameTicks);
    aspect_->SetSelection(o.aspect43 ? 0 : 1);
    FillScales();
    scale_->SetSelection(o.scale - MIN_SCALE);
    fullscreen_->SetValue(o.fullscreen);
    sound_->SetValue(o.sound);
}

Options LauncherFrame::EditedOptions() const {
    Options o;
    o.frameTicks = speed_->GetValue();
    o.aspect43 = aspect_->GetSelection() != 1;
    o.scale = scale_->GetSelection() + MIN_SCALE;
    o.fullscreen = fullscreen_->GetValue();
    o.sound = sound_->GetValue();
    return o;
}

wxWindow* LauncherFrame::CreateKeysPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(12), gap = FromDIP(8), small = FromDIP(4);

    auto* heading = new wxStaticText(page, wxID_ANY, "Key bindings");
    heading->SetFont(GetFont().Bold().Scaled(1.2f));
    auto* headingRow = new wxBoxSizer(wxHORIZONTAL);
    headingRow->Add(heading, 0, wxALIGN_CENTER_VERTICAL);
    headingRow->Add(InfoIcon(page, "Click a key to change it. Keys are the keyboard's places, whatever its layout. "
                                   "A connected gamepad acts as the joystick."),
                    0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(6));

    // A box per group with a label and a key button per action, in two columns of about the same height:
    // Flying above the keys that can't be changed, Weapons above Views and game.
    wxStaticBoxSizer* boxes[keys::GROUP_COUNT];
    wxFlexGridSizer* grids[keys::GROUP_COUNT];
    for (int g = 0; g < keys::GROUP_COUNT; ++g) {
        boxes[g] = new wxStaticBoxSizer(wxVERTICAL, page, keys::GROUP_TITLES[g]);
        grids[g] = new wxFlexGridSizer(2, small, gap);
        grids[g]->AddGrowableCol(1);
        boxes[g]->Add(grids[g], 0, wxEXPAND | wxALL, gap);
    }
    for (int i = 0; i < keys::ACTION_COUNT; ++i) {
        const keys::Action& a = keys::ACTIONS[i];
        wxWindow* box = boxes[a.group]->GetStaticBox();
        grids[a.group]->Add(new wxStaticText(box, wxID_ANY, a.label), 0, wxALIGN_CENTER_VERTICAL);
        auto* button = new wxButton(box, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(FromDIP(120), -1));
        button->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&) { ChangeKey(i); });
        grids[a.group]->Add(button, 0, wxEXPAND);
        keyButtons_.push_back(button);
    }
    auto* fixedBox = new wxStaticBoxSizer(wxVERTICAL, page, "Keys that keep their job");
    wxWindow* xb = fixedBox->GetStaticBox();
    auto* fixedGrid = new wxFlexGridSizer(2, small, FromDIP(16));
    for (int i = 0; i < keys::FIXED_COUNT; ++i) {
        fixedGrid->Add(new wxStaticText(xb, wxID_ANY, keys::FIXED[i].keys));
        fixedGrid->Add(new wxStaticText(xb, wxID_ANY, keys::FIXED[i].what));
    }
    fixedBox->Add(fixedGrid, 0, wxALL, gap);

    auto* left = new wxBoxSizer(wxVERTICAL);
    left->Add(boxes[keys::FLYING], 0, wxEXPAND);
    left->Add(fixedBox, 0, wxEXPAND | wxTOP, margin);
    auto* right = new wxBoxSizer(wxVERTICAL);
    right->Add(boxes[keys::WEAPONS], 0, wxEXPAND);
    right->Add(boxes[keys::VIEWS], 0, wxEXPAND | wxTOP, margin);
    auto* columns = new wxBoxSizer(wxHORIZONTAL);
    columns->Add(left, 1, wxEXPAND);
    columns->Add(right, 1, wxEXPAND | wxLEFT, margin);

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
    apply->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        bindings_ = edited_;
        keys::Save(bindings_);
        ClosePage();
    });
    cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ClosePage(); });

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(headingRow, 0, wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(columns, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(buttons, 0, wxEXPAND | wxALL, margin);
    page->SetSizer(all);
    return page;
}

// The display settings (part of Options, as the game takes them), then the enhanced view's.
wxWindow* LauncherFrame::CreateGraphicsPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(12), gap = FromDIP(8), small = FromDIP(4);

    // The window, in a box of its own beside the dots.
    auto* windowBox = new wxStaticBoxSizer(wxVERTICAL, page, "Window");
    wxWindow* wb = windowBox->GetStaticBox();
    auto* displayGrid = new wxFlexGridSizer(2, gap, gap);
    // Alt+A is the page's Apply.
    displayGrid->Add(new wxStaticText(wb, wxID_ANY, "As&pect:"), 0, wxALIGN_CENTER_VERTICAL);
    aspect_ = new wxChoice(wb, wxID_ANY);
    aspect_->Append("4:3 (as on a VGA monitor)");
    aspect_->Append("1:1 (square pixels)");
    aspect_->SetToolTip("4:3 stretches the 320x200 picture to a 4:3 area like the monitors of 1992; 1:1 shows "
                        "it with square pixels.");
    displayGrid->Add(aspect_, 0, wxALIGN_CENTER_VERTICAL);
    displayGrid->Add(new wxStaticText(wb, wxID_ANY, "&Window size:"), 0, wxALIGN_CENTER_VERTICAL);
    scale_ = new wxChoice(wb, wxID_ANY);
    scale_->SetToolTip("The window's size when the game starts. Alt+Enter switches to full screen.");
    displayGrid->Add(scale_, 0, wxALIGN_CENTER_VERTICAL);
    fullscreen_ = new wxCheckBox(wb, wxID_ANY, "Start in f&ull screen (Alt+Enter switches)");
    windowBox->Add(displayGrid, 0, wxLEFT | wxRIGHT | wxTOP, gap);
    windowBox->Add(fullscreen_, 0, wxALL, gap);
    aspect_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { FillScales(); });

    // Ground dots
    auto* dotsBox = new wxStaticBoxSizer(wxVERTICAL, page, "Ground proximity dots");
    wxWindow* db = dotsBox->GetStaticBox();
    smoothDots_ = new wxCheckBox(db, wxID_ANY, "&Smooth ground dots (drawn at the display's frame rate)");
    smoothDots_->SetToolTip("On: the enhanced view draws the dots itself at every displayed frame, moving with "
                            "the view, with the settings below. Off: the original's one-pixel "
                            "dots, moved only at the game's own frame rate, out to about 4 cells and below 4000.");
    auto* smoothRow = new wxBoxSizer(wxHORIZONTAL);
    smoothRow->Add(smoothDots_, 0, wxALIGN_CENTER_VERTICAL);
    smoothRow->Add(InfoIcon(db, "Near the ground the game draws a grid of dots on it, so that height and speed "
                                "can be judged over the sea."),
                   0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(6));
    dotsBox->Add(smoothRow, 0, wxLEFT | wxRIGHT | wxTOP, gap);
    auto* grid = new wxFlexGridSizer(4, small, gap);
    grid->AddGrowableCol(1);
    for (const DotValue& d : DOT_VALUES) {
        wxSlider* slider;
        wxSpinCtrl* field;
        SliderRow(db, grid, d.label, d.note, d.tip, d.min, d.max, d.step, &slider, &field);
        dotSliders_.push_back(slider);
        dotFields_.push_back(field);
    }
    dotsBox->Add(grid, 0, wxEXPAND | wxALL, gap);
    smoothDots_->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { UpdateGraphicsState(); });

    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    auto* defaults = new wxButton(page, wxID_ANY, "&Default");
    defaults->SetToolTip("Put every setting back to its default.");
    auto* apply = new wxButton(page, wxID_APPLY, "&Apply");
    apply->SetToolTip("Keep these settings and go back.");
    auto* cancel = new wxButton(page, wxID_CANCEL, "Cancel");
    cancel->SetToolTip("Go back without changing the settings.");
    buttons->Add(defaults);
    buttons->AddStretchSpacer();
    buttons->Add(apply, 0, wxRIGHT, gap);
    buttons->Add(cancel);
    defaults->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        Options o = EditedOptions();
        const Options d;
        o.aspect43 = d.aspect43;
        o.scale = d.scale;
        o.fullscreen = d.fullscreen;
        ShowOptions(o);
        ShowGraphics(Graphics());
    });
    // Options and Graphics share options_; the other page's controls show the saved settings (OpenPage).
    apply->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        options_ = EditedOptions();
        SaveOptions();
        graphics_ = EditedGraphics();
        settings::SetInt(GRAPHICS, "SmoothGroundDots", graphics_.smoothDots ? 1 : 0);
        for (const DotValue& d : DOT_VALUES) settings::SetInt(GRAPHICS, d.key, graphics_.*d.field);
        ClosePage();
    });
    cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        ShowOptions(options_);
        ClosePage();
    });

    // Two sections, so the page has a heading; what applies when is in its (i).
    auto* heading = new wxStaticText(page, wxID_ANY, "Graphics");
    heading->SetFont(GetFont().Bold().Scaled(1.2f));
    auto* headingRow = new wxBoxSizer(wxHORIZONTAL);
    headingRow->Add(heading, 0, wxALIGN_CENTER_VERTICAL);
    headingRow->Add(InfoIcon(page, NEXT_START), 0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(6));

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(headingRow, 0, wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(windowBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(dotsBox, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(buttons, 0, wxEXPAND | wxALL, margin);
    page->SetSizer(all);
    return page;
}

wxWindow* LauncherFrame::CreateAircraftPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(12), gap = FromDIP(8);

    auto* planesBox = new wxStaticBoxSizer(wxVERTICAL, page, "Aircraft");
    wxWindow* pb = planesBox->GetStaticBox();
    auto* sizeGrid = new wxFlexGridSizer(4, gap, gap);
    sizeGrid->AddGrowableCol(1);
    SliderRow(pb, sizeGrid, "A&ircraft size:", "%",
              "Every aircraft and its shadow are drawn at this percent of their size in the game. "
              "100 = as in the original, 42 = real-life size.",
              MIN_PLANE_SIZE, MAX_PLANE_SIZE, 10, &planeSlider_, &planeField_,
              wxString("The aircraft models are 2.4 times larger than real life by default, so 42 = real-life size. ") +
                  NEXT_START);
    SliderRow(pb, sizeGrid, "&Hit box size:", "%",
              "The size of the area around each aircraft that a bullet or rocket must pass through to hit it. "
              "100 = as in the original.",
              MIN_HITBOX_SIZE, MAX_HITBOX_SIZE, 10, &hitboxSlider_, &hitboxField_,
              "How easy the aircraft are to hit with guns and rockets. Lower = harder to hit. Smaller aircraft "
              "with the same hit box are just as easy to hit as before.");
    planesBox->Add(sizeGrid, 0, wxEXPAND | wxALL, gap);

    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    auto* defaults = new wxButton(page, wxID_ANY, "&Default");
    defaults->SetToolTip("Put every setting back to its default (as in the original).");
    auto* apply = new wxButton(page, wxID_APPLY, "&Apply");
    apply->SetToolTip("Keep these settings and go back.");
    auto* cancel = new wxButton(page, wxID_CANCEL, "Cancel");
    cancel->SetToolTip("Go back without changing the settings.");
    buttons->Add(defaults);
    buttons->AddStretchSpacer();
    buttons->Add(apply, 0, wxRIGHT, gap);
    buttons->Add(cancel);
    defaults->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ShowAircraft(AircraftSize()); });
    apply->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        aircraft_ = EditedAircraft();
        settings::SetInt(AIRCRAFT_SECTION, "AircraftSize", aircraft_.planeSize);
        settings::SetInt(AIRCRAFT_SECTION, "HitBoxSize", aircraft_.hitboxSize);
        ClosePage();
    });
    cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ClosePage(); });

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(planesBox, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(buttons, 0, wxEXPAND | wxALL, margin);
    page->SetSizer(all);
    return page;
}

void LauncherFrame::ShowAircraft(const AircraftSize& d) {
    planeField_->SetValue(d.planeSize);
    planeSlider_->SetValue(d.planeSize);
    hitboxField_->SetValue(d.hitboxSize);
    hitboxSlider_->SetValue(d.hitboxSize);
}

AircraftSize LauncherFrame::EditedAircraft() const {
    AircraftSize d;
    // The sliders have the numbers as typed, even while a field hasn't taken its number yet.
    d.planeSize = planeSlider_->GetValue();
    d.hitboxSize = hitboxSlider_->GetValue();
    return d;
}

void LauncherFrame::ShowGraphics(const Graphics& g) {
    smoothDots_->SetValue(g.smoothDots);
    for (int i = 0; i < DOT_VALUE_COUNT; ++i) {
        dotFields_[i]->SetValue(g.*DOT_VALUES[i].field);
        dotSliders_[i]->SetValue(g.*DOT_VALUES[i].field);
    }
    UpdateGraphicsState();
}

Graphics LauncherFrame::EditedGraphics() const {
    Graphics g;
    g.smoothDots = smoothDots_->GetValue();
    // The sliders have the numbers as typed, even while a field hasn't taken its number yet.
    for (int i = 0; i < DOT_VALUE_COUNT; ++i) g.*DOT_VALUES[i].field = dotSliders_[i]->GetValue();
    return g;
}

// The values are for the smooth dots only.
void LauncherFrame::UpdateGraphicsState() {
    const bool on = smoothDots_->GetValue();
    for (int i = 0; i < DOT_VALUE_COUNT; ++i) {
        dotSliders_[i]->Enable(on);
        dotFields_[i]->Enable(on);
    }
}

void LauncherFrame::CreateMenus() {
    auto* file = new wxMenu;
    file->Append(wxID_PREFERENCES, wxString::FromUTF8("&Preferences…"));
    file->AppendSeparator();
    file->Append(wxID_EXIT, "E&xit\tAlt+F4");
    auto* settingsMenu = new wxMenu;
    for (const SettingsItem& item : SETTINGS_ITEMS) settingsMenu->Append(item.id, wxString::FromUTF8(item.text));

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
    for (const SettingsItem& item : SETTINGS_ITEMS) {
        const int page = item.page;
        Bind(wxEVT_MENU, [this, page](wxCommandEvent&) { OpenPage(page); }, item.id);
    }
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

void LauncherFrame::FillScales() {
    const int pick = scale_->GetSelection();
    const int h = aspect_->GetSelection() == 1 ? 200 : 240;
    scale_->Clear();
    for (int s = MIN_SCALE; s <= MAX_SCALE; ++s) scale_->Append(wxString::Format(L"%d × %d", 320 * s, h * s));
    scale_->SetSelection(pick >= 0 ? pick : DEFAULT_SCALE - MIN_SCALE);
}

void LauncherFrame::UpdateState() {
    const wxString dir = folder_->GetValue(), program = program_->GetValue();
    const bool haveProgram = wxFileName::FileExists(program);
    const wxString missing = MissingGameFile(dir);
    const wxString wrong = missing.empty() ? WrongRelease(dir) : wxString();
    wxString note;
    if (!missing.empty())
        note = wxString::Format("This folder needs the game's files: %s is missing.", missing);
    else if (!wrong.empty())
        note = wrong;
    else if (!haveProgram)
        note = wxString::Format("%s isn't there.", wxFileName(program).GetFullName());
    else
        note = "Found the game's files.";
    const bool ok = haveProgram && missing.empty() && wrong.empty();
    statusIcon_->Show(!ok);
    filesWrong_ = !missing.empty() || !wrong.empty();
    statusIcon_->SetCursor(filesWrong_ ? wxCursor(wxCURSOR_HAND) : wxNullCursor);
    statusIcon_->SetToolTip(filesWrong_ ? "Get the CD-ROM version 1.2 at the Internet Archive" : "");
    statusNote_->SetLabel(note);
    // A wrong-release note is longer than the box is wide: it wraps to the box in a PAGE_WIDTH window (less the
    // margins, the box's insides and border and the warning sign).
    statusNote_->Wrap(FromDIP(PAGE_WIDTH) - 2 * FromDIP(12) - 2 * FromDIP(8) - FromDIP(8) -
                      statusIcon_->GetSize().GetWidth() - FromDIP(4));
    play_->Enable(ok);
    // The window takes the note's height.
    if (book_->GetSelection() == PAGE_MAIN) FitPage();
    play_->GetParent()->Layout();
}

void LauncherFrame::BrowseFolder() {
    wxDirDialog dialog(this, "Choose the folder with the game's files", folder_->GetValue(),
                       wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
    if (dialog.ShowModal() == wxID_OK) folder_->SetValue(dialog.GetPath());  // raises wxEVT_TEXT
}

void LauncherFrame::BrowseProgram() {
    wxFileName current(program_->GetValue());
#ifdef __WXMSW__
    const char* const filter = "Programs (*.exe)|*.exe|All files (*.*)|*.*";
#else
    const char* const filter = "All files|*";
#endif
    wxFileDialog dialog(this, "Choose aotp-enhanced", current.GetPath(), current.GetFullName(), filter,
                        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dialog.ShowModal() == wxID_OK) program_->SetValue(dialog.GetPath());  // raises wxEVT_TEXT
}

void LauncherFrame::Play() {
    Save();
    GameOptions options;
    options.program = wxFileName(program_->GetValue()).GetFullPath();
    options.gameDir = wxFileName(folder_->GetValue()).GetFullPath();
    options.frameTicks = options_.frameTicks;
    options.aspect43 = options_.aspect43;
    options.scale = options_.scale;
    options.fullscreen = options_.fullscreen;
    options.sound = options_.sound;
    options.keys = keys::Argument(bindings_);
    options.graphics = graphics_;
    options.aircraft = aircraft_;
    wxString error;
    if (!LaunchGame(options, error)) wxMessageBox(error, APP_TITLE, wxOK | wxICON_ERROR, this);
}

void LauncherFrame::Save() {
    // A folder or program left at its default is stored empty, so it follows the launcher if it moves.
    const wxString dir = folder_->GetValue(), program = program_->GetValue();
    settings::SetString(SECTION, "GameFolder",
                        wxFileName(dir).SameAs(wxFileName(DefaultGameDir())) ? wxString() : dir);
    settings::SetString(SECTION, "Program",
                        wxFileName(program).SameAs(wxFileName(DefaultProgram())) ? wxString() : program);
    SaveOptions();
    settings::SaveWindowPosition(SECTION, this);
}

void LauncherFrame::SaveOptions() {
    settings::SetInt(SECTION, "FrameTicks", options_.frameTicks);
    settings::SetInt(SECTION, "Aspect43", options_.aspect43 ? 1 : 0);
    settings::SetInt(SECTION, "Scale", options_.scale);
    settings::SetInt(SECTION, "Fullscreen", options_.fullscreen ? 1 : 0);
    settings::SetInt(SECTION, "Sound", options_.sound ? 1 : 0);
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

// PAGE_WIDTH, or WIDE_PAGE_WIDTH for a page whose content needs more (its own width if even that is too narrow).
int LauncherFrame::FitWidth(wxWindow* page) const {
    const int need = page->GetBestSize().GetWidth();
    if (need <= FromDIP(PAGE_WIDTH)) return FromDIP(PAGE_WIDTH);
    return wxMax(FromDIP(WIDE_PAGE_WIDTH), need);
}

// The window takes the height of the page shown (the book on its own would take the largest page's) and the
// same width on every page.
void LauncherFrame::FitPage() {
    wxWindow* page = book_->GetCurrentPage();
    SetClientSize(FitWidth(page), page->GetBestSize().GetHeight());
}

void LauncherFrame::ShowEditedKeys() {
    for (int i = 0; i < keys::ACTION_COUNT; ++i) {
        const wxString name = keys::Name(edited_[i]);
        // Buttons treat '&' as a mnemonic marker.
        wxString label = name;
        label.Replace("&", "&&");
        keyButtons_[i]->SetLabel(label);
        keyButtons_[i]->SetToolTip(wxString::Format("%s: %s. Click to change it.", keys::ACTIONS[i].label, name));
        // A key that differs from the game's own stands out.
        wxFont font = keyButtons_[i]->GetParent()->GetFont();
        if (edited_[i] != keys::ACTIONS[i].def) font.MakeBold();
        keyButtons_[i]->SetFont(font);
    }
    book_->GetPage(PAGE_KEYS)->Layout();
}

// A settings page starts from the saved settings; the Game settings menu waits until it is closed.
void LauncherFrame::OpenPage(int page) {
    if (book_->GetSelection() == page) return;
    if (page == PAGE_KEYS) {
        edited_ = bindings_;
        ShowEditedKeys();
    } else if (page == PAGE_OPTIONS) {
        ShowOptions(options_);
    } else if (page == PAGE_AIRCRAFT) {
        ShowAircraft(aircraft_);
    } else {
        ShowOptions(options_);
        ShowGraphics(graphics_);
    }
    book_->ChangeSelection(page);
    FitPage();
    for (const SettingsItem& item : SETTINGS_ITEMS) GetMenuBar()->Enable(item.id, false);
    SetDefaultItem(book_->GetPage(page)->FindWindow(wxID_APPLY));
    if (page == PAGE_KEYS) keyButtons_.front()->SetFocus();
    else if (page == PAGE_OPTIONS) speed_->SetFocus();
    else if (page == PAGE_AIRCRAFT) planeSlider_->SetFocus();
    else aspect_->SetFocus();
}

void LauncherFrame::ClosePage() {
    book_->ChangeSelection(PAGE_MAIN);
    FitPage();
    for (const SettingsItem& item : SETTINGS_ITEMS) GetMenuBar()->Enable(item.id, true);
    SetDefaultItem(play_);
    play_->SetFocus();
}

void LauncherFrame::ChangeKey(int action) {
    const wxString label = keys::ACTIONS[action].label;
    const int key = keys::AskKey(this, label);
    if (key < 0 || key == edited_[action]) return;
    if (key != 0) {
        for (int other = 0; other < keys::ACTION_COUNT; ++other) {
            if (other == action || edited_[other] != key) continue;
            const wxString question = wxString::Format(
                "%s is already the key for %s.\n\nUse it for %s instead? %s will have no key.", keys::Name(key),
                keys::ACTIONS[other].label, label, keys::ACTIONS[other].label);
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
    const wxString blurb = "Starts aotp-enhanced, the enhanced SDL3 port of Aces of the Pacific (Dynamix, 1992).";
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
