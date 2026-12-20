/***************************************************************
 * Name:      BendiCAMMain.cpp
 * Purpose:   Code for Application Frame
 * Author:    David Bender (d_bender@bluewin.ch)
 * Created:   2026-02-12
 * Copyright: David Bender ()
 * License:
 **************************************************************/

#include "BendiCAMMain.h"
#include <wx/msgdlg.h>
#include <wx/choicdlg.h>
#include <wx/textdlg.h>

//(*InternalHeaders(BendiCAMFrame)
#include <wx/intl.h>
#include <wx/string.h>
//*)

//helper functions
enum wxbuildinfoformat {
    short_f, long_f };

wxString wxbuildinfo(wxbuildinfoformat format)
{
    wxString wxbuild(wxVERSION_STRING);

    if (format == long_f )
    {
#if defined(__WXMSW__)
        wxbuild << _T("-Windows");
#elif defined(__UNIX__)
        wxbuild << _T("-Linux");
#endif

#if wxUSE_UNICODE
        wxbuild << _T("-Unicode build");
#else
        wxbuild << _T("-ANSI build");
#endif // wxUSE_UNICODE
    }

    return wxbuild;
}

static std::string escapeJson(const std::string& s) {
    std::string res;
    for (char c : s) {
        if (c == '\\') res += "\\\\";
        else if (c == '"') res += "\\\"";
        else if (c == '\n') res += "\\n";
        else if (c == '\r') res += "\\r";
        else if (c == '\t') res += "\\t";
        else res += c;
    }
    return res;
}

struct JsonValue {
    enum Type { NUL, BOOL, NUMBER, STRING, ARRAY, OBJECT } type = NUL;
    bool boolVal = false;
    double numVal = 0.0;
    std::string strVal;
    std::vector<JsonValue> arrVal;
    std::map<std::string, JsonValue> objVal;

    const JsonValue& operator[](const std::string& key) const {
        static JsonValue nullVal;
        if (type == OBJECT) {
            auto it = objVal.find(key);
            if (it != objVal.end()) return it->second;
        }
        return nullVal;
    }
    const JsonValue& operator[](size_t idx) const {
        static JsonValue nullVal;
        if (type == ARRAY && idx < arrVal.size()) return arrVal[idx];
        return nullVal;
    }
};

class JsonParser {
    std::string src;
    size_t pos = 0;

    void skipWhitespace() {
        while (pos < src.size() && (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\n' || src[pos] == '\r')) {
            pos++;
        }
    }

public:
    JsonValue parse(const std::string& jsonText) {
        src = jsonText;
        pos = 0;
        skipWhitespace();
        return parseValue();
    }

private:
    JsonValue parseValue() {
        skipWhitespace();
        if (pos >= src.size()) return JsonValue();
        char c = src[pos];
        if (c == '{') return parseObject();
        if (c == '[') return parseArray();
        if (c == '"') return parseString();
        if (c == 't' || c == 'f') return parseBool();
        if (c == '-' || (c >= '0' && c <= '9')) return parseNumber();
        return JsonValue();
    }

    JsonValue parseObject() {
        JsonValue val;
        val.type = JsonValue::OBJECT;
        pos++;
        skipWhitespace();
        if (pos < src.size() && src[pos] == '}') { pos++; return val; }
        while (pos < src.size()) {
            skipWhitespace();
            if (src[pos] != '"') break;
            JsonValue keyVal = parseString();
            skipWhitespace();
            if (pos < src.size() && src[pos] == ':') pos++;
            JsonValue childVal = parseValue();
            val.objVal[keyVal.strVal] = childVal;
            skipWhitespace();
            if (pos < src.size() && src[pos] == ',') pos++;
            else if (pos < src.size() && src[pos] == '}') { pos++; break; }
        }
        return val;
    }

    JsonValue parseArray() {
        JsonValue val;
        val.type = JsonValue::ARRAY;
        pos++;
        skipWhitespace();
        if (pos < src.size() && src[pos] == ']') { pos++; return val; }
        while (pos < src.size()) {
            val.arrVal.push_back(parseValue());
            skipWhitespace();
            if (pos < src.size() && src[pos] == ',') pos++;
            else if (pos < src.size() && src[pos] == ']') { pos++; break; }
        }
        return val;
    }

    JsonValue parseString() {
        JsonValue val;
        val.type = JsonValue::STRING;
        pos++;
        std::string s;
        while (pos < src.size()) {
            char c = src[pos++];
            if (c == '"') break;
            if (c == '\\' && pos < src.size()) {
                char esc = src[pos++];
                if (esc == '"') s += '"';
                else if (esc == '\\') s += '\\';
                else if (esc == 'n') s += '\n';
                else if (esc == 'r') s += '\r';
                else if (esc == 't') s += '\t';
                else s += esc;
            } else {
                s += c;
            }
        }
        val.strVal = s;
        return val;
    }

    JsonValue parseBool() {
        JsonValue val;
        val.type = JsonValue::BOOL;
        if (src.compare(pos, 4, "true") == 0) { val.boolVal = true; pos += 4; }
        else if (src.compare(pos, 5, "false") == 0) { val.boolVal = false; pos += 5; }
        return val;
    }

    JsonValue parseNumber() {
        JsonValue val;
        val.type = JsonValue::NUMBER;
        size_t start = pos;
        if (src[pos] == '-') pos++;
        while (pos < src.size() && ((src[pos] >= '0' && src[pos] <= '9') || src[pos] == '.' || src[pos] == 'e' || src[pos] == 'E' || src[pos] == '+' || src[pos] == '-')) {
            pos++;
        }
        std::string numStr = src.substr(start, pos - start);
        val.numVal = std::atof(numStr.c_str());
        return val;
    }
};

//(*IdInit(BendiCAMFrame)
const wxWindowID BendiCAMFrame::ID_PANEL1 = wxNewId();
const wxWindowID BendiCAMFrame::ID_PANEL2 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICBOX3 = wxNewId();
const wxWindowID BendiCAMFrame::ID_CHECKLISTBOX1 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICBOX4 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TREECTRL1 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT1 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL2 = wxNewId();
const wxWindowID BendiCAMFrame::ID_BUTTON1 = wxNewId();
const wxWindowID BendiCAMFrame::ID_BUTTON2 = wxNewId();
const wxWindowID BendiCAMFrame::ID_CHECKBOX1 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT2 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL3 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICBOX2 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL1 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICBOX5 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT3 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL4 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT4 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL5 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT5 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL6 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT6 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL7 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT7 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL8 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT8 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL9 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT9 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL10 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT12 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL13 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICBOX6 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT10 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL11 = wxNewId();
const wxWindowID BendiCAMFrame::ID_STATICTEXT11 = wxNewId();
const wxWindowID BendiCAMFrame::ID_TEXTCTRL12 = wxNewId();
const wxWindowID BendiCAMFrame::ID_BUTTON3 = wxNewId();
const wxWindowID BendiCAMFrame::idMenuOpen = wxNewId();
const wxWindowID BendiCAMFrame::idMenuOpenProject = wxNewId();
const wxWindowID BendiCAMFrame::idMenuSaveProject = wxNewId();
const wxWindowID BendiCAMFrame::ID_MENUITEM1 = wxNewId();
const wxWindowID BendiCAMFrame::idMenuAbout = wxNewId();
const wxWindowID BendiCAMFrame::ID_TIMER = wxNewId();
//*)

BEGIN_EVENT_TABLE(BendiCAMFrame,wxFrame)
    //(*EventTable(BendiCAMFrame)
    //*)
END_EVENT_TABLE()

BendiCAMFrame::BendiCAMFrame(wxWindow* parent,wxWindowID id)
{
    //(*Initialize(BendiCAMFrame)
    wxMenu* Menu1;
    wxMenu* Menu2;
    wxMenuBar* MenuBar1;
    wxMenuItem* MenuItem1;
    wxMenuItem* MenuItem2;
    wxMenuItem* MenuItemOpen;
    wxMenuItem* MenuItemOpenProject;
    wxMenuItem* MenuItemSaveProject;

    Create(parent, wxID_ANY, _("BendiCAM"), wxDefaultPosition, wxDefaultSize, wxDEFAULT_FRAME_STYLE|wxBORDER_DOUBLE, _T("wxID_ANY"));
    SetClientSize(wxSize(927,770));
    PanelDrawing = new wxPanel(this, ID_PANEL1, wxPoint(24,24), wxSize(320,360), wxBORDER_SUNKEN|wxTAB_TRAVERSAL|wxVSCROLL|wxHSCROLL, _T("ID_PANEL1"));
    PanelDrawing->SetBackgroundColour(wxColour(255,255,255));
    Panel3D = new wxPanel(this, ID_PANEL2, wxPoint(352,24), wxSize(316,360), wxBORDER_SUNKEN|wxTAB_TRAVERSAL, _T("ID_PANEL2"));
    Panel3D->SetBackgroundColour(wxColour(245,245,250));
    StaticBoxLayers = new wxStaticBox(this, ID_STATICBOX3, _("Layers"), wxPoint(680,24), wxSize(223,170), 0, _T("ID_STATICBOX3"));
    CheckListBoxLayers = new wxCheckListBox(this, ID_CHECKLISTBOX1, wxPoint(692,44), wxSize(199,140), 0, 0, 0, wxDefaultValidator, _T("ID_CHECKLISTBOX1"));
    StaticBoxParts = new wxStaticBox(this, ID_STATICBOX4, _("Parts"), wxPoint(680,195), wxSize(223,195), 0, _T("ID_STATICBOX4"));
    TreeCtrlParts = new wxTreeCtrl(this, ID_TREECTRL1, wxPoint(692,212), wxSize(199,48), wxTR_HAS_BUTTONS|wxTR_LINES_AT_ROOT|wxTR_HIDE_ROOT|wxTR_SINGLE, wxDefaultValidator, _T("ID_TREECTRL1"));
    StaticTextDepth = new wxStaticText(this, ID_STATICTEXT1, _("Depth (mm):"), wxPoint(692,266), wxDefaultSize, 0, _T("ID_STATICTEXT1"));
    TextCtrlDepth = new wxTextCtrl(this, ID_TEXTCTRL2, _T("5.0"), wxPoint(768,264), wxSize(123,22), wxTE_PROCESS_ENTER, wxDefaultValidator, _T("ID_TEXTCTRL2"));
    ButtonCreatePart = new wxButton(this, ID_BUTTON1, _("Create part"), wxPoint(692,290), wxSize(96,24), 0, wxDefaultValidator, _T("ID_BUTTON1"));
    ButtonAddToPart = new wxButton(this, ID_BUTTON2, _("Add to part"), wxPoint(795,290), wxSize(96,24), 0, wxDefaultValidator, _T("ID_BUTTON2"));
    CheckBoxClosePolylines = new wxCheckBox(this, ID_CHECKBOX1, _("Close Matching Endpoints"), wxPoint(692,318), wxSize(205,34), 0, wxDefaultValidator, _T("ID_CHECKBOX1"));
    CheckBoxClosePolylines->SetValue(true);
    StaticTextConnTol = new wxStaticText(this, ID_STATICTEXT2, _("Matching Tolerance:"), wxPoint(692,358), wxDefaultSize, 0, _T("ID_STATICTEXT2"));
    TextCtrlConnTolerance = new wxTextCtrl(this, ID_TEXTCTRL3, _T("0.1"), wxPoint(825,356), wxSize(66,22), 0, wxDefaultValidator, _T("ID_TEXTCTRL3"));
    StaticBoxStatus = new wxStaticBox(this, ID_STATICBOX2, _("Status"), wxPoint(16,664), wxSize(896,96), 0, _T("ID_STATICBOX2"));
    TextCtrlStatus = new wxTextCtrl(this, ID_TEXTCTRL1, _("Running\n"), wxPoint(24,680), wxSize(880,64), wxTE_MULTILINE|wxVSCROLL, wxDefaultValidator, _T("ID_TEXTCTRL1"));
    StaticBoxTool = new wxStaticBox(this, ID_STATICBOX5, _("Tool (Milling Cutter)"), wxPoint(680,396), wxSize(223,135), 0, _T("ID_STATICBOX5"));
    StaticTextToolDiameter = new wxStaticText(this, ID_STATICTEXT3, _("Diameter (mm):"), wxPoint(692,416), wxDefaultSize, 0, _T("ID_STATICTEXT3"));
    TextCtrlToolDiameter = new wxTextCtrl(this, ID_TEXTCTRL4, _T("2"), wxPoint(768,414), wxSize(40,22), wxTE_RIGHT, wxDefaultValidator, _T("ID_TEXTCTRL4"));
    StaticTextToolRPM = new wxStaticText(this, ID_STATICTEXT4, _("RPM (min^-1):"), wxPoint(815,416), wxDefaultSize, 0, _T("ID_STATICTEXT4"));
    TextCtrlToolRPM = new wxTextCtrl(this, ID_TEXTCTRL5, _T("12000"), wxPoint(880,414), wxSize(40,22), wxTE_RIGHT, wxDefaultValidator, _T("ID_TEXTCTRL5"));
    StaticTextToolFeedXY = new wxStaticText(this, ID_STATICTEXT5, _("Feed XY (mm/min):"), wxPoint(692,442), wxDefaultSize, 0, _T("ID_STATICTEXT5"));
    TextCtrlToolFeedXY = new wxTextCtrl(this, ID_TEXTCTRL6, _T("500"), wxPoint(768,440), wxSize(40,22), wxTE_RIGHT, wxDefaultValidator, _T("ID_TEXTCTRL6"));
    StaticTextToolFeedZ = new wxStaticText(this, ID_STATICTEXT6, _("Feed Z (mm/min):"), wxPoint(815,442), wxDefaultSize, 0, _T("ID_STATICTEXT6"));
    TextCtrlToolFeedZ = new wxTextCtrl(this, ID_TEXTCTRL7, _T("250"), wxPoint(880,440), wxSize(40,22), wxTE_RIGHT, wxDefaultValidator, _T("ID_TEXTCTRL7"));
    StaticTextToolStepdown = new wxStaticText(this, ID_STATICTEXT7, _("Stepdown (mm):"), wxPoint(692,468), wxDefaultSize, 0, _T("ID_STATICTEXT7"));
    TextCtrlToolStepdown = new wxTextCtrl(this, ID_TEXTCTRL8, _T("1"), wxPoint(768,466), wxSize(40,22), wxTE_RIGHT, wxDefaultValidator, _T("ID_TEXTCTRL8"));
    StaticTextToolStepover = new wxStaticText(this, ID_STATICTEXT8, _("Stepover (%):"), wxPoint(815,468), wxDefaultSize, 0, _T("ID_STATICTEXT8"));
    TextCtrlToolStepover = new wxTextCtrl(this, ID_TEXTCTRL9, _T("70"), wxPoint(880,466), wxSize(40,22), wxTE_RIGHT, wxDefaultValidator, _T("ID_TEXTCTRL9"));
    StaticTextToolRampAngle = new wxStaticText(this, ID_STATICTEXT9, _("Ramp Angle (°):"), wxPoint(692,494), wxDefaultSize, 0, _T("ID_STATICTEXT9"));
    TextCtrlToolRampAngle = new wxTextCtrl(this, ID_TEXTCTRL10, _T("20"), wxPoint(768,492), wxSize(40,22), wxTE_RIGHT, wxDefaultValidator, _T("ID_TEXTCTRL10"));
    StaticTextToolOvercut = new wxStaticText(this, ID_STATICTEXT12, _("Overcut (%):"), wxPoint(815,494), wxDefaultSize, 0, _T("ID_STATICTEXT12"));
    TextCtrlToolOvercut = new wxTextCtrl(this, ID_TEXTCTRL13, _T("30"), wxPoint(880,492), wxSize(40,22), wxTE_RIGHT, wxDefaultValidator, _T("ID_TEXTCTRL13"));
    StaticBoxMaterial = new wxStaticBox(this, ID_STATICBOX6, _("Material & Safety"), wxPoint(680,537), wxSize(223,50), 0, _T("ID_STATICBOX6"));
    StaticTextMatTopHeight = new wxStaticText(this, ID_STATICTEXT10, _("Top Height (mm):"), wxPoint(692,555), wxDefaultSize, 0, _T("ID_STATICTEXT10"));
    TextCtrlMatTopHeight = new wxTextCtrl(this, ID_TEXTCTRL11, _T("10"), wxPoint(768,553), wxSize(40,22), wxTE_RIGHT, wxDefaultValidator, _T("ID_TEXTCTRL11"));
    StaticTextSafeZ = new wxStaticText(this, ID_STATICTEXT11, _("Safe Z (mm):"), wxPoint(815,555), wxDefaultSize, 0, _T("ID_STATICTEXT11"));
    TextCtrlSafeZ = new wxTextCtrl(this, ID_TEXTCTRL12, _T("10"), wxPoint(880,553), wxSize(40,22), wxTE_RIGHT, wxDefaultValidator, _T("ID_TEXTCTRL12"));
    ButtonExportGCode = new wxButton(this, ID_BUTTON3, _("Export EdingCNC G-Code..."), wxPoint(680,595), wxSize(223,28), 0, wxDefaultValidator, _T("ID_BUTTON3"));
    MenuBar1 = new wxMenuBar();
    Menu1 = new wxMenu();
    MenuItemOpen = new wxMenuItem(Menu1, idMenuOpen, _("Open CAD Drawing\tCtrl-O"), _("Open a CAD drawing file"), wxITEM_NORMAL);
    Menu1->Append(MenuItemOpen);
    MenuItemOpenProject = new wxMenuItem(Menu1, idMenuOpenProject, _("Open BendiCAM Project\tCtrl-P"), _("Open a BendiCAM project file"), wxITEM_NORMAL);
    Menu1->Append(MenuItemOpenProject);
    MenuItemSaveProject = new wxMenuItem(Menu1, idMenuSaveProject, _("Save BendiCAM Project\tCtrl-S"), _("Save current project to file"), wxITEM_NORMAL);
    Menu1->Append(MenuItemSaveProject);
    MenuItem1 = new wxMenuItem(Menu1, ID_MENUITEM1, _("Quit\tAlt-F4"), _("Quit the application"), wxITEM_NORMAL);
    Menu1->Append(MenuItem1);
    MenuBar1->Append(Menu1, _("&File"));
    Menu2 = new wxMenu();
    MenuItem2 = new wxMenuItem(Menu2, idMenuAbout, _("About\tF1"), _("Show info about this application"), wxITEM_NORMAL);
    Menu2->Append(MenuItem2);
    MenuBar1->Append(Menu2, _("Help"));
    SetMenuBar(MenuBar1);
    Timer.SetOwner(this, ID_TIMER);
    Timer.Start(200, false);

    Connect(ID_CHECKLISTBOX1, wxEVT_COMMAND_CHECKLISTBOX_TOGGLED, (wxObjectEventFunction)&BendiCAMFrame::OnCheckListBoxLayersToggled);
    Connect(ID_TREECTRL1, wxEVT_COMMAND_TREE_SEL_CHANGED, (wxObjectEventFunction)&BendiCAMFrame::OnTreeCtrlPartsSelChanged);
    Connect(ID_BUTTON1, wxEVT_COMMAND_BUTTON_CLICKED, (wxObjectEventFunction)&BendiCAMFrame::OnButtonCreatePartClick);
    Connect(ID_BUTTON2, wxEVT_COMMAND_BUTTON_CLICKED, (wxObjectEventFunction)&BendiCAMFrame::OnButtonAddToPartClick);
    Connect(ID_CHECKBOX1, wxEVT_COMMAND_CHECKBOX_CLICKED, (wxObjectEventFunction)&BendiCAMFrame::OnCheckBoxClosePolylinesClick);
    Connect(ID_TEXTCTRL4, wxEVT_COMMAND_TEXT_UPDATED, (wxObjectEventFunction)&BendiCAMFrame::OnToolOrMaterialSettingChange);
    Connect(ID_TEXTCTRL5, wxEVT_COMMAND_TEXT_UPDATED, (wxObjectEventFunction)&BendiCAMFrame::OnToolOrMaterialSettingChange);
    Connect(ID_TEXTCTRL6, wxEVT_COMMAND_TEXT_UPDATED, (wxObjectEventFunction)&BendiCAMFrame::OnToolOrMaterialSettingChange);
    Connect(ID_TEXTCTRL7, wxEVT_COMMAND_TEXT_UPDATED, (wxObjectEventFunction)&BendiCAMFrame::OnToolOrMaterialSettingChange);
    Connect(ID_TEXTCTRL8, wxEVT_COMMAND_TEXT_UPDATED, (wxObjectEventFunction)&BendiCAMFrame::OnToolOrMaterialSettingChange);
    Connect(ID_TEXTCTRL9, wxEVT_COMMAND_TEXT_UPDATED, (wxObjectEventFunction)&BendiCAMFrame::OnToolOrMaterialSettingChange);
    Connect(ID_TEXTCTRL10, wxEVT_COMMAND_TEXT_UPDATED, (wxObjectEventFunction)&BendiCAMFrame::OnToolOrMaterialSettingChange);
    Connect(ID_TEXTCTRL13, wxEVT_COMMAND_TEXT_UPDATED, (wxObjectEventFunction)&BendiCAMFrame::OnToolOrMaterialSettingChange);
    Connect(ID_TEXTCTRL11, wxEVT_COMMAND_TEXT_UPDATED, (wxObjectEventFunction)&BendiCAMFrame::OnToolOrMaterialSettingChange);
    Connect(ID_TEXTCTRL12, wxEVT_COMMAND_TEXT_UPDATED, (wxObjectEventFunction)&BendiCAMFrame::OnToolOrMaterialSettingChange);
    Connect(ID_BUTTON3, wxEVT_COMMAND_BUTTON_CLICKED, (wxObjectEventFunction)&BendiCAMFrame::OnExportGCode);
    Connect(idMenuOpen, wxEVT_COMMAND_MENU_SELECTED, (wxObjectEventFunction)&BendiCAMFrame::OnOpen);
    Connect(idMenuOpenProject, wxEVT_COMMAND_MENU_SELECTED, (wxObjectEventFunction)&BendiCAMFrame::OnOpenProject);
    Connect(idMenuSaveProject, wxEVT_COMMAND_MENU_SELECTED, (wxObjectEventFunction)&BendiCAMFrame::OnSaveProject);
    Connect(ID_MENUITEM1, wxEVT_COMMAND_MENU_SELECTED, (wxObjectEventFunction)&BendiCAMFrame::OnQuit);
    Connect(idMenuAbout, wxEVT_COMMAND_MENU_SELECTED, (wxObjectEventFunction)&BendiCAMFrame::OnAbout);
    Connect(ID_TIMER, wxEVT_TIMER, (wxObjectEventFunction)&BendiCAMFrame::OnTimerTrigger);
    Connect(wxID_ANY, wxEVT_CLOSE_WINDOW, (wxObjectEventFunction)&BendiCAMFrame::OnClose);
    //*)

    SetBackgroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE));

    // Configure Splitter Hierarchy and Parent Relationships
    wxBoxSizer* frameSizer = new wxBoxSizer(wxVERTICAL);

    SplitterMain = new wxSplitterWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE | wxSP_3D);
    SplitterMain->SetMinimumPaneSize(50);
    SplitterMain->SetSashGravity(1.0);

    PanelTop = new wxPanel(SplitterMain, wxID_ANY);
    PanelBottom = new wxPanel(SplitterMain, wxID_ANY);

    frameSizer->Add(SplitterMain, 1, wxEXPAND);
    SetSizer(frameSizer);

    wxBoxSizer* topSizer = new wxBoxSizer(wxVERTICAL);
    SplitterTop = new wxSplitterWindow(PanelTop, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE | wxSP_3D);
    SplitterTop->SetMinimumPaneSize(100);
    SplitterTop->SetSashGravity(1.0);

    PanelDrawAnd3D = new wxPanel(SplitterTop, wxID_ANY);
    PanelRight = new wxPanel(SplitterTop, wxID_ANY);

    topSizer->Add(SplitterTop, 1, wxEXPAND);
    PanelTop->SetSizer(topSizer);

    wxBoxSizer* draw3dSizer = new wxBoxSizer(wxVERTICAL);

    // Interactive Canvas Action Banner (for Set Zero and future interactive modes)
    PanelCanvasBanner = new wxPanel(PanelDrawAnd3D, wxID_ANY);
    PanelCanvasBanner->SetBackgroundColour(wxColour(255, 248, 225));
    wxBoxSizer* bannerSizer = new wxBoxSizer(wxHORIZONTAL);

    BannerTitle = new wxStaticText(PanelCanvasBanner, wxID_ANY, _(" [Set Zero] "));
    wxFont bannerTitleFont = BannerTitle->GetFont();
    bannerTitleFont.SetWeight(wxFONTWEIGHT_BOLD);
    BannerTitle->SetFont(bannerTitleFont);
    BannerTitle->SetForegroundColour(wxColour(180, 80, 0));

    BannerInstruction = new wxStaticText(PanelCanvasBanner, wxID_ANY, _("Snap to vertex, click on canvas, or enter coords:"));

    wxStaticText* labelBannerX = new wxStaticText(PanelCanvasBanner, wxID_ANY, _("X:"));
    TextCtrlZeroX = new wxTextCtrl(PanelCanvasBanner, wxID_ANY, _T("0.000"), wxDefaultPosition, wxSize(65, 22), wxTE_RIGHT | wxTE_PROCESS_ENTER);

    wxStaticText* labelBannerY = new wxStaticText(PanelCanvasBanner, wxID_ANY, _("mm   Y:"));
    TextCtrlZeroY = new wxTextCtrl(PanelCanvasBanner, wxID_ANY, _T("0.000"), wxDefaultPosition, wxSize(65, 22), wxTE_RIGHT | wxTE_PROCESS_ENTER);

    wxStaticText* labelBannerMm = new wxStaticText(PanelCanvasBanner, wxID_ANY, _("mm"));

    ButtonBannerApply = new wxButton(PanelCanvasBanner, wxID_ANY, _("Apply"), wxDefaultPosition, wxSize(60, 24));
    ButtonBannerCancel = new wxButton(PanelCanvasBanner, wxID_ANY, _("Cancel (Esc)"), wxDefaultPosition, wxSize(90, 24));

    bannerSizer->Add(BannerTitle, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, 8);
    bannerSizer->Add(BannerInstruction, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
    bannerSizer->Add(labelBannerX, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    bannerSizer->Add(TextCtrlZeroX, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    bannerSizer->Add(labelBannerY, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    bannerSizer->Add(TextCtrlZeroY, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    bannerSizer->Add(labelBannerMm, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
    bannerSizer->Add(ButtonBannerApply, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
    bannerSizer->Add(ButtonBannerCancel, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);

    PanelCanvasBanner->SetSizer(bannerSizer);
    PanelCanvasBanner->Show(false);

    SplitterDraw3D = new wxSplitterWindow(PanelDrawAnd3D, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE | wxSP_3D);
    SplitterDraw3D->SetMinimumPaneSize(50);
    SplitterDraw3D->SetSashGravity(0.65);

    draw3dSizer->Add(PanelCanvasBanner, 0, wxEXPAND);
    draw3dSizer->Add(SplitterDraw3D, 1, wxEXPAND);
    PanelDrawAnd3D->SetSizer(draw3dSizer);

    // Banner Event Bindings
    auto onApplyZeroInput = [this]() {
        double x = 0.0, y = 0.0;
        if (TextCtrlZeroX && TextCtrlZeroX->GetValue().ToDouble(&x) &&
            TextCtrlZeroY && TextCtrlZeroY->GetValue().ToDouble(&y)) {
            ApplyMachiningZero(x, y);
            ExitCanvasMode();
        } else {
            wxMessageBox(_("Please enter valid numerical X and Y coordinates."), _("Invalid Coordinates"), wxOK | wxICON_WARNING, this);
        }
    };

    ButtonBannerApply->Bind(wxEVT_BUTTON, [onApplyZeroInput](wxCommandEvent&) {
        onApplyZeroInput();
    });
    TextCtrlZeroX->Bind(wxEVT_TEXT_ENTER, [onApplyZeroInput](wxCommandEvent&) {
        onApplyZeroInput();
    });
    TextCtrlZeroY->Bind(wxEVT_TEXT_ENTER, [onApplyZeroInput](wxCommandEvent&) {
        onApplyZeroInput();
    });
    ButtonBannerCancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        ExitCanvasMode();
    });

    // Re-parent Panels & Groupboxes
    PanelDrawing->Reparent(SplitterDraw3D);
    Panel3D->Reparent(SplitterDraw3D);

    NotebookRight = new wxNotebook(PanelRight, wxID_ANY, wxDefaultPosition, wxDefaultSize, 0);
    TabPartDef = new wxPanel(NotebookRight, wxID_ANY);
    TabMachining = new wxPanel(NotebookRight, wxID_ANY);
    TabUtilities = new wxPanel(NotebookRight, wxID_ANY);

    NotebookRight->AddPage(TabPartDef, _("Part Definition"), true);
    NotebookRight->AddPage(TabMachining, _("Machining"), false);
    NotebookRight->AddPage(TabUtilities, _("Utilities"), false);

    // Utilities Tab Controls
    StaticBoxWcsZero = new wxStaticBox(TabUtilities, wxID_ANY, _("Workpiece Zero (WCS)"));
    StaticTextZeroDesc = new wxStaticText(TabUtilities, wxID_ANY, _("Sets the workpiece coordinate origin (X0, Y0) for machining and G-code export."));
    StaticTextCurrentZero = new wxStaticText(TabUtilities, wxID_ANY, _("Current Zero:\nX = 0.000 mm\nY = 0.000 mm"));
    wxFont zeroFont = StaticTextCurrentZero->GetFont();
    zeroFont.SetWeight(wxFONTWEIGHT_BOLD);
    StaticTextCurrentZero->SetFont(zeroFont);

    ButtonSetZero = new wxButton(TabUtilities, wxID_ANY, _("Set Zero..."));
    ButtonResetZero = new wxButton(TabUtilities, wxID_ANY, _("Reset to CAD (0, 0)"));

    ButtonSetZero->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        EnterCanvasMode(CanvasInteractionMode::SET_ZERO);
    });
    ButtonResetZero->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        ApplyMachiningZero(0.0, 0.0);
    });

    TabUtilities->Bind(wxEVT_SIZE, [this](wxSizeEvent& ev) {
        ev.Skip();
        LayoutUtilitiesTab();
    });

    StaticBoxLayers->Reparent(TabPartDef);
    CheckListBoxLayers->Reparent(TabPartDef);

    StaticBoxParts->SetLabel(_("Parts (Definition)"));
    StaticBoxParts->Reparent(TabPartDef);
    TreeCtrlParts->Reparent(TabPartDef);
    StaticTextDepth->Reparent(TabPartDef);
    TextCtrlDepth->Reparent(TabPartDef);
    TextCtrlDepth->Bind(wxEVT_TEXT_ENTER, &BendiCAMFrame::OnTextCtrlDepthChange, this);
    TextCtrlDepth->Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& ev) {
        wxCommandEvent dummy;
        OnTextCtrlDepthChange(dummy);
        ev.Skip();
    });
    ButtonCreatePart->Reparent(TabPartDef);
    ButtonAddToPart->Reparent(TabPartDef);

    ButtonMoveShape = new wxButton(TabPartDef, wxID_ANY, _("Move shape..."));
    ButtonDeletePartOrShape = new wxButton(TabPartDef, wxID_ANY, _("Delete"));
    ButtonMoveShape->Bind(wxEVT_BUTTON, &BendiCAMFrame::OnButtonMoveShapeClick, this);
    ButtonDeletePartOrShape->Bind(wxEVT_BUTTON, &BendiCAMFrame::OnButtonDeletePartOrShapeClick, this);

    TreeCtrlParts->Bind(wxEVT_TREE_ITEM_RIGHT_CLICK, &BendiCAMFrame::OnTreeCtrlPartsItemRightClick, this);
    TreeCtrlParts->Bind(wxEVT_TREE_KEY_DOWN, [this](wxTreeEvent& ev) {
        if (ev.GetKeyEvent().GetKeyCode() == WXK_DELETE || ev.GetKeyEvent().GetKeyCode() == WXK_NUMPAD_DELETE) {
            wxCommandEvent dummy;
            OnButtonDeletePartOrShapeClick(dummy);
        } else {
            ev.Skip();
        }
    });
    TreeCtrlParts->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& ev) {
        if (ev.GetKeyCode() == WXK_DELETE || ev.GetKeyCode() == WXK_NUMPAD_DELETE) {
            wxCommandEvent dummy;
            OnButtonDeletePartOrShapeClick(dummy);
        } else {
            ev.Skip();
        }
    });

    CheckBoxClosePolylines->Reparent(TabPartDef);
    StaticTextConnTol->Reparent(TabPartDef);
    TextCtrlConnTolerance->Reparent(TabPartDef);

    StaticBoxPartsMachining = new wxStaticBox(TabMachining, wxID_ANY, _("Parts (Machining)"));
    TreeCtrlPartsMachining = new wxTreeCtrl(TabMachining, wxID_ANY, wxDefaultPosition, wxDefaultSize,
        wxTR_HAS_BUTTONS|wxTR_LINES_AT_ROOT|wxTR_HIDE_ROOT|wxTR_SINGLE);
    TreeCtrlPartsMachining->Bind(wxEVT_COMMAND_TREE_SEL_CHANGED, &BendiCAMFrame::OnTreeCtrlPartsMachiningSelChanged, this);

    StaticBoxMachiningDisplay = new wxStaticBox(TabMachining, wxID_ANY, _("Display Options"));

    auto createMachiningCheckBox = [this](const wxString& label) -> wxCheckBox* {
        wxCheckBox* chk = new wxCheckBox(TabMachining, wxID_ANY, label);
        chk->SetValue(true);
        chk->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) {
            if (PanelDrawing) PanelDrawing->Refresh();
        });
        return chk;
    };

    CheckBoxShowFloorClearing   = createMachiningCheckBox(_("Floor clearing toolpath (infillToolPaths)"));
    CheckBoxShowBossToolpaths   = createMachiningCheckBox(_("Boss toolpath (bossToolpaths)"));
    CheckBoxShowClearedArea     = createMachiningCheckBox(_("Cleared area outline (requiredCoverage)"));
    CheckBoxShowStockToolpath   = createMachiningCheckBox(_("Stock toolpath (material.toolPath)"));
    CheckBoxShowStockOutline    = createMachiningCheckBox(_("Stock outline (material.outline)"));
    CheckBoxShowStockCutZone    = createMachiningCheckBox(_("Stock cut zones (material.cutZone)"));
    CheckBoxShowIslandOutline   = createMachiningCheckBox(_("Island outlines (island.outline)"));
    CheckBoxShowIslandToolpath  = createMachiningCheckBox(_("Island toolpaths (island.toolPath)"));
    CheckBoxShowIslandCutZone   = createMachiningCheckBox(_("Island cut zones (island.cutZone)"));
    CheckBoxShowAllowedEnvelope = createMachiningCheckBox(_("Roaming envelope (allowedEnvelope)"));

    // Stepdown Inspector Controls
    StaticBoxStepdown = new wxStaticBox(TabMachining, wxID_ANY, _("Stepdown Passes"));
    ButtonPrevPass = new wxButton(TabMachining, wxID_ANY, _("<"), wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
    ButtonNextPass = new wxButton(TabMachining, wxID_ANY, _(">"), wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
    SliderStepdownPass = new wxSlider(TabMachining, wxID_ANY, 1, 1, 2, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL);
    StaticTextPassInfo = new wxStaticText(TabMachining, wxID_ANY, _("Pass 1 of 1 (Z: 0.0 mm)"));
    CheckBoxShowAllPasses = new wxCheckBox(TabMachining, wxID_ANY, _("Show all passes (layered)"));
    CheckBoxShowAllPasses->SetValue(false);

    ButtonPrevPass->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_currentPassIndex > 0) {
            m_currentPassIndex--;
            if (SliderStepdownPass) SliderStepdownPass->SetValue(m_currentPassIndex + 1);
            if (PanelDrawing) PanelDrawing->Refresh();
        }
    });

    ButtonNextPass->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_currentPassIndex + 1 < (int)m_activePassToolpaths.size()) {
            m_currentPassIndex++;
            if (SliderStepdownPass) SliderStepdownPass->SetValue(m_currentPassIndex + 1);
            if (PanelDrawing) PanelDrawing->Refresh();
        }
    });

    SliderStepdownPass->Bind(wxEVT_SLIDER, [this](wxCommandEvent&) {
        if (SliderStepdownPass) {
            int val = SliderStepdownPass->GetValue() - 1;
            if (val >= 0 && val < (int)m_activePassToolpaths.size()) {
                m_currentPassIndex = val;
                if (PanelDrawing) PanelDrawing->Refresh();
            }
        }
    });

    CheckBoxShowAllPasses->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) {
        if (PanelDrawing) PanelDrawing->Refresh();
    });

    NotebookRight->Bind(wxEVT_NOTEBOOK_PAGE_CHANGING, [this](wxBookCtrlEvent& event) {
        if (m_canvasMode != CanvasInteractionMode::NORMAL) {
            event.Veto();
            TextCtrlStatus->AppendText(_("Please confirm or cancel (Esc) the current operation before switching tabs.\n"));
        }
    });

    Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& event) {
        if (event.GetKeyCode() == WXK_ESCAPE) {
            if (m_canvasMode != CanvasInteractionMode::NORMAL) {
                ExitCanvasMode();
                return;
            }
        }
        event.Skip();
    });

    NotebookRight->Bind(wxEVT_NOTEBOOK_PAGE_CHANGED, &BendiCAMFrame::OnNotebookPageChanged, this);

    TabPartDef->Bind(wxEVT_SIZE, [this](wxSizeEvent& ev) {
        ev.Skip();
        LayoutPartDefTab();
    });
    TabMachining->Bind(wxEVT_SIZE, [this](wxSizeEvent& ev) {
        ev.Skip();
        LayoutMachiningTab();
    });

    StaticBoxStatus->Reparent(PanelBottom);
    TextCtrlStatus->Reparent(PanelBottom);

    StaticBoxTool->Reparent(PanelRight);
    StaticTextToolDiameter->Reparent(PanelRight);
    TextCtrlToolDiameter->Reparent(PanelRight);
    StaticTextToolRPM->Reparent(PanelRight);
    TextCtrlToolRPM->Reparent(PanelRight);
    StaticTextToolFeedXY->Reparent(PanelRight);
    TextCtrlToolFeedXY->Reparent(PanelRight);
    StaticTextToolFeedZ->Reparent(PanelRight);
    TextCtrlToolFeedZ->Reparent(PanelRight);
    StaticTextToolStepdown->Reparent(PanelRight);
    TextCtrlToolStepdown->Reparent(PanelRight);
    StaticTextToolStepover->Reparent(PanelRight);
    TextCtrlToolStepover->Reparent(PanelRight);
    StaticTextToolRampAngle->Reparent(PanelRight);
    StaticTextToolOvercut->Reparent(PanelRight);
    TextCtrlToolRampAngle->Reparent(PanelRight);
    TextCtrlToolOvercut->Reparent(PanelRight);

    StaticTextToolBossMargin = new wxStaticText(PanelRight, wxID_ANY, _("Boss Margin (%)"));
    TextCtrlToolBossMargin = new wxTextCtrl(PanelRight, wxID_ANY, _T("20"), wxDefaultPosition, wxDefaultSize, wxTE_RIGHT);
    TextCtrlToolBossMargin->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
        if (PanelDrawing) PanelDrawing->Refresh();
        MarkDirty();
    });

    StaticBoxMaterial->Reparent(PanelRight);
    StaticTextMatTopHeight->Reparent(PanelRight);
    TextCtrlMatTopHeight->Reparent(PanelRight);
    StaticTextSafeZ->Reparent(PanelRight);
    TextCtrlSafeZ->Reparent(PanelRight);

    ButtonExportGCode->Reparent(PanelRight);

    SplitterDraw3D->SplitVertically(PanelDrawing, Panel3D);
    SplitterTop->SplitVertically(PanelDrawAnd3D, PanelRight);
    SplitterMain->SplitHorizontally(PanelTop, PanelBottom);

    SplitterMain->SetSashPosition(-115);
    SplitterTop->SetSashPosition(-300);

    UpdateWindowTitle();

    PanelRight->Bind(wxEVT_SIZE, &BendiCAMFrame::OnRightPanelSize, this);
    PanelBottom->Bind(wxEVT_SIZE, &BendiCAMFrame::OnBottomPanelSize, this);
    PanelDrawing->SetBackgroundStyle(wxBG_STYLE_PAINT);
    PanelDrawing->Bind(wxEVT_PAINT, &BendiCAMFrame::OnPanelPaint, this);
    PanelDrawing->Bind(wxEVT_ERASE_BACKGROUND, &BendiCAMFrame::OnPanelEraseBg, this);
    PanelDrawing->Bind(wxEVT_MOUSEWHEEL, &BendiCAMFrame::OnPanelMouseWheel, this);
    PanelDrawing->Bind(wxEVT_MIDDLE_DOWN, &BendiCAMFrame::OnPanelMiddleDown, this);
    PanelDrawing->Bind(wxEVT_MIDDLE_UP, &BendiCAMFrame::OnPanelMiddleUp, this);
    PanelDrawing->Bind(wxEVT_MOTION, &BendiCAMFrame::OnPanelMouseMove, this);
    PanelDrawing->Bind(wxEVT_LEFT_DOWN, &BendiCAMFrame::OnPanelLeftDown, this);

    Panel3D->SetBackgroundStyle(wxBG_STYLE_PAINT);
    Panel3D->Bind(wxEVT_PAINT, &BendiCAMFrame::OnPanel3DPaint, this);
    Panel3D->Bind(wxEVT_ERASE_BACKGROUND, &BendiCAMFrame::OnPanel3DEraseBg, this);
    Panel3D->Bind(wxEVT_LEFT_DOWN, &BendiCAMFrame::OnPanel3DLeftDown, this);
    Panel3D->Bind(wxEVT_LEFT_UP, &BendiCAMFrame::OnPanel3DLeftUp, this);
    Panel3D->Bind(wxEVT_MIDDLE_DOWN, &BendiCAMFrame::OnPanel3DMiddleDown, this);
    Panel3D->Bind(wxEVT_MIDDLE_UP, &BendiCAMFrame::OnPanel3DMiddleUp, this);
    Panel3D->Bind(wxEVT_MOTION, &BendiCAMFrame::OnPanel3DMouseMove, this);
    Panel3D->Bind(wxEVT_MOUSEWHEEL, &BendiCAMFrame::OnPanel3DMouseWheel, this);

    UpdatePartButtonStates();

    Bind(wxEVT_SIZE, &BendiCAMFrame::OnSize, this);
    wxSizeEvent dummyEvt;
    OnSize(dummyEvt);
}

BendiCAMFrame::~BendiCAMFrame()
{
    //(*Destroy(BendiCAMFrame)
    //*)
}

void BendiCAMFrame::OnAbout(wxCommandEvent& event)
{
    wxString msg = wxbuildinfo(long_f);
    wxMessageBox(msg, _("Welcome to..."));
}

void BendiCAMFrame::OnSize(wxSizeEvent& event)
{
    event.Skip();
    Layout();
    if (PanelDrawAnd3D && SplitterDraw3D) {
        int totalW = PanelDrawAnd3D->GetClientSize().GetWidth();
        if (totalW > 100) {
            SplitterDraw3D->SetSashPosition((int)(totalW * 0.65));
        }
    }
}

void BendiCAMFrame::LayoutPartDefTab()
{
    if (!TabPartDef) return;
    int tw = TabPartDef->GetClientSize().GetWidth();
    int th = TabPartDef->GetClientSize().GetHeight();
    if (tw <= 20 || th <= 20) return;

    int layersH = 110;
    if (StaticBoxLayers) {
        StaticBoxLayers->SetSize(4, 4, tw - 8, layersH);
        StaticBoxLayers->Lower();
        if (CheckListBoxLayers) CheckListBoxLayers->SetSize(14, 24, tw - 28, layersH - 28);
    }

    int partsY = layersH + 6;
    int partsH = std::max(185, th - partsY - 4);
    if (StaticBoxParts) {
        StaticBoxParts->SetSize(4, partsY, tw - 8, partsH);
        StaticBoxParts->Lower();

        int boxW = tw - 8;
        int bottomPadding = 6;
        int rowConnTolY = partsY + partsH - bottomPadding - 22;
        if (StaticTextConnTol) StaticTextConnTol->SetSize(14, rowConnTolY + 2, 120, 20);
        if (TextCtrlConnTolerance) TextCtrlConnTolerance->SetSize(136, rowConnTolY, 4 + boxW - 136 - 10, 22);

        int rowCheckY = rowConnTolY - 24;
        if (CheckBoxClosePolylines) CheckBoxClosePolylines->SetSize(14, rowCheckY, boxW - 20, 22);

        int btnW = (boxW - 20 - 8) / 2;
        int rowBtn2Y = rowCheckY - 26;
        if (ButtonMoveShape) ButtonMoveShape->SetSize(14, rowBtn2Y, btnW, 24);
        if (ButtonDeletePartOrShape) ButtonDeletePartOrShape->SetSize(14 + btnW + 8, rowBtn2Y, btnW, 24);

        int rowBtn1Y = rowBtn2Y - 26;
        if (ButtonCreatePart) ButtonCreatePart->SetSize(14, rowBtn1Y, btnW, 24);
        if (ButtonAddToPart) ButtonAddToPart->SetSize(14 + btnW + 8, rowBtn1Y, btnW, 24);

        int rowDepthY = rowBtn1Y - 24;
        if (StaticTextDepth) StaticTextDepth->SetSize(14, rowDepthY + 2, 70, 20);
        if (TextCtrlDepth) TextCtrlDepth->SetSize(86, rowDepthY, 4 + boxW - 86 - 10, 22);

        int treeTopY = partsY + 18;
        int treeH = std::max(20, rowDepthY - 4 - treeTopY);
        if (TreeCtrlParts) TreeCtrlParts->SetSize(14, treeTopY, boxW - 20, treeH);
    }
}

void BendiCAMFrame::LayoutMachiningTab()
{
    if (!TabMachining) return;
    int mw = TabMachining->GetClientSize().GetWidth();
    int mh = TabMachining->GetClientSize().GetHeight();
    if (mw <= 20 || mh <= 20) return;

    int boxW = mw - 8;
    int stepdownH = 88;
    int dispH = 226;
    int minPartsH = 50;

    int availForParts = mh - stepdownH - dispH - 18;
    int partsH = std::max(minPartsH, availForParts);

    int partsY = 4;
    int stepdownY = partsY + partsH + 6;
    int dispY = stepdownY + stepdownH + 6;

    if (StaticBoxPartsMachining) {
        StaticBoxPartsMachining->SetSize(4, partsY, boxW, partsH);
        StaticBoxPartsMachining->Lower();
    }
    if (TreeCtrlPartsMachining) {
        TreeCtrlPartsMachining->SetSize(14, partsY + 18, boxW - 20, std::max(20, partsH - 26));
    }

    if (StaticBoxStepdown) {
        StaticBoxStepdown->SetSize(4, stepdownY, boxW, stepdownH);
        StaticBoxStepdown->Lower();

        // Row 1: Slider and Prev/Next buttons
        int btnW = 24;
        int btnH = 22;
        int row1Y = stepdownY + 18;
        if (ButtonPrevPass) ButtonPrevPass->SetSize(14, row1Y, btnW, btnH);
        int sliderX = 14 + btnW + 4;
        int sliderW = std::max(20, boxW - 20 - 2 * (btnW + 4));
        if (SliderStepdownPass) SliderStepdownPass->SetSize(sliderX, row1Y, sliderW, btnH);
        if (ButtonNextPass) ButtonNextPass->SetSize(sliderX + sliderW + 4, row1Y, btnW, btnH);

        // Row 2: Text info
        int row2Y = row1Y + 24;
        if (StaticTextPassInfo) StaticTextPassInfo->SetSize(14, row2Y, boxW - 20, 18);

        // Row 3: Checkbox Show all passes
        int row3Y = row2Y + 20;
        if (CheckBoxShowAllPasses) CheckBoxShowAllPasses->SetSize(14, row3Y, boxW - 20, 18);
    }

    if (StaticBoxMachiningDisplay) {
        int dispRemainH = std::max(60, mh - dispY - 4);
        StaticBoxMachiningDisplay->SetSize(4, dispY, boxW, dispRemainH);
        StaticBoxMachiningDisplay->Lower();

        wxCheckBox* checkBoxes[] = {
            CheckBoxShowFloorClearing,
            CheckBoxShowBossToolpaths,
            CheckBoxShowClearedArea,
            CheckBoxShowStockToolpath,
            CheckBoxShowStockOutline,
            CheckBoxShowStockCutZone,
            CheckBoxShowIslandOutline,
            CheckBoxShowIslandToolpath,
            CheckBoxShowIslandCutZone,
            CheckBoxShowAllowedEnvelope
        };

        int curY = dispY + 18;
        for (wxCheckBox* chk : checkBoxes) {
            if (chk) {
                chk->SetSize(14, curY, boxW - 20, 20);
                curY += 20;
            }
        }
    }
}

void BendiCAMFrame::LayoutUtilitiesTab()
{
    if (!TabUtilities) return;
    int uw = TabUtilities->GetClientSize().GetWidth();
    int uh = TabUtilities->GetClientSize().GetHeight();
    if (uw <= 20 || uh <= 20) return;

    int boxW = uw - 8;
    int boxY = 4;
    int boxH = 175;

    if (StaticBoxWcsZero) {
        StaticBoxWcsZero->SetSize(4, boxY, boxW, boxH);
        StaticBoxWcsZero->Lower();

        int innerX = 14;
        int innerW = boxW - 20;

        if (StaticTextZeroDesc) {
            StaticTextZeroDesc->SetSize(innerX, boxY + 22, innerW, 32);
            StaticTextZeroDesc->Wrap(innerW);
        }

        if (StaticTextCurrentZero) {
            StaticTextCurrentZero->SetSize(innerX, boxY + 58, innerW, 36);
        }

        int btnH = 26;
        if (ButtonSetZero) {
            ButtonSetZero->SetSize(innerX, boxY + 102, innerW, btnH);
        }

        if (ButtonResetZero) {
            ButtonResetZero->SetSize(innerX, boxY + 134, innerW, btnH);
        }
    }
}

void BendiCAMFrame::UpdateZeroDisplay()
{
    if (StaticTextCurrentZero) {
        StaticTextCurrentZero->SetLabel(wxString::Format(
            _("Current Zero:\nX = %.3f mm\nY = %.3f mm"),
            m_machiningZero.x, m_machiningZero.y));
    }
}

void BendiCAMFrame::ApplyMachiningZero(double x, double y)
{
    m_machiningZero = DxfPoint(x, y);
    UpdateZeroDisplay();
    TextCtrlStatus->AppendText(wxString::Format(
        _("Machining zero set to CAD coordinates: X = %.3f mm, Y = %.3f mm\n"),
        m_machiningZero.x, m_machiningZero.y));
    MarkDirty();
    if (PanelDrawing) PanelDrawing->Refresh();
    if (Panel3D) Panel3D->Refresh();
}

void BendiCAMFrame::EnterCanvasMode(CanvasInteractionMode mode)
{
    if (mode == CanvasInteractionMode::SET_ZERO) {
        m_canvasMode = CanvasInteractionMode::SET_ZERO;
        m_candidateZero = m_machiningZero;
        m_isCandidateSnapped = false;

        if (TextCtrlZeroX) TextCtrlZeroX->ChangeValue(wxString::Format(wxT("%.3f"), m_machiningZero.x));
        if (TextCtrlZeroY) TextCtrlZeroY->ChangeValue(wxString::Format(wxT("%.3f"), m_machiningZero.y));

        if (PanelCanvasBanner) {
            PanelCanvasBanner->Show(true);
            if (PanelDrawAnd3D) PanelDrawAnd3D->Layout();
        }
        if (PanelDrawing) {
            PanelDrawing->SetCursor(wxCURSOR_CROSS);
            PanelDrawing->SetFocus();
            PanelDrawing->Refresh();
        }
        TextCtrlStatus->AppendText(_("Entered 'Set Zero' mode. Click a drawing vertex (snaps), click freely, or enter coordinates.\n"));
    }
}

void BendiCAMFrame::ExitCanvasMode()
{
    m_canvasMode = CanvasInteractionMode::NORMAL;
    if (PanelCanvasBanner) {
        PanelCanvasBanner->Show(false);
        if (PanelDrawAnd3D) PanelDrawAnd3D->Layout();
    }
    if (PanelDrawing) {
        PanelDrawing->SetCursor(wxCURSOR_ARROW);
        PanelDrawing->Refresh();
    }
    TextCtrlStatus->AppendText(_("Exited interactive mode.\n"));
}

bool BendiCAMFrame::GetDrawingTransform(double& scale, double& offsetX, double& offsetY) const
{
    if (!m_dxfModel.bbox.valid || m_dxfModel.entities.empty() || !PanelDrawing)
        return false;

    wxSize size = PanelDrawing->GetClientSize();
    int pw = size.GetWidth();
    int ph = size.GetHeight();
    if (pw <= 0 || ph <= 0) return false;

    double margin = 20.0;
    double availW = pw - 2.0 * margin;
    double availH = ph - 2.0 * margin;
    if (availW <= 0 || availH <= 0) return false;

    double bboxW = m_dxfModel.bbox.maxX - m_dxfModel.bbox.minX;
    double bboxH = m_dxfModel.bbox.maxY - m_dxfModel.bbox.minY;
    if (bboxW <= 0.000001) bboxW = 1.0;
    if (bboxH <= 0.000001) bboxH = 1.0;

    double baseScale = std::min(availW / bboxW, availH / bboxH);
    scale = baseScale * m_zoom;

    double drawnW = bboxW * scale;
    double drawnH = bboxH * scale;

    offsetX = margin + (availW - drawnW) / 2.0 + m_panX;
    offsetY = margin + (availH - drawnH) / 2.0 + m_panY;
    return true;
}

wxPoint BendiCAMFrame::DxfToScreen(double x, double y) const
{
    double scale = 1.0, offsetX = 0.0, offsetY = 0.0;
    if (!GetDrawingTransform(scale, offsetX, offsetY)) return wxPoint(0, 0);
    int px = (int)(offsetX + (x - m_dxfModel.bbox.minX) * scale);
    int py = (int)(offsetY + (m_dxfModel.bbox.maxY - y) * scale);
    return wxPoint(px, py);
}

DxfPoint BendiCAMFrame::ScreenToDxf(int px, int py) const
{
    double scale = 1.0, offsetX = 0.0, offsetY = 0.0;
    if (!GetDrawingTransform(scale, offsetX, offsetY)) return DxfPoint(0, 0);
    double x = m_dxfModel.bbox.minX + (px - offsetX) / scale;
    double y = m_dxfModel.bbox.maxY - (py - offsetY) / scale;
    return DxfPoint(x, y);
}

std::vector<DxfPoint> BendiCAMFrame::GetAllModelVertices() const
{
    std::vector<DxfPoint> vertices;
    if (m_dxfModel.entities.empty()) return vertices;

    for (const auto& entity : m_dxfModel.entities) {
        const DxfLayer* layer = m_dxfModel.findLayer(entity.layerName);
        if (layer && !layer->visible) continue;

        if (entity.type == DxfEntityType::LINE) {
            for (const auto& pt : entity.points) {
                vertices.push_back(pt);
            }
        } else if (entity.type == DxfEntityType::POLYLINE) {
            for (const auto& v : entity.polylineVertices) {
                vertices.push_back(DxfPoint(v.x, v.y));
            }
        } else if (entity.type == DxfEntityType::CIRCLE) {
            vertices.push_back(entity.center);
            vertices.push_back(DxfPoint(entity.center.x + entity.radius, entity.center.y));
            vertices.push_back(DxfPoint(entity.center.x - entity.radius, entity.center.y));
            vertices.push_back(DxfPoint(entity.center.x, entity.center.y + entity.radius));
            vertices.push_back(DxfPoint(entity.center.x, entity.center.y - entity.radius));
        } else if (entity.type == DxfEntityType::ARC) {
            vertices.push_back(entity.center);
            double sa = entity.startAngle * M_PI / 180.0;
            double ea = entity.endAngle * M_PI / 180.0;
            vertices.push_back(DxfPoint(entity.center.x + entity.radius * std::cos(sa),
                                        entity.center.y + entity.radius * std::sin(sa)));
            vertices.push_back(DxfPoint(entity.center.x + entity.radius * std::cos(ea),
                                        entity.center.y + entity.radius * std::sin(ea)));
        } else if (entity.type == DxfEntityType::ELLIPSE) {
            vertices.push_back(entity.center);
        }
    }

    std::vector<DxfPoint> uniqueVertices;
    for (const auto& v : vertices) {
        bool dup = false;
        for (const auto& u : uniqueVertices) {
            if (std::hypot(u.x - v.x, u.y - v.y) < 1e-3) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            uniqueVertices.push_back(v);
        }
    }
    return uniqueVertices;
}

void BendiCAMFrame::OnRightPanelSize(wxSizeEvent& event)
{
    event.Skip();
    if (!PanelRight) return;
    int rw = PanelRight->GetClientSize().GetWidth();
    int rh = PanelRight->GetClientSize().GetHeight();
    if (rw <= 20 || rh <= 20) return;

    int neededBelow = 279;
    int notebookY = 4;
    int notebookH = 305;
    if (rh - neededBelow - notebookY > 305) {
        notebookH = rh - neededBelow - notebookY;
    }

    if (NotebookRight) {
        NotebookRight->SetSize(4, notebookY, rw - 8, notebookH);
    }

    LayoutPartDefTab();
    LayoutMachiningTab();
    LayoutUtilitiesTab();

    int toolY = notebookY + notebookH + 6;
    int toolH = 181;
    if (StaticBoxTool) {
        StaticBoxTool->SetSize(4, toolY, rw - 8, toolH);
        StaticBoxTool->Lower();

        int boxW = rw - 8;
        int midX = 4 + boxW / 2;
        int leftLabelW = 112;
        int rightLabelW = 112;

        // Row 1: Diameter (mm) | RPM (min^-1)
        int r1Y = toolY + 18;
        if (StaticTextToolDiameter) StaticTextToolDiameter->SetSize(14, r1Y + 2, leftLabelW, 20);
        if (TextCtrlToolDiameter) TextCtrlToolDiameter->SetSize(14 + leftLabelW, r1Y, std::max(10, midX - (14 + leftLabelW) - 4), 22);

        if (StaticTextToolRPM) StaticTextToolRPM->SetSize(midX + 4, r1Y + 2, rightLabelW, 20);
        if (TextCtrlToolRPM) TextCtrlToolRPM->SetSize(midX + 4 + rightLabelW, r1Y, std::max(10, (4 + boxW - 8) - (midX + 4 + rightLabelW)), 22);

        // Row 2: Feed XY (mm/min) | Feed Z (mm/min)
        int r2Y = toolY + 44;
        if (StaticTextToolFeedXY) StaticTextToolFeedXY->SetSize(14, r2Y + 2, leftLabelW, 20);
        if (TextCtrlToolFeedXY) TextCtrlToolFeedXY->SetSize(14 + leftLabelW, r2Y, std::max(10, midX - (14 + leftLabelW) - 4), 22);

        if (StaticTextToolFeedZ) StaticTextToolFeedZ->SetSize(midX + 4, r2Y + 2, rightLabelW, 20);
        if (TextCtrlToolFeedZ) TextCtrlToolFeedZ->SetSize(midX + 4 + rightLabelW, r2Y, std::max(10, (4 + boxW - 8) - (midX + 4 + rightLabelW)), 22);

        // Row 3: Stepdown (mm) | Stepover (%)
        int r3Y = toolY + 70;
        if (StaticTextToolStepdown) StaticTextToolStepdown->SetSize(14, r3Y + 2, leftLabelW, 20);
        if (TextCtrlToolStepdown) TextCtrlToolStepdown->SetSize(14 + leftLabelW, r3Y, std::max(10, midX - (14 + leftLabelW) - 4), 22);

        if (StaticTextToolStepover) StaticTextToolStepover->SetSize(midX + 4, r3Y + 2, rightLabelW, 20);
        if (TextCtrlToolStepover) TextCtrlToolStepover->SetSize(midX + 4 + rightLabelW, r3Y, std::max(10, (4 + boxW - 8) - (midX + 4 + rightLabelW)), 22);

        // Row 4: Ramp Angle | Overcut (%)
        int r4Y = toolY + 96;
        if (StaticTextToolRampAngle) StaticTextToolRampAngle->SetSize(14, r4Y + 2, leftLabelW, 20);
        if (TextCtrlToolRampAngle) TextCtrlToolRampAngle->SetSize(14 + leftLabelW, r4Y, std::max(10, midX - (14 + leftLabelW) - 4), 22);

        if (StaticTextToolOvercut) StaticTextToolOvercut->SetSize(midX + 4, r4Y + 2, rightLabelW, 20);
        if (TextCtrlToolOvercut) TextCtrlToolOvercut->SetSize(midX + 4 + rightLabelW, r4Y, std::max(10, (4 + boxW - 8) - (midX + 4 + rightLabelW)), 22);

        // Row 5: Boss Margin (%)
        int r5Y = toolY + 122;
        if (StaticTextToolBossMargin) StaticTextToolBossMargin->SetSize(14, r5Y + 2, leftLabelW, 20);
        if (TextCtrlToolBossMargin) TextCtrlToolBossMargin->SetSize(14 + leftLabelW, r5Y, std::max(10, midX - (14 + leftLabelW) - 4), 22);
    }

    int matY = toolY + toolH + 6;
    int matH = 50;
    if (StaticBoxMaterial) {
        StaticBoxMaterial->SetSize(4, matY, rw - 8, matH);
        StaticBoxMaterial->Lower();

        int boxW = rw - 8;
        int midX = 4 + boxW / 2;
        int leftLabelW = 112;
        int rightLabelW = 112;
        int r1Y = matY + 18;

        if (StaticTextMatTopHeight) StaticTextMatTopHeight->SetSize(14, r1Y + 2, leftLabelW, 20);
        if (TextCtrlMatTopHeight) TextCtrlMatTopHeight->SetSize(14 + leftLabelW, r1Y, std::max(10, midX - (14 + leftLabelW) - 4), 22);

        if (StaticTextSafeZ) StaticTextSafeZ->SetSize(midX + 4, r1Y + 2, rightLabelW, 20);
        if (TextCtrlSafeZ) TextCtrlSafeZ->SetSize(midX + 4 + rightLabelW, r1Y, std::max(10, (4 + boxW - 8) - (midX + 4 + rightLabelW)), 22);
    }

    int btnY = matY + matH + 8;
    if (ButtonExportGCode) {
        ButtonExportGCode->SetSize(4, btnY, rw - 8, 28);
    }
}

void BendiCAMFrame::OnBottomPanelSize(wxSizeEvent& event)
{
    event.Skip();
    if (!PanelBottom) return;
    int bw = PanelBottom->GetClientSize().GetWidth();
    int bh = PanelBottom->GetClientSize().GetHeight();
    if (bw <= 20 || bh <= 20) return;

    if (StaticBoxStatus) {
        StaticBoxStatus->SetSize(4, 4, bw - 8, bh - 8);
        StaticBoxStatus->Lower();
        if (TextCtrlStatus) TextCtrlStatus->SetSize(14, 24, bw - 28, bh - 28);
    }
}

void BendiCAMFrame::getMinMaxDepth(double& minDepth, double& maxDepth) const
{
    minDepth = 1e9;
    maxDepth = -1e9;
    bool found = false;
    for (const auto& part : m_parts) {
        for (const auto& shape : part.shapes) {
            if (shape.depth < minDepth) minDepth = shape.depth;
            if (shape.depth > maxDepth) maxDepth = shape.depth;
            found = true;
        }
    }
    if (!found) {
        minDepth = maxDepth = 0.0;
    }
}

wxColour BendiCAMFrame::getDepthColor(double depth, double minDepth, double maxDepth) const
{
    if (maxDepth <= minDepth) {
        return wxColour(0, 220, 255); // Default Cyan glow
    }
    double t = (depth - minDepth) / (maxDepth - minDepth);
    t = std::max(0.0, std::min(1.0, t));

    unsigned char r, g, b;
    if (t < 0.5) {
        double factor = t / 0.5;
        r = (unsigned char)(0 + factor * 255);
        g = (unsigned char)(220 + factor * 0);
        b = (unsigned char)(255 * (1.0 - factor));
    } else {
        double factor = (t - 0.5) / 0.5;
        r = 255;
        g = (unsigned char)(220 * (1.0 - factor));
        b = 0;
    }
    return wxColour(r, g, b);
}

void BendiCAMFrame::RebuildPartsTree()
{
    static bool s_isRebuilding = false;
    if (s_isRebuilding) return;
    s_isRebuilding = true;

    TreeCtrlParts->DeleteAllItems();
    wxTreeItemId rootId = TreeCtrlParts->AddRoot(_("Parts"));

    for (int pIdx = 0; pIdx < (int)m_parts.size(); ++pIdx) {
        const auto& part = m_parts[pIdx];
        wxTreeItemId partId = TreeCtrlParts->AppendItem(rootId, wxString::FromUTF8(part.name.c_str()), -1, -1, new PartTreeItemData(pIdx, -1));

        for (int sIdx = 0; sIdx < (int)part.shapes.size(); ++sIdx) {
            const auto& shape = part.shapes[sIdx];
            wxString shapeLabel = wxString::Format(_("Shape %d (Depth: %.1f mm)"), sIdx + 1, shape.depth);
            TreeCtrlParts->AppendItem(partId, shapeLabel, -1, -1, new PartTreeItemData(pIdx, sIdx));
        }

        TreeCtrlParts->Expand(partId);
    }

    s_isRebuilding = false;

    RebuildPartsMachiningTree();
}

void BendiCAMFrame::RebuildPartsMachiningTree()
{
    if (!TreeCtrlPartsMachining) return;

    static bool s_isRebuildingMachining = false;
    if (s_isRebuildingMachining) return;
    s_isRebuildingMachining = true;

    TreeCtrlPartsMachining->DeleteAllItems();
    wxTreeItemId rootId = TreeCtrlPartsMachining->AddRoot(_("Parts"));

    for (int pIdx = 0; pIdx < (int)m_parts.size(); ++pIdx) {
        const auto& part = m_parts[pIdx];
        wxTreeItemId partId = TreeCtrlPartsMachining->AppendItem(
            rootId,
            wxString::FromUTF8(part.name.c_str()),
            -1, -1,
            new MachiningTreeItemData(pIdx, -1)
        );

        auto levels = computePartMachiningLevels(m_dxfModel, part);
        for (const auto& lvl : levels) {
            wxString shapeListStr;
            for (size_t i = 0; i < lvl.shapeIndices.size(); ++i) {
                if (i > 0) shapeListStr += _(", ");
                shapeListStr += wxString::Format(_("Shape %d"), lvl.shapeIndices[i] + 1);
            }
            wxString levelLabel = wxString::Format(_("Level %d: %.1f mm [%s]"), lvl.levelIndex, lvl.depth, shapeListStr);
            TreeCtrlPartsMachining->AppendItem(
                partId,
                levelLabel,
                -1, -1,
                new MachiningTreeItemData(pIdx, lvl.levelIndex, lvl.depth, lvl.shapeIndices)
            );
        }

        // Add Outer Cutout Profile Node
        TreeCtrlPartsMachining->AppendItem(
            partId,
            _("Outer Cutout Profile (0.0 mm)"),
            -1, -1,
            new MachiningTreeItemData(pIdx, 9999, 0.0, {})
        );

        TreeCtrlPartsMachining->Expand(partId);
    }

    s_isRebuildingMachining = false;
}

void BendiCAMFrame::OnTreeCtrlPartsMachiningSelChanged(wxTreeEvent& event)
{
    wxTreeItemId item = event.GetItem();
    if (item.IsOk()) {
        MachiningTreeItemData* data = (MachiningTreeItemData*)TreeCtrlPartsMachining->GetItemData(item);
        if (data) {
            m_selectedPartIndex = data->partIndex;
            m_selectedMachiningLevelIndex = data->levelIndex;
            m_isOuterCutoutSelected = (data->levelIndex == 9999);
            m_currentPassIndex = 0;
            if (!data->shapeIndices.empty()) {
                m_selectedShapeInPartIndex = data->shapeIndices[0];
            } else {
                m_selectedShapeInPartIndex = -1;
            }

            if (m_selectedPartIndex >= 0 && m_selectedPartIndex < (int)m_parts.size()) {
                if (m_isOuterCutoutSelected) {
                    TextCtrlDepth->ChangeValue(_("0.0"));
                } else if (m_selectedShapeInPartIndex >= 0 && m_selectedShapeInPartIndex < (int)m_parts[m_selectedPartIndex].shapes.size()) {
                    double d = m_parts[m_selectedPartIndex].shapes[m_selectedShapeInPartIndex].depth;
                    TextCtrlDepth->ChangeValue(wxString::Format(_("%.1f"), d));
                } else if (!m_parts[m_selectedPartIndex].shapes.empty()) {
                    double d = m_parts[m_selectedPartIndex].shapes[0].depth;
                    TextCtrlDepth->ChangeValue(wxString::Format(_("%.1f"), d));
                }
            }
        } else {
            m_selectedPartIndex = -1;
            m_selectedShapeInPartIndex = -1;
            m_selectedMachiningLevelIndex = -1;
            m_isOuterCutoutSelected = false;
        }
    } else {
        m_selectedPartIndex = -1;
        m_selectedShapeInPartIndex = -1;
        m_selectedMachiningLevelIndex = -1;
        m_isOuterCutoutSelected = false;
    }

    UpdatePartButtonStates();
    PanelDrawing->Refresh();
    Panel3D->Refresh();
}

void BendiCAMFrame::SyncPartDefTreeSelection()
{
    if (!TreeCtrlParts) return;
    wxTreeItemId rootId = TreeCtrlParts->GetRootItem();
    if (!rootId.IsOk()) return;

    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size()) {
        TreeCtrlParts->UnselectAll();
        return;
    }

    wxTreeItemIdValue partCookie;
    wxTreeItemId partId = TreeCtrlParts->GetFirstChild(rootId, partCookie);
    while (partId.IsOk()) {
        PartTreeItemData* pData = (PartTreeItemData*)TreeCtrlParts->GetItemData(partId);
        if (pData && pData->partIndex == m_selectedPartIndex) {
            if (m_selectedShapeInPartIndex >= 0) {
                wxTreeItemIdValue shapeCookie;
                wxTreeItemId shapeId = TreeCtrlParts->GetFirstChild(partId, shapeCookie);
                while (shapeId.IsOk()) {
                    PartTreeItemData* sData = (PartTreeItemData*)TreeCtrlParts->GetItemData(shapeId);
                    if (sData && sData->shapeIndex == m_selectedShapeInPartIndex) {
                        TreeCtrlParts->SelectItem(shapeId);
                        return;
                    }
                    shapeId = TreeCtrlParts->GetNextChild(partId, shapeCookie);
                }
            }
            TreeCtrlParts->SelectItem(partId);
            return;
        }
        partId = TreeCtrlParts->GetNextChild(rootId, partCookie);
    }
}

void BendiCAMFrame::SyncMachiningTreeSelection()
{
    if (!TreeCtrlPartsMachining) return;
    wxTreeItemId rootId = TreeCtrlPartsMachining->GetRootItem();
    if (!rootId.IsOk()) return;

    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size()) {
        TreeCtrlPartsMachining->UnselectAll();
        return;
    }

    wxTreeItemIdValue partCookie;
    wxTreeItemId partId = TreeCtrlPartsMachining->GetFirstChild(rootId, partCookie);
    while (partId.IsOk()) {
        MachiningTreeItemData* pData = (MachiningTreeItemData*)TreeCtrlPartsMachining->GetItemData(partId);
        if (pData && pData->partIndex == m_selectedPartIndex) {
            if (m_selectedMachiningLevelIndex >= 1) {
                wxTreeItemIdValue lvlCookie;
                wxTreeItemId lvlId = TreeCtrlPartsMachining->GetFirstChild(partId, lvlCookie);
                while (lvlId.IsOk()) {
                    MachiningTreeItemData* lData = (MachiningTreeItemData*)TreeCtrlPartsMachining->GetItemData(lvlId);
                    if (lData && lData->levelIndex == m_selectedMachiningLevelIndex) {
                        TreeCtrlPartsMachining->SelectItem(lvlId);
                        return;
                    }
                    lvlId = TreeCtrlPartsMachining->GetNextChild(partId, lvlCookie);
                }
            } else if (m_selectedShapeInPartIndex >= 0) {
                wxTreeItemIdValue lvlCookie;
                wxTreeItemId lvlId = TreeCtrlPartsMachining->GetFirstChild(partId, lvlCookie);
                while (lvlId.IsOk()) {
                    MachiningTreeItemData* lData = (MachiningTreeItemData*)TreeCtrlPartsMachining->GetItemData(lvlId);
                    if (lData) {
                        for (int sIdx : lData->shapeIndices) {
                            if (sIdx == m_selectedShapeInPartIndex) {
                                m_selectedMachiningLevelIndex = lData->levelIndex;
                                TreeCtrlPartsMachining->SelectItem(lvlId);
                                return;
                            }
                        }
                    }
                    lvlId = TreeCtrlPartsMachining->GetNextChild(partId, lvlCookie);
                }
            }
            TreeCtrlPartsMachining->SelectItem(partId);
            return;
        }
        partId = TreeCtrlPartsMachining->GetNextChild(rootId, partCookie);
    }
}

void BendiCAMFrame::OnNotebookPageChanged(wxBookCtrlEvent& event)
{
    int selPage = event.GetSelection();
    if (selPage == 0) {
        LayoutPartDefTab();
        SyncPartDefTreeSelection();
    } else if (selPage == 1) {
        LayoutMachiningTab();
        SyncMachiningTreeSelection();
    } else if (selPage == 2) {
        LayoutUtilitiesTab();
    }
    PanelDrawing->Refresh();
    Panel3D->Refresh();
    event.Skip();
}

void BendiCAMFrame::OnTreeCtrlPartsSelChanged(wxTreeEvent& event)
{
    wxTreeItemId item = event.GetItem();
    if (item.IsOk()) {
        PartTreeItemData* data = (PartTreeItemData*)TreeCtrlParts->GetItemData(item);
        if (data) {
            m_selectedPartIndex = data->partIndex;
            m_selectedShapeInPartIndex = data->shapeIndex;
        } else {
            m_selectedPartIndex = -1;
            m_selectedShapeInPartIndex = -1;
        }
    } else {
        m_selectedPartIndex = -1;
        m_selectedShapeInPartIndex = -1;
    }

    UpdatePartButtonStates();
    PanelDrawing->Refresh();
    Panel3D->Refresh();
}

void BendiCAMFrame::OnTextCtrlDepthChange(wxCommandEvent& event)
{
    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size())
        return;

    if (m_selectedShapeInPartIndex < 0 || m_selectedShapeInPartIndex >= (int)m_parts[m_selectedPartIndex].shapes.size())
        return;

    auto& shape = m_parts[m_selectedPartIndex].shapes[m_selectedShapeInPartIndex];
    wxString depthStr = TextCtrlDepth->GetValue();
    if (depthStr == _("-")) return;

    double newDepth = 0.0;
    if (!depthStr.ToDouble(&newDepth) || newDepth <= 0.0) {
        TextCtrlDepth->ChangeValue(wxString::Format(wxT("%.1f"), shape.depth));
        TextCtrlStatus->AppendText(_("Invalid depth. Please enter a positive number.\n"));
        return;
    }

    if (std::abs(shape.depth - newDepth) < 1e-4) {
        return;
    }

    shape.depth = newDepth;

    wxTreeItemId selectedItem = TreeCtrlParts->GetSelection();
    if (selectedItem.IsOk()) {
        wxString shapeLabel = wxString::Format(_("Shape %d (Depth: %.1f mm)"), m_selectedShapeInPartIndex + 1, newDepth);
        TreeCtrlParts->SetItemText(selectedItem, shapeLabel);
    }

    RebuildPartsMachiningTree();
    PanelDrawing->Refresh();
    Panel3D->Refresh();
    MarkDirty();

    TextCtrlStatus->AppendText(wxString::Format(
        _("Updated Shape %d (Part %d) depth to %.1f mm\n"),
        m_selectedShapeInPartIndex + 1, m_parts[m_selectedPartIndex].id, newDepth));
}

void BendiCAMFrame::OnCheckBoxClosePolylinesClick(wxCommandEvent& event)
{
    bool isChecked = CheckBoxClosePolylines->IsChecked();
    TextCtrlStatus->AppendText(wxString::Format(_("Close matching endpoints: %s\n"), isChecked ? _("Enabled") : _("Disabled")));
    MarkDirty();
}

void BendiCAMFrame::UpdatePartButtonStates()
{
    bool hasShape = !m_selectedIndices.empty();
    bool hasPart = (m_selectedPartIndex >= 0 && m_selectedPartIndex < (int)m_parts.size());
    bool hasSelectedShape = hasPart && (m_selectedShapeInPartIndex >= 0 && m_selectedShapeInPartIndex < (int)m_parts[m_selectedPartIndex].shapes.size());

    if (ButtonCreatePart) ButtonCreatePart->Enable(hasShape && !hasPart);
    if (ButtonAddToPart) ButtonAddToPart->Enable(hasShape && hasPart);

    if (ButtonMoveShape) ButtonMoveShape->Enable(hasSelectedShape);
    if (ButtonDeletePartOrShape) {
        ButtonDeletePartOrShape->Enable(hasPart || hasSelectedShape);
        if (hasSelectedShape) {
            ButtonDeletePartOrShape->SetLabel(_("Delete Shape"));
        } else if (hasPart) {
            ButtonDeletePartOrShape->SetLabel(_("Delete Part"));
        } else {
            ButtonDeletePartOrShape->SetLabel(_("Delete"));
        }
    }

    if (TextCtrlDepth) {
        if (hasSelectedShape) {
            TextCtrlDepth->Enable(true);
            double d = m_parts[m_selectedPartIndex].shapes[m_selectedShapeInPartIndex].depth;
            TextCtrlDepth->ChangeValue(wxString::Format(wxT("%.1f"), d));
        } else if (hasShape) {
            TextCtrlDepth->Enable(true);
            if (TextCtrlDepth->GetValue().empty() || TextCtrlDepth->GetValue() == _("-")) {
                TextCtrlDepth->ChangeValue(wxT("5.0"));
            }
        } else {
            TextCtrlDepth->ChangeValue(_("-"));
            TextCtrlDepth->Enable(false);
        }
    }
}

void BendiCAMFrame::OnButtonCreatePartClick(wxCommandEvent& event)
{
    if (m_selectedIndices.empty())
        return;

    double depthVal = 5.0;
    wxString depthStr = TextCtrlDepth->GetValue();
    depthStr.ToDouble(&depthVal);

    CamPart part;
    part.id = m_nextPartId++;

    CamShape shape;
    shape.shapeId = 1;
    shape.depth = depthVal;
    shape.entityIndices = m_selectedIndices;

    part.shapes.push_back(shape);
    part.name = wxString::Format(_("Part %d (%zu shape(s))"), part.id, part.shapes.size()).ToStdString();

    m_parts.push_back(part);

    m_selectedIndices.clear();
    RebuildPartsTree();

    m_selectedPartIndex = (int)m_parts.size() - 1;
    m_selectedShapeInPartIndex = -1;
    UpdatePartButtonStates();

    TextCtrlStatus->AppendText(wxString::Format(_("Created Part %d (Depth %.1f mm) with %zu element(s)\n"),
                                               part.id, depthVal, shape.entityIndices.size()));
    PanelDrawing->Refresh();
    Panel3D->Refresh();
    MarkDirty();
}

void BendiCAMFrame::OnButtonAddToPartClick(wxCommandEvent& event)
{
    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size() || m_selectedIndices.empty())
        return;

    double depthVal = 5.0;
    wxString depthStr = TextCtrlDepth->GetValue();
    depthStr.ToDouble(&depthVal);

    CamPart& part = m_parts[m_selectedPartIndex];

    CamShape shape;
    shape.shapeId = (int)part.shapes.size() + 1;
    shape.depth = depthVal;
    shape.entityIndices = m_selectedIndices;

    part.shapes.push_back(shape);
    part.name = wxString::Format(_("Part %d (%zu shape(s))"), part.id, part.shapes.size()).ToStdString();

    m_selectedIndices.clear();
    RebuildPartsTree();

    UpdatePartButtonStates();

    TextCtrlStatus->AppendText(wxString::Format(_("Added Shape %d (Depth %.1f mm, %zu element(s)) to Part %d\n"),
                                               shape.shapeId, depthVal, shape.entityIndices.size(), part.id));
    PanelDrawing->Refresh();
    Panel3D->Refresh();
    MarkDirty();
}

void BendiCAMFrame::OnButtonMoveShapeClick(wxCommandEvent& event)
{
    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size())
        return;

    if (m_selectedShapeInPartIndex < 0 ||
        m_selectedShapeInPartIndex >= (int)m_parts[m_selectedPartIndex].shapes.size())
        return;

    wxArrayString choices;
    std::vector<int> targetPartIndices;

    choices.Add(_("[+ Create New Part]"));
    targetPartIndices.push_back(-1);

    for (int i = 0; i < (int)m_parts.size(); ++i) {
        if (i == m_selectedPartIndex) continue;
        choices.Add(wxString::Format(_("Part %d: %s"), m_parts[i].id, wxString::FromUTF8(m_parts[i].name.c_str())));
        targetPartIndices.push_back(i);
    }

    wxSingleChoiceDialog dlg(this,
        wxString::Format(_("Move Shape %d from Part %d to:"),
                         m_selectedShapeInPartIndex + 1, m_parts[m_selectedPartIndex].id),
        _("Move Shape"), choices);

    if (dlg.ShowModal() != wxID_OK) return;

    int sel = dlg.GetSelection();
    if (sel < 0 || sel >= (int)targetPartIndices.size()) return;

    MoveSelectedShape(targetPartIndices[sel]);
}

void BendiCAMFrame::OnButtonDeletePartOrShapeClick(wxCommandEvent& event)
{
    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size())
        return;

    if (m_selectedShapeInPartIndex >= 0 &&
        m_selectedShapeInPartIndex < (int)m_parts[m_selectedPartIndex].shapes.size()) {
        DeleteSelectedShape();
    } else {
        DeleteSelectedPart();
    }
}

void BendiCAMFrame::OnTreeCtrlPartsItemRightClick(wxTreeEvent& event)
{
    wxTreeItemId item = event.GetItem();
    if (!item.IsOk()) return;

    TreeCtrlParts->SelectItem(item);

    PartTreeItemData* data = (PartTreeItemData*)TreeCtrlParts->GetItemData(item);
    if (!data) return;

    m_selectedPartIndex = data->partIndex;
    m_selectedShapeInPartIndex = data->shapeIndex;
    UpdatePartButtonStates();
    PanelDrawing->Refresh();
    Panel3D->Refresh();

    wxMenu menu;
    if (data->shapeIndex >= 0) {
        wxMenuItem* depthItem = menu.Append(wxID_ANY, _("Change Depth..."));
        wxMenuItem* moveItem = menu.Append(wxID_ANY, _("Move Shape to Part..."));
        wxMenuItem* delItem = menu.Append(wxID_ANY, _("Delete Shape\tDel"));
        menu.Bind(wxEVT_MENU, [this](wxCommandEvent&) {
            ChangeSelectedShapeDepth();
        }, depthItem->GetId());
        menu.Bind(wxEVT_MENU, [this](wxCommandEvent&) {
            wxCommandEvent dummy;
            OnButtonMoveShapeClick(dummy);
        }, moveItem->GetId());
        menu.Bind(wxEVT_MENU, [this](wxCommandEvent&) {
            DeleteSelectedShape();
        }, delItem->GetId());
    } else if (data->partIndex >= 0) {
        wxMenuItem* delItem = menu.Append(wxID_ANY, _("Delete Part\tDel"));
        menu.Bind(wxEVT_MENU, [this](wxCommandEvent&) {
            DeleteSelectedPart();
        }, delItem->GetId());
    }

    if (menu.GetMenuItemCount() > 0) {
        PopupMenu(&menu);
    }
}

void BendiCAMFrame::ChangeSelectedShapeDepth()
{
    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size())
        return;

    auto& part = m_parts[m_selectedPartIndex];
    if (m_selectedShapeInPartIndex < 0 || m_selectedShapeInPartIndex >= (int)part.shapes.size())
        return;

    auto& shape = part.shapes[m_selectedShapeInPartIndex];
    wxString currentVal = wxString::Format(wxT("%.1f"), shape.depth);
    wxTextEntryDialog dlg(this,
        wxString::Format(_("Enter new depth for Shape %d (Part %d) in mm:"),
                         m_selectedShapeInPartIndex + 1, part.id),
        _("Change Shape Depth"), currentVal);

    if (dlg.ShowModal() != wxID_OK) return;

    double newDepth = 0.0;
    if (!dlg.GetValue().ToDouble(&newDepth) || newDepth <= 0.0) {
        wxMessageBox(_("Please enter a valid positive depth in mm."), _("Invalid Depth"), wxOK | wxICON_WARNING, this);
        return;
    }

    shape.depth = newDepth;
    TextCtrlDepth->ChangeValue(wxString::Format(wxT("%.1f"), newDepth));

    wxTreeItemId selectedItem = TreeCtrlParts->GetSelection();
    if (selectedItem.IsOk()) {
        wxString shapeLabel = wxString::Format(_("Shape %d (Depth: %.1f mm)"), m_selectedShapeInPartIndex + 1, newDepth);
        TreeCtrlParts->SetItemText(selectedItem, shapeLabel);
    }

    RebuildPartsMachiningTree();
    PanelDrawing->Refresh();
    Panel3D->Refresh();
    MarkDirty();

    TextCtrlStatus->AppendText(wxString::Format(
        _("Updated Shape %d (Part %d) depth to %.1f mm\n"),
        m_selectedShapeInPartIndex + 1, part.id, newDepth));
}

void BendiCAMFrame::DeleteSelectedShape()
{
    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size())
        return;

    auto& part = m_parts[m_selectedPartIndex];
    if (m_selectedShapeInPartIndex < 0 || m_selectedShapeInPartIndex >= (int)part.shapes.size())
        return;

    int shapeNum = m_selectedShapeInPartIndex + 1;
    int partId = part.id;

    if (part.shapes.size() <= 1) {
        wxString msg = wxString::Format(
            _("Shape %d is the only shape in Part %d.\nDeleting it will also delete Part %d. Continue?"),
            shapeNum, partId, partId);
        int res = wxMessageBox(msg, _("Confirm Delete"), wxYES_NO | wxICON_QUESTION, this);
        if (res != wxYES) return;

        m_parts.erase(m_parts.begin() + m_selectedPartIndex);
        m_selectedPartIndex = -1;
        m_selectedShapeInPartIndex = -1;
        TextCtrlStatus->AppendText(wxString::Format(_("Deleted Part %d (empty after deleting Shape %d)\n"), partId, shapeNum));
    } else {
        part.shapes.erase(part.shapes.begin() + m_selectedShapeInPartIndex);
        for (size_t s = 0; s < part.shapes.size(); ++s) {
            part.shapes[s].shapeId = (int)s + 1;
        }
        part.name = wxString::Format(_("Part %d (%zu shape(s))"), part.id, part.shapes.size()).ToStdString();
        m_selectedShapeInPartIndex = -1;
        TextCtrlStatus->AppendText(wxString::Format(_("Deleted Shape %d from Part %d\n"), shapeNum, partId));
    }

    RebuildPartsTree();
    SyncPartDefTreeSelection();
    UpdatePartButtonStates();
    PanelDrawing->Refresh();
    Panel3D->Refresh();
    MarkDirty();
}

void BendiCAMFrame::DeleteSelectedPart()
{
    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size())
        return;

    const auto& part = m_parts[m_selectedPartIndex];
    int partId = part.id;
    size_t numShapes = part.shapes.size();

    wxString msg = wxString::Format(
        _("Are you sure you want to delete Part %d and all its %zu shape(s)?"),
        partId, numShapes);
    int res = wxMessageBox(msg, _("Confirm Delete"), wxYES_NO | wxICON_QUESTION, this);
    if (res != wxYES) return;

    m_parts.erase(m_parts.begin() + m_selectedPartIndex);
    m_selectedPartIndex = -1;
    m_selectedShapeInPartIndex = -1;

    TextCtrlStatus->AppendText(wxString::Format(_("Deleted Part %d (%zu shape(s))\n"), partId, numShapes));

    RebuildPartsTree();
    SyncPartDefTreeSelection();
    UpdatePartButtonStates();
    PanelDrawing->Refresh();
    Panel3D->Refresh();
    MarkDirty();
}

void BendiCAMFrame::MoveSelectedShape(int targetPartIndex)
{
    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size())
        return;

    CamPart& srcPart = m_parts[m_selectedPartIndex];
    if (m_selectedShapeInPartIndex < 0 || m_selectedShapeInPartIndex >= (int)srcPart.shapes.size())
        return;

    CamShape movingShape = srcPart.shapes[m_selectedShapeInPartIndex];
    int srcPartId = srcPart.id;
    int shapeNum = m_selectedShapeInPartIndex + 1;
    bool srcPartWillBeEmpty = (srcPart.shapes.size() <= 1);

    int newPartIdx = -1;
    int newShapeIdx = -1;

    if (targetPartIndex == -1) {
        // Move to new part
        CamPart newPart;
        newPart.id = m_nextPartId++;
        movingShape.shapeId = 1;
        newPart.shapes.push_back(movingShape);
        newPart.name = wxString::Format(_("Part %d (1 shape(s))"), newPart.id).ToStdString();

        if (srcPartWillBeEmpty) {
            m_parts.erase(m_parts.begin() + m_selectedPartIndex);
            m_parts.push_back(newPart);
            newPartIdx = (int)m_parts.size() - 1;
            newShapeIdx = 0;
            TextCtrlStatus->AppendText(wxString::Format(
                _("Moved Shape %d from Part %d into new Part %d (Part %d removed as empty)\n"),
                shapeNum, srcPartId, newPart.id, srcPartId));
        } else {
            srcPart.shapes.erase(srcPart.shapes.begin() + m_selectedShapeInPartIndex);
            for (size_t s = 0; s < srcPart.shapes.size(); ++s) {
                srcPart.shapes[s].shapeId = (int)s + 1;
            }
            srcPart.name = wxString::Format(_("Part %d (%zu shape(s))"), srcPart.id, srcPart.shapes.size()).ToStdString();
            m_parts.push_back(newPart);
            newPartIdx = (int)m_parts.size() - 1;
            newShapeIdx = 0;
            TextCtrlStatus->AppendText(wxString::Format(
                _("Moved Shape %d from Part %d into new Part %d\n"),
                shapeNum, srcPartId, newPart.id));
        }
    } else {
        int targetPartId = m_parts[targetPartIndex].id;
        movingShape.shapeId = (int)m_parts[targetPartIndex].shapes.size() + 1;
        m_parts[targetPartIndex].shapes.push_back(movingShape);
        m_parts[targetPartIndex].name = wxString::Format(_("Part %d (%zu shape(s))"),
            targetPartId, m_parts[targetPartIndex].shapes.size()).ToStdString();
        newShapeIdx = (int)m_parts[targetPartIndex].shapes.size() - 1;

        if (srcPartWillBeEmpty) {
            int erasedIdx = m_selectedPartIndex;
            m_parts.erase(m_parts.begin() + erasedIdx);
            if (targetPartIndex > erasedIdx) {
                targetPartIndex--;
            }
            newPartIdx = targetPartIndex;
            TextCtrlStatus->AppendText(wxString::Format(
                _("Moved Shape %d from Part %d to Part %d (Part %d removed as empty)\n"),
                shapeNum, srcPartId, targetPartId, srcPartId));
        } else {
            srcPart.shapes.erase(srcPart.shapes.begin() + m_selectedShapeInPartIndex);
            for (size_t s = 0; s < srcPart.shapes.size(); ++s) {
                srcPart.shapes[s].shapeId = (int)s + 1;
            }
            srcPart.name = wxString::Format(_("Part %d (%zu shape(s))"), srcPart.id, srcPart.shapes.size()).ToStdString();
            newPartIdx = targetPartIndex;
            TextCtrlStatus->AppendText(wxString::Format(
                _("Moved Shape %d from Part %d to Part %d\n"),
                shapeNum, srcPartId, targetPartId));
        }
    }

    m_selectedPartIndex = newPartIdx;
    m_selectedShapeInPartIndex = newShapeIdx;

    RebuildPartsTree();
    SyncPartDefTreeSelection();
    UpdatePartButtonStates();
    PanelDrawing->Refresh();
    Panel3D->Refresh();
    MarkDirty();
}

bool BendiCAMFrame::OpenDxf(const wxString& filename)
{
    if (m_dxfModel.loadFromFile(filename.ToStdString())) {
        m_currentDxfPath = filename.ToStdString();
        m_currentProjectPath.clear();
        m_zoom = 1.0;
        m_panX = 0.0;
        m_panY = 0.0;
        m_isDragging = false;
        m_selectedIndices.clear();
        m_parts.clear();
        m_selectedPartIndex = -1;
        m_selectedShapeInPartIndex = -1;
        m_nextPartId = 1;
        m_machiningZero = DxfPoint(0.0, 0.0);
        UpdateZeroDisplay();

        TreeCtrlParts->DeleteAllItems();
        if (TreeCtrlPartsMachining) TreeCtrlPartsMachining->DeleteAllItems();
        UpdatePartButtonStates();

        CheckListBoxLayers->Clear();
        for (const auto& layer : m_dxfModel.layers) {
            int idx = CheckListBoxLayers->Append(wxString::FromUTF8(layer.name.c_str()));
            CheckListBoxLayers->Check(idx, layer.visible);
        }

        wxFileName fn(filename);
        m_loadedFileName = fn.GetFullName();
        MarkClean();

        TextCtrlStatus->AppendText(wxString::Format(_("Loaded CAD Drawing: %s (%zu entities, %zu layers)\n"),
                                                   filename, m_dxfModel.entities.size(), m_dxfModel.layers.size()));
        PanelDrawing->Refresh();
        Panel3D->Refresh();
        return true;
    } else {
        TextCtrlStatus->AppendText(wxString::Format(_("Failed to load CAD drawing: %s\n"), filename));
        return false;
    }
}

void BendiCAMFrame::OnOpen(wxCommandEvent& event)
{
    wxFileDialog openFileDialog(this, _("Open CAD Drawing"), "", "",
                                _("DXF Files (*.dxf)|*.dxf|All Files (*.*)|*.*"),
                                wxFD_OPEN | wxFD_FILE_MUST_EXIST);

    if (openFileDialog.ShowModal() == wxID_CANCEL)
        return;

    OpenDxf(openFileDialog.GetPath());
}

bool BendiCAMFrame::OpenProject(const wxString& projectPath)
{
    std::ifstream in(projectPath.ToStdString());
    if (!in.is_open()) {
        TextCtrlStatus->AppendText(wxString::Format(_("Failed to open project file: %s\n"), projectPath));
        return false;
    }

    std::string jsonText((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    JsonParser parser;
    JsonValue root = parser.parse(jsonText);

    std::string cadPath = root["cadFile"].strVal;
    if (cadPath.empty()) {
        TextCtrlStatus->AppendText(_("Invalid project file: missing cadFile reference.\n"));
        return false;
    }

    wxFileName fn(wxString::FromUTF8(cadPath.c_str()));
    if (!fn.FileExists()) {
        wxFileName projFn(projectPath);
        wxString relPath = projFn.GetPath() + wxFileName::GetPathSeparator() + fn.GetFullName();
        if (wxFileName::FileExists(relPath)) {
            cadPath = relPath.ToStdString();
        } else {
            wxFileDialog dxfDlg(this, wxString::Format(_("Locate CAD drawing (%s)"), fn.GetFullName()),
                                projFn.GetPath(), fn.GetFullName(),
                                _("DXF Files (*.dxf)|*.dxf|All Files (*.*)|*.*"),
                                wxFD_OPEN | wxFD_FILE_MUST_EXIST);
            if (dxfDlg.ShowModal() == wxID_CANCEL) return false;
            cadPath = dxfDlg.GetPath().ToStdString();
        }
    }

    if (!m_dxfModel.loadFromFile(cadPath)) {
        TextCtrlStatus->AppendText(wxString::Format(_("Failed to load CAD drawing: %s\n"), cadPath));
        return false;
    }

    m_currentDxfPath = cadPath;
    m_zoom = 1.0;
    m_panX = 0.0;
    m_panY = 0.0;
    m_isDragging = false;
    m_selectedIndices.clear();
    m_parts.clear();
    m_selectedPartIndex = -1;
    m_selectedShapeInPartIndex = -1;
    m_nextPartId = 1;

    // Restore Settings
    bool closeMatching = root["settings"]["closeMatchingEndpoints"].type == JsonValue::BOOL ?
                          root["settings"]["closeMatchingEndpoints"].boolVal :
                          root["settings"]["closeCoincidingPolylines"].boolVal;

    double connTol = root["settings"]["matchingTolerance"].type == JsonValue::NUMBER ?
                     root["settings"]["matchingTolerance"].numVal :
                     root["settings"]["connectionTolerance"].numVal;

    CheckBoxClosePolylines->SetValue(closeMatching);
    TextCtrlConnTolerance->SetValue(wxString::Format(wxT("%.3f"), connTol > 0.0 ? connTol : 0.1));

    // Restore Layers
    const auto& layersArr = root["layers"].arrVal;
    for (const auto& lVal : layersArr) {
        std::string name = lVal["name"].strVal;
        bool visible = lVal["visible"].boolVal;
        DxfLayer* layer = m_dxfModel.findLayer(name);
        if (layer) {
            layer->visible = visible;
        }
    }

    CheckListBoxLayers->Clear();
    for (const auto& layer : m_dxfModel.layers) {
        int idx = CheckListBoxLayers->Append(wxString::FromUTF8(layer.name.c_str()));
        CheckListBoxLayers->Check(idx, layer.visible);
    }

    // Restore Parts
    const auto& partsArr = root["parts"].arrVal;
    int maxId = 0;
    for (const auto& pVal : partsArr) {
        CamPart part;
        part.id = (int)pVal["id"].numVal;
        part.name = pVal["name"].strVal;
        maxId = std::max(maxId, part.id);
        const auto& shapesArr = pVal["shapes"].arrVal;
        for (const auto& sVal : shapesArr) {
            CamShape shape;
            shape.shapeId = (int)sVal["shapeId"].numVal;
            shape.depth = sVal["depth"].numVal;
            const auto& indicesArr = sVal["entityIndices"].arrVal;
            for (const auto& idxVal : indicesArr) {
                shape.entityIndices.insert((size_t)idxVal.numVal);
            }
            part.shapes.push_back(shape);
        }
        m_parts.push_back(part);
    }
    m_nextPartId = maxId + 1;

    // Restore Tool Settings
    if (root["tool"].type == JsonValue::OBJECT) {
        const auto& tObj = root["tool"];
        if (tObj["diameter"].type == JsonValue::NUMBER)
            TextCtrlToolDiameter->SetValue(wxString::Format(wxT("%.3g"), tObj["diameter"].numVal));
        if (tObj["rpm"].type == JsonValue::NUMBER)
            TextCtrlToolRPM->SetValue(wxString::Format(wxT("%.0f"), tObj["rpm"].numVal));
        if (tObj["feedXY"].type == JsonValue::NUMBER)
            TextCtrlToolFeedXY->SetValue(wxString::Format(wxT("%.1f"), tObj["feedXY"].numVal));
        if (tObj["feedZ"].type == JsonValue::NUMBER)
            TextCtrlToolFeedZ->SetValue(wxString::Format(wxT("%.1f"), tObj["feedZ"].numVal));
        if (tObj["stepdown"].type == JsonValue::NUMBER)
            TextCtrlToolStepdown->SetValue(wxString::Format(wxT("%.3g"), tObj["stepdown"].numVal));
        if (tObj["stepover"].type == JsonValue::NUMBER)
            TextCtrlToolStepover->SetValue(wxString::Format(wxT("%.1f"), tObj["stepover"].numVal));
        if (tObj["rampAngle"].type == JsonValue::NUMBER)
            TextCtrlToolRampAngle->SetValue(wxString::Format(wxT("%.1f"), tObj["rampAngle"].numVal));
        if (tObj["bossMargin"].type == JsonValue::NUMBER && TextCtrlToolBossMargin)
            TextCtrlToolBossMargin->SetValue(wxString::Format(wxT("%.1f"), tObj["bossMargin"].numVal));
        else if (TextCtrlToolBossMargin)
            TextCtrlToolBossMargin->SetValue(wxT("20"));
    }

    // Restore Material Settings
    if (root["material"].type == JsonValue::OBJECT) {
        const auto& mObj = root["material"];
        if (mObj["topHeight"].type == JsonValue::NUMBER)
            TextCtrlMatTopHeight->SetValue(wxString::Format(wxT("%.3g"), mObj["topHeight"].numVal));
        if (mObj["safeZ"].type == JsonValue::NUMBER)
            TextCtrlSafeZ->SetValue(wxString::Format(wxT("%.3g"), mObj["safeZ"].numVal));
    }

    // Restore Origin
    if (root["origin"].type == JsonValue::OBJECT) {
        const auto& oObj = root["origin"];
        double ox = 0.0, oy = 0.0;
        if (oObj["x"].type == JsonValue::NUMBER) ox = oObj["x"].numVal;
        if (oObj["y"].type == JsonValue::NUMBER) oy = oObj["y"].numVal;
        m_machiningZero = DxfPoint(ox, oy);
    } else {
        m_machiningZero = DxfPoint(0.0, 0.0);
    }
    UpdateZeroDisplay();

    RebuildPartsTree();
    UpdatePartButtonStates();

    wxFileName projFn(projectPath);
    m_loadedFileName = projFn.GetFullName();
    m_currentProjectPath = projectPath.ToStdString();
    MarkClean();

    TextCtrlStatus->AppendText(wxString::Format(_("Loaded BendiCAM Project: %s (%zu part(s))\n"), projectPath, m_parts.size()));
    PanelDrawing->Refresh();
    Panel3D->Refresh();
    return true;
}

void BendiCAMFrame::OnOpenProject(wxCommandEvent& event)
{
    wxFileDialog openFileDialog(this, _("Open BendiCAM Project"), "", "",
                                _("BendiCAM Project (*.bcam)|*.bcam|JSON Files (*.json)|*.json|All Files (*.*)|*.*"),
                                wxFD_OPEN | wxFD_FILE_MUST_EXIST);

    if (openFileDialog.ShowModal() == wxID_CANCEL)
        return;

    OpenProject(openFileDialog.GetPath());
}

void BendiCAMFrame::OnSaveProject(wxCommandEvent& event)
{
    if (m_dxfModel.entities.empty()) {
        wxMessageBox(_("No CAD drawing loaded. Please open a CAD drawing before saving a project."), _("Save BendiCAM Project"), wxOK | wxICON_INFORMATION, this);
        return;
    }

    wxString defaultName = _T("project.bcam");
    if (!m_currentProjectPath.empty()) {
        wxFileName fn(wxString::FromUTF8(m_currentProjectPath.c_str()));
        defaultName = fn.GetFullName();
    } else if (!m_currentDxfPath.empty()) {
        wxFileName fn(wxString::FromUTF8(m_currentDxfPath.c_str()));
        defaultName = fn.GetName() + _T(".bcam");
    }

    wxFileDialog saveFileDialog(this, _("Save BendiCAM Project"), "", defaultName,
                                _("BendiCAM Project (*.bcam)|*.bcam|JSON Files (*.json)|*.json|All Files (*.*)|*.*"),
                                wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

    if (saveFileDialog.ShowModal() == wxID_CANCEL)
        return;

    wxString filename = saveFileDialog.GetPath();
    if (!filename.EndsWith(_T(".bcam")) && !filename.EndsWith(_T(".json"))) {
        filename += _T(".bcam");
    }

    std::ofstream out(filename.ToStdString());
    if (!out.is_open()) {
        TextCtrlStatus->AppendText(wxString::Format(_("Failed to open file for saving: %s\n"), filename));
        return;
    }

    double connTol = 0.1;
    TextCtrlConnTolerance->GetValue().ToDouble(&connTol);

    double diameter = 2.0, rpm = 12000.0, feedXY = 500.0, feedZ = 250.0, stepdown = 1.0, stepover = 70.0, rampAngle = 20.0, bossMargin = 20.0;
    double topHeight = 10.0, safeZ = 10.0;

    TextCtrlToolDiameter->GetValue().ToDouble(&diameter);
    TextCtrlToolRPM->GetValue().ToDouble(&rpm);
    TextCtrlToolFeedXY->GetValue().ToDouble(&feedXY);
    TextCtrlToolFeedZ->GetValue().ToDouble(&feedZ);
    TextCtrlToolStepdown->GetValue().ToDouble(&stepdown);
    TextCtrlToolStepover->GetValue().ToDouble(&stepover);
    TextCtrlToolRampAngle->GetValue().ToDouble(&rampAngle);
    if (TextCtrlToolBossMargin) TextCtrlToolBossMargin->GetValue().ToDouble(&bossMargin);
    TextCtrlMatTopHeight->GetValue().ToDouble(&topHeight);
    TextCtrlSafeZ->GetValue().ToDouble(&safeZ);

    out << "{\n";
    out << "  \"version\": 1,\n";
    out << "  \"cadFile\": \"" << escapeJson(m_currentDxfPath) << "\",\n";
    out << "  \"settings\": {\n";
    out << "    \"closeMatchingEndpoints\": " << (CheckBoxClosePolylines->IsChecked() ? "true" : "false") << ",\n";
    out << "    \"matchingTolerance\": " << connTol << "\n";
    out << "  },\n";
    out << "  \"tool\": {\n";
    out << "    \"diameter\": " << diameter << ",\n";
    out << "    \"rpm\": " << rpm << ",\n";
    out << "    \"feedXY\": " << feedXY << ",\n";
    out << "    \"feedZ\": " << feedZ << ",\n";
    out << "    \"stepdown\": " << stepdown << ",\n";
    out << "    \"stepover\": " << stepover << ",\n";
    out << "    \"rampAngle\": " << rampAngle << ",\n";
    out << "    \"bossMargin\": " << bossMargin << "\n";
    out << "  },\n";
    out << "  \"material\": {\n";
    out << "    \"topHeight\": " << topHeight << ",\n";
    out << "    \"safeZ\": " << safeZ << "\n";
    out << "  },\n";
    out << "  \"origin\": {\n";
    out << "    \"x\": " << m_machiningZero.x << ",\n";
    out << "    \"y\": " << m_machiningZero.y << "\n";
    out << "  },\n";

    out << "  \"layers\": [\n";
    for (size_t i = 0; i < m_dxfModel.layers.size(); ++i) {
        const auto& layer = m_dxfModel.layers[i];
        out << "    {\n";
        out << "      \"name\": \"" << escapeJson(layer.name) << "\",\n";
        out << "      \"visible\": " << (layer.visible ? "true" : "false") << "\n";
        out << "    }" << (i + 1 < m_dxfModel.layers.size() ? "," : "") << "\n";
    }
    out << "  ],\n";

    out << "  \"parts\": [\n";
    for (size_t pIdx = 0; pIdx < m_parts.size(); ++pIdx) {
        const auto& part = m_parts[pIdx];
        out << "    {\n";
        out << "      \"id\": " << part.id << ",\n";
        out << "      \"name\": \"" << escapeJson(part.name) << "\",\n";
        out << "      \"shapes\": [\n";
        for (size_t sIdx = 0; sIdx < part.shapes.size(); ++sIdx) {
            const auto& shape = part.shapes[sIdx];
            out << "        {\n";
            out << "          \"shapeId\": " << shape.shapeId << ",\n";
            out << "          \"depth\": " << shape.depth << ",\n";
            out << "          \"entityIndices\": [";
            size_t count = 0;
            for (size_t idx : shape.entityIndices) {
                out << idx << (count + 1 < shape.entityIndices.size() ? ", " : "");
                count++;
            }
            out << "]\n";
            out << "        }" << (sIdx + 1 < part.shapes.size() ? "," : "") << "\n";
        }
        out << "      ]\n";
        out << "    }" << (pIdx + 1 < m_parts.size() ? "," : "") << "\n";
    }
    out << "  ]\n";
    out << "}\n";

    out.close();
    wxFileName saveFn(filename);
    m_loadedFileName = saveFn.GetFullName();
    m_currentProjectPath = filename.ToStdString();
    MarkClean();
    TextCtrlStatus->AppendText(wxString::Format(_("Saved BendiCAM Project: %s\n"), filename));
}

void BendiCAMFrame::OnCheckListBoxLayersToggled(wxCommandEvent& event)
{
    unsigned int n = CheckListBoxLayers->GetCount();
    for (unsigned int i = 0; i < n; ++i) {
        wxString name = CheckListBoxLayers->GetString(i);
        bool checked = CheckListBoxLayers->IsChecked(i);
        DxfLayer* layer = m_dxfModel.findLayer(name.ToStdString());
        if (layer) {
            layer->visible = checked;
        }
    }
    m_selectedIndices.clear();
    m_dxfModel.calculateBoundingBox();
    PanelDrawing->Refresh();
}

void BendiCAMFrame::OnPanelEraseBg(wxEraseEvent& event)
{
}

void BendiCAMFrame::OnPanel3DEraseBg(wxEraseEvent& event)
{
}

void BendiCAMFrame::OnPanel3DLeftDown(wxMouseEvent& event)
{
    m_isDragging3DRot = true;
    m_lastMousePos3D = event.GetPosition();
    if (!Panel3D->HasCapture()) {
        Panel3D->CaptureMouse();
    }
}

void BendiCAMFrame::OnPanel3DLeftUp(wxMouseEvent& event)
{
    if (m_isDragging3DRot) {
        m_isDragging3DRot = false;
        if (Panel3D->HasCapture()) {
            Panel3D->ReleaseMouse();
        }
    }
}

void BendiCAMFrame::OnPanel3DMiddleDown(wxMouseEvent& event)
{
    m_isDragging3DPan = true;
    m_lastMousePos3D = event.GetPosition();
    if (!Panel3D->HasCapture()) {
        Panel3D->CaptureMouse();
    }
}

void BendiCAMFrame::OnPanel3DMiddleUp(wxMouseEvent& event)
{
    if (m_isDragging3DPan) {
        m_isDragging3DPan = false;
        if (Panel3D->HasCapture()) {
            Panel3D->ReleaseMouse();
        }
    }
}

void BendiCAMFrame::OnPanel3DMouseMove(wxMouseEvent& event)
{
    if (m_isDragging3DRot && event.LeftIsDown()) {
        wxPoint currentPos = event.GetPosition();
        int dx = currentPos.x - m_lastMousePos3D.x;
        int dy = currentPos.y - m_lastMousePos3D.y;

        m_rotY3D += dx * 0.5;
        m_rotX3D += dy * 0.5;

        m_lastMousePos3D = currentPos;
        Panel3D->Refresh();
    } else if (m_isDragging3DPan && event.MiddleIsDown()) {
        wxPoint currentPos = event.GetPosition();
        int dx = currentPos.x - m_lastMousePos3D.x;
        int dy = currentPos.y - m_lastMousePos3D.y;

        m_panX3D += dx;
        m_panY3D += dy;

        m_lastMousePos3D = currentPos;
        Panel3D->Refresh();
    } else {
        if (m_isDragging3DRot && !event.LeftIsDown()) {
            m_isDragging3DRot = false;
            if (Panel3D->HasCapture()) Panel3D->ReleaseMouse();
        }
        if (m_isDragging3DPan && !event.MiddleIsDown()) {
            m_isDragging3DPan = false;
            if (Panel3D->HasCapture()) Panel3D->ReleaseMouse();
        }
    }
}

void BendiCAMFrame::OnPanel3DMouseWheel(wxMouseEvent& event)
{
    int rotation = event.GetWheelRotation();
    if (rotation == 0) return;

    double zoomFactor = (rotation > 0) ? 1.15 : (1.0 / 1.15);
    m_zoom3D *= zoomFactor;
    if (m_zoom3D < 0.05) m_zoom3D = 0.05;
    if (m_zoom3D > 200.0) m_zoom3D = 200.0;

    Panel3D->Refresh();
}

void BendiCAMFrame::OnPanelMiddleDown(wxMouseEvent& event)
{
    m_isDragging = true;
    m_lastMousePos = event.GetPosition();
    if (!PanelDrawing->HasCapture()) {
        PanelDrawing->CaptureMouse();
    }
}

void BendiCAMFrame::OnPanelMiddleUp(wxMouseEvent& event)
{
    if (m_isDragging) {
        m_isDragging = false;
        if (PanelDrawing->HasCapture()) {
            PanelDrawing->ReleaseMouse();
        }
    }
}

void BendiCAMFrame::OnPanelMouseMove(wxMouseEvent& event)
{
    if (m_isDragging && event.MiddleIsDown()) {
        wxPoint currentPos = event.GetPosition();
        int dx = currentPos.x - m_lastMousePos.x;
        int dy = currentPos.y - m_lastMousePos.y;

        m_panX += dx;
        m_panY += dy;

        m_lastMousePos = currentPos;
        PanelDrawing->Refresh();
    } else if (m_isDragging && !event.MiddleIsDown()) {
        m_isDragging = false;
        if (PanelDrawing->HasCapture()) {
            PanelDrawing->ReleaseMouse();
        }
    } else if (m_canvasMode == CanvasInteractionMode::SET_ZERO) {
        wxPoint mousePos = event.GetPosition();
        DxfPoint cadPt = ScreenToDxf(mousePos.x, mousePos.y);

        auto vertices = GetAllModelVertices();
        double bestDistPx = 1e9;
        DxfPoint bestVertex = cadPt;
        bool snapped = false;

        for (const auto& v : vertices) {
            wxPoint screenV = DxfToScreen(v.x, v.y);
            double dx = screenV.x - mousePos.x;
            double dy = screenV.y - mousePos.y;
            double distPx = std::hypot(dx, dy);
            if (distPx <= 12.0 && distPx < bestDistPx) {
                bestDistPx = distPx;
                bestVertex = v;
                snapped = true;
            }
        }

        m_candidateZero = snapped ? bestVertex : cadPt;
        m_isCandidateSnapped = snapped;

        wxWindow* focused = wxWindow::FindFocus();
        if (focused != TextCtrlZeroX && focused != TextCtrlZeroY) {
            if (TextCtrlZeroX) TextCtrlZeroX->ChangeValue(wxString::Format(wxT("%.3f"), m_candidateZero.x));
            if (TextCtrlZeroY) TextCtrlZeroY->ChangeValue(wxString::Format(wxT("%.3f"), m_candidateZero.y));
        }

        PanelDrawing->Refresh();
    }
}

void BendiCAMFrame::OnPanelMouseWheel(wxMouseEvent& event)
{
    if (!m_dxfModel.bbox.valid || m_dxfModel.entities.empty())
        return;

    int rotation = event.GetWheelRotation();
    if (rotation == 0) return;

    wxSize size = PanelDrawing->GetClientSize();
    int pw = size.GetWidth();
    int ph = size.GetHeight();
    if (pw <= 0 || ph <= 0) return;

    double margin = 20.0;
    double availW = pw - 2.0 * margin;
    double availH = ph - 2.0 * margin;
    if (availW <= 0 || availH <= 0) return;

    double bboxW = m_dxfModel.bbox.maxX - m_dxfModel.bbox.minX;
    double bboxH = m_dxfModel.bbox.maxY - m_dxfModel.bbox.minY;
    if (bboxW <= 0.000001) bboxW = 1.0;
    if (bboxH <= 0.000001) bboxH = 1.0;

    double baseScale = std::min(availW / bboxW, availH / bboxH);
    double oldScale = baseScale * m_zoom;

    double zoomFactor = (rotation > 0) ? 1.15 : (1.0 / 1.15);
    double newZoom = m_zoom * zoomFactor;

    if (newZoom < 0.05) newZoom = 0.05;
    if (newZoom > 200.0) newZoom = 200.0;

    double newScale = baseScale * newZoom;

    wxPoint mousePos = event.GetPosition();
    double mx = mousePos.x;
    double my = mousePos.y;

    double baseOffsetX_old = margin + (availW - bboxW * oldScale) / 2.0;
    double baseOffsetY_old = margin + (availH - bboxH * oldScale) / 2.0;
    double totalOffsetX_old = baseOffsetX_old + m_panX;
    double totalOffsetY_old = baseOffsetY_old + m_panY;

    double dxfX = m_dxfModel.bbox.minX + (mx - totalOffsetX_old) / oldScale;
    double dxfY = m_dxfModel.bbox.maxY - (my - totalOffsetY_old) / oldScale;

    m_zoom = newZoom;

    double baseOffsetX_new = margin + (availW - bboxW * newScale) / 2.0;
    double baseOffsetY_new = margin + (availH - bboxH * newScale) / 2.0;

    m_panX = mx - baseOffsetX_new - (dxfX - m_dxfModel.bbox.minX) * newScale;
    m_panY = my - baseOffsetY_new - (m_dxfModel.bbox.maxY - dxfY) * newScale;

    PanelDrawing->Refresh();
}

void BendiCAMFrame::OnPanelLeftDown(wxMouseEvent& event)
{
    if (m_canvasMode == CanvasInteractionMode::SET_ZERO) {
        ApplyMachiningZero(m_candidateZero.x, m_candidateZero.y);
        ExitCanvasMode();
        return;
    }

    if (!m_dxfModel.bbox.valid || m_dxfModel.entities.empty())
        return;

    wxSize size = PanelDrawing->GetClientSize();
    int pw = size.GetWidth();
    int ph = size.GetHeight();
    if (pw <= 0 || ph <= 0) return;

    double margin = 20.0;
    double availW = pw - 2.0 * margin;
    double availH = ph - 2.0 * margin;
    if (availW <= 0 || availH <= 0) return;

    double bboxW = m_dxfModel.bbox.maxX - m_dxfModel.bbox.minX;
    double bboxH = m_dxfModel.bbox.maxY - m_dxfModel.bbox.minY;
    if (bboxW <= 0.000001) bboxW = 1.0;
    if (bboxH <= 0.000001) bboxH = 1.0;

    double baseScale = std::min(availW / bboxW, availH / bboxH);
    double scale = baseScale * m_zoom;

    double drawnW = bboxW * scale;
    double drawnH = bboxH * scale;

    double offsetX = margin + (availW - drawnW) / 2.0 + m_panX;
    double offsetY = margin + (availH - drawnH) / 2.0 + m_panY;

    wxPoint mousePos = event.GetPosition();
    double clickX = m_dxfModel.bbox.minX + (mousePos.x - offsetX) / scale;
    double clickY = m_dxfModel.bbox.maxY - (mousePos.y - offsetY) / scale;

    double tolerancePx = 10.0;
    double toleranceDxf = tolerancePx / scale;

    int clickedEntityIdx = m_dxfModel.hitTest(clickX, clickY, toleranceDxf);
    if (clickedEntityIdx >= 0) {
        bool closeCoinciding = CheckBoxClosePolylines->IsChecked();
        double connTol = 0.1;
        wxString tolStr = TextCtrlConnTolerance->GetValue();
        if (!tolStr.ToDouble(&connTol) || connTol <= 0.0) {
            connTol = 2.0 / scale;
        }
        m_selectedIndices = m_dxfModel.findConnectedEntities((size_t)clickedEntityIdx, connTol, closeCoinciding);
        TextCtrlStatus->AppendText(wxString::Format(_("Selected shape (%zu connected element(s))\n"), m_selectedIndices.size()));
    } else {
        m_selectedIndices.clear();
        m_selectedPartIndex = -1;
        m_selectedShapeInPartIndex = -1;
        TreeCtrlParts->UnselectAll();
        if (TreeCtrlPartsMachining) TreeCtrlPartsMachining->UnselectAll();
        TextCtrlStatus->AppendText(_("Selection cleared\n"));
    }

    UpdatePartButtonStates();
    PanelDrawing->Refresh();
}

std::vector<AnalyticalPath> BendiCAMFrame::getShapeAnalyticalPaths(const CamShape& shape) const
{
    return ::getShapeAnalyticalPaths(m_dxfModel, shape);
}

std::vector<std::vector<DxfPoint>> BendiCAMFrame::getShapeClosedPaths(const CamShape& shape) const
{
    auto analyticalPaths = getShapeAnalyticalPaths(shape);
    std::vector<std::vector<DxfPoint>> closedResult;
    for (const auto& path : analyticalPaths) {
        auto pts = sampleAnalyticalPath(path, 0.5);
        if (!pts.empty()) {
            closedResult.push_back(pts);
        }
    }
    return closedResult;
}

void BendiCAMFrame::OnPanelPaint(wxPaintEvent& event)
{
    wxAutoBufferedPaintDC dc(PanelDrawing);
    dc.SetBackground(*wxWHITE_BRUSH);
    dc.Clear();

    if (!m_dxfModel.bbox.valid || m_dxfModel.entities.empty()) {
        return;
    }

    wxSize size = PanelDrawing->GetClientSize();
    int pw = size.GetWidth();
    int ph = size.GetHeight();
    if (pw <= 0 || ph <= 0) return;

    double margin = 20.0;
    double availW = pw - 2.0 * margin;
    double availH = ph - 2.0 * margin;
    if (availW <= 0 || availH <= 0) return;

    double bboxW = m_dxfModel.bbox.maxX - m_dxfModel.bbox.minX;
    double bboxH = m_dxfModel.bbox.maxY - m_dxfModel.bbox.minY;

    if (bboxW <= 0.000001) bboxW = 1.0;
    if (bboxH <= 0.000001) bboxH = 1.0;

    double baseScale = std::min(availW / bboxW, availH / bboxH);
    double scale = baseScale * m_zoom;

    double drawnW = bboxW * scale;
    double drawnH = bboxH * scale;

    double offsetX = margin + (availW - drawnW) / 2.0 + m_panX;
    double offsetY = margin + (availH - drawnH) / 2.0 + m_panY;

    auto ToScreen = [&](double x, double y) -> wxPoint {
        int px = (int)(offsetX + (x - m_dxfModel.bbox.minX) * scale);
        int py = (int)(offsetY + (m_dxfModel.bbox.maxY - y) * scale);
        return wxPoint(px, py);
    };

    auto drawEntityGeometry = [&](const DxfEntity& entity) {
        if (entity.type == DxfEntityType::LINE && entity.points.size() >= 2) {
            wxPoint p1 = ToScreen(entity.points[0].x, entity.points[0].y);
            wxPoint p2 = ToScreen(entity.points[1].x, entity.points[1].y);
            dc.DrawLine(p1, p2);
        }
        else if (entity.type == DxfEntityType::POLYLINE) {
            if (!entity.polylineVertices.empty()) {
                size_t count = entity.polylineVertices.size();
                size_t numSegs = entity.isClosed ? count : (count - 1);
                for (size_t i = 0; i < numSegs; ++i) {
                    const auto& v1 = entity.polylineVertices[i];
                    const auto& v2 = entity.polylineVertices[(i + 1) % count];
                    double b = v1.bulge;
                    if (std::abs(b) > 1e-6) {
                        double dx = v2.x - v1.x;
                        double dy = v2.y - v1.y;
                        double d = std::hypot(dx, dy);
                        if (d > 1e-6) {
                            double s = (d * (1.0 - b * b)) / (4.0 * b);
                            double mx = (v1.x + v2.x) / 2.0;
                            double my = (v1.y + v2.y) / 2.0;
                            double cx = mx - s * (dy / d);
                            double cy = my + s * (dx / d);

                            wxPoint pStart = ToScreen(v1.x, v1.y);
                            wxPoint pEnd = ToScreen(v2.x, v2.y);
                            wxPoint pCenter = ToScreen(cx, cy);

                            if (pStart != pEnd) {
                                dc.SetBrush(*wxTRANSPARENT_BRUSH);
                                if (b > 0) {
                                    dc.DrawArc(pStart, pEnd, pCenter);
                                } else {
                                    dc.DrawArc(pEnd, pStart, pCenter);
                                }
                            }
                        }
                    } else {
                        wxPoint p1 = ToScreen(v1.x, v1.y);
                        wxPoint p2 = ToScreen(v2.x, v2.y);
                        dc.DrawLine(p1, p2);
                    }
                }
            } else if (entity.points.size() >= 2) {
                std::vector<wxPoint> pts;
                pts.reserve(entity.points.size());
                for (const auto& pt : entity.points) {
                    pts.push_back(ToScreen(pt.x, pt.y));
                }
                dc.DrawLines((int)pts.size(), pts.data());
                if (entity.isClosed && pts.size() > 2) {
                    dc.DrawLine(pts.back(), pts.front());
                }
            }
        }
        else if (entity.type == DxfEntityType::SPLINE && entity.points.size() >= 2) {
            std::vector<wxPoint> pts;
            pts.reserve(entity.points.size());
            for (const auto& pt : entity.points) {
                pts.push_back(ToScreen(pt.x, pt.y));
            }
            dc.DrawSpline((int)pts.size(), pts.data());
        }
        else if (entity.type == DxfEntityType::CIRCLE) {
            wxPoint center = ToScreen(entity.center.x, entity.center.y);
            int r = (int)(entity.radius * scale);
            dc.SetBrush(*wxTRANSPARENT_BRUSH);
            dc.DrawCircle(center, std::max(1, r));
        }
        else if (entity.type == DxfEntityType::ARC) {
            double startRad = entity.startAngle * M_PI / 180.0;
            double endRad = entity.endAngle * M_PI / 180.0;

            double sx = entity.center.x + entity.radius * std::cos(startRad);
            double sy = entity.center.y + entity.radius * std::sin(startRad);
            double ex = entity.center.x + entity.radius * std::cos(endRad);
            double ey = entity.center.y + entity.radius * std::sin(endRad);

            wxPoint pStart = ToScreen(sx, sy);
            wxPoint pEnd = ToScreen(ex, ey);
            wxPoint pCenter = ToScreen(entity.center.x, entity.center.y);

            if (pStart == pEnd) {
                int r = (int)(entity.radius * scale);
                dc.SetBrush(*wxTRANSPARENT_BRUSH);
                dc.DrawCircle(pCenter, std::max(1, r));
            } else {
                dc.SetBrush(*wxTRANSPARENT_BRUSH);
                dc.DrawArc(pStart, pEnd, pCenter);
            }
        }
        else if (entity.type == DxfEntityType::ELLIPSE) {
            wxPoint centerSc = ToScreen(entity.center.x, entity.center.y);
            double aLen = std::hypot(entity.majorAxis.x, entity.majorAxis.y) * scale;
            double bLen = aLen * entity.ratio;
            double angle = std::atan2(entity.majorAxis.y, entity.majorAxis.x);

            std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
            if (gc && aLen > 0.5) {
                gc->SetPen(dc.GetPen());
                gc->SetBrush(*wxTRANSPARENT_BRUSH);
                gc->PushState();
                gc->Translate(centerSc.x, centerSc.y);
                gc->Rotate(-angle);
                wxGraphicsPath gpath = gc->CreatePath();
                bool isFull = (std::abs(entity.endParam - entity.startParam - 2.0 * M_PI) < 1e-3) ||
                              (entity.startParam == 0.0 && entity.endParam >= 2.0 * M_PI - 1e-3);
                if (isFull) {
                    gpath.AddEllipse(-aLen, -bLen, 2.0 * aLen, 2.0 * bLen);
                } else {
                    gpath.AddArc(0, 0, aLen, -entity.startParam, -entity.endParam, false);
                }
                gc->StrokePath(gpath);
                gc->PopState();
            } else {
                int r = (int)(aLen);
                dc.SetBrush(*wxTRANSPARENT_BRUSH);
                dc.DrawCircle(centerSc, std::max(1, r));
            }
        }
        else if (entity.type == DxfEntityType::SOLID && entity.points.size() >= 4) {
            std::vector<wxPoint> pts;
            pts.push_back(ToScreen(entity.points[0].x, entity.points[0].y));
            pts.push_back(ToScreen(entity.points[1].x, entity.points[1].y));
            pts.push_back(ToScreen(entity.points[3].x, entity.points[3].y));
            pts.push_back(ToScreen(entity.points[2].x, entity.points[2].y));
            dc.DrawLines((int)pts.size(), pts.data());
            dc.DrawLine(pts.back(), pts.front());
        }
        else if (entity.type == DxfEntityType::TEXT && !entity.points.empty() && !entity.textString.empty()) {
            wxPoint pt = ToScreen(entity.points[0].x, entity.points[0].y);
            dc.DrawText(wxString::FromUTF8(entity.textString.c_str()), pt);
        }
        else if (entity.type == DxfEntityType::POINT && !entity.points.empty()) {
            wxPoint pt = ToScreen(entity.points[0].x, entity.points[0].y);
            dc.DrawPoint(pt);
        }
    };

    double minDepth = 0.0, maxDepth = 0.0;
    getMinMaxDepth(minDepth, maxDepth);

    // Pass -1: Filled Shapes for All Existing Parts (Lowest depth to highest depth, showing topmost color)
    struct ShapeFillItem {
        double depth;
        wxColour fillCol;
        std::vector<std::vector<wxPoint>> screenPaths;
    };

    std::vector<ShapeFillItem> fillItems;
    for (const auto& part : m_parts) {
        for (const auto& shape : part.shapes) {
            ShapeFillItem item;
            item.depth = shape.depth;
            wxColour depthCol = getDepthColor(shape.depth, minDepth, maxDepth);
            double lightenFactor = 0.45;
            unsigned char r = (unsigned char)(depthCol.Red()   + (255 - depthCol.Red())   * lightenFactor);
            unsigned char g = (unsigned char)(depthCol.Green() + (255 - depthCol.Green()) * lightenFactor);
            unsigned char b = (unsigned char)(depthCol.Blue()  + (255 - depthCol.Blue())  * lightenFactor);
            item.fillCol = wxColour(r, g, b, 255);

            auto paths = getShapeClosedPaths(shape);
            for (const auto& pathPts : paths) {
                if (pathPts.size() >= 3) {
                    std::vector<wxPoint> pts;
                    pts.reserve(pathPts.size());
                    for (const auto& pt : pathPts) {
                        pts.push_back(ToScreen(pt.x, pt.y));
                    }
                    item.screenPaths.push_back(pts);
                }
            }
            if (!item.screenPaths.empty()) {
                fillItems.push_back(item);
            }
        }
    }

    // Sort lowest depth to highest depth so higher (topmost) shapes paint over lower ones
    std::sort(fillItems.begin(), fillItems.end(), [](const ShapeFillItem& a, const ShapeFillItem& b) {
        return a.depth < b.depth;
    });

    // Pass -1 & Pass -0.5: Scoped wxGraphicsContext block (flushes Direct2D rendering before wxAutoBufferedPaintDC blits)
    {
        std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
        if (gc) {
            for (const auto& item : fillItems) {
                gc->SetBrush(gc->CreateBrush(wxBrush(item.fillCol)));
                gc->SetPen(*wxTRANSPARENT_PEN);

                for (const auto& pts : item.screenPaths) {
                    if (pts.size() >= 3) {
                        wxGraphicsPath gpath = gc->CreatePath();
                        gpath.MoveToPoint(pts[0].x, pts[0].y);
                        for (size_t i = 1; i < pts.size(); ++i) {
                            gpath.AddLineToPoint(pts[i].x, pts[i].y);
                        }
                        gpath.CloseSubpath();
                        gc->FillPath(gpath);
                    }
                }
            }

            // Pass -0.5: Milling Area for Selected Shape / Part in Parts List (Removed per user request)
        }
    }

    // Pass 0: Selected Part / Shape Highlighter Pass (glowing depth-gradient shadow pen underneath)
    if (m_selectedPartIndex >= 0 && m_selectedPartIndex < (int)m_parts.size()) {
        const auto& part = m_parts[m_selectedPartIndex];
        dc.SetBrush(*wxTRANSPARENT_BRUSH);

        for (int sIdx = 0; sIdx < (int)part.shapes.size(); ++sIdx) {
            const auto& shape = part.shapes[sIdx];
            wxColour glowCol = getDepthColor(shape.depth, minDepth, maxDepth);

            int penWidth = 5;
            if (m_selectedShapeInPartIndex >= 0) {
                if (sIdx == m_selectedShapeInPartIndex) penWidth = 7;
                else penWidth = 4;
            }

            dc.SetPen(wxPen(glowCol, penWidth, wxPENSTYLE_SOLID));
            for (size_t idx : shape.entityIndices) {
                if (idx < m_dxfModel.entities.size()) {
                    const auto& entity = m_dxfModel.entities[idx];
                    const DxfLayer* layer = m_dxfModel.findLayer(entity.layerName);
                    if (!layer || layer->visible) {
                        drawEntityGeometry(entity);
                    }
                }
            }
        }
    }

    // Pass 1: Selection Highlighter Pass (glowing amber/gold shadow pen underneath)
    if (!m_selectedIndices.empty()) {
        wxColour highlightCol(255, 200, 0); // Gold / Amber glow
        dc.SetPen(wxPen(highlightCol, 5, wxPENSTYLE_SOLID));
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        for (size_t idx : m_selectedIndices) {
            if (idx < m_dxfModel.entities.size()) {
                const auto& entity = m_dxfModel.entities[idx];
                const DxfLayer* layer = m_dxfModel.findLayer(entity.layerName);
                if (!layer || layer->visible) {
                    drawEntityGeometry(entity);
                }
            }
        }
    }

    // Pass 2: Normal Rendering Pass
    for (const auto& entity : m_dxfModel.entities) {
        const DxfLayer* layer = m_dxfModel.findLayer(entity.layerName);
        if (layer && !layer->visible) {
            continue;
        }

        DxfColor color = m_dxfModel.getEntityColor(entity);
        wxColour wxCol(color.r, color.g, color.b);
        dc.SetPen(wxPen(wxCol, 1, wxPENSTYLE_SOLID));
        dc.SetTextForeground(wxCol);

        drawEntityGeometry(entity);
    }

        double toolDiameter = 2.0;
        double overcutPercent = 30.0;
        double bossMarginPercent = 20.0;
        double stepoverPercent = 70.0;
        double stepdown = 1.0;
        double rampAngle = 20.0;
        double feedXY = 500.0;
        double feedZ = 250.0;
        double topHeight = 10.0;
        double safeZ = 10.0;
        if (TextCtrlToolDiameter) TextCtrlToolDiameter->GetValue().ToDouble(&toolDiameter);
        if (TextCtrlToolOvercut) TextCtrlToolOvercut->GetValue().ToDouble(&overcutPercent);
        if (TextCtrlToolBossMargin) TextCtrlToolBossMargin->GetValue().ToDouble(&bossMarginPercent);
        if (TextCtrlToolStepover) TextCtrlToolStepover->GetValue().ToDouble(&stepoverPercent);
        if (TextCtrlToolStepdown) TextCtrlToolStepdown->GetValue().ToDouble(&stepdown);
        if (TextCtrlToolRampAngle) TextCtrlToolRampAngle->GetValue().ToDouble(&rampAngle);
        if (TextCtrlToolFeedXY) TextCtrlToolFeedXY->GetValue().ToDouble(&feedXY);
        if (TextCtrlToolFeedZ) TextCtrlToolFeedZ->GetValue().ToDouble(&feedZ);
        if (TextCtrlMatTopHeight) TextCtrlMatTopHeight->GetValue().ToDouble(&topHeight);
        if (TextCtrlSafeZ) TextCtrlSafeZ->GetValue().ToDouble(&safeZ);
        if (toolDiameter <= 1e-4) toolDiameter = 2.0;
        if (overcutPercent < 0.0) overcutPercent = 30.0;
        if (bossMarginPercent < 0.0) bossMarginPercent = 20.0;
        if (bossMarginPercent > 100.0) bossMarginPercent = 100.0;
        if (stepoverPercent <= 0.0) stepoverPercent = 70.0;
        if (stepoverPercent > 95.0) stepoverPercent = 95.0;
        if (stepdown <= 1e-4) stepdown = 1.0;

        m_partShapePaths.clear();
        m_procPaths = SelectedShapeProcessingPaths();
        m_machPaths = MachiningLevelPaths();
        m_levelMachiningPaths = LevelMachiningToolpaths();

        bool isMachiningMode = (NotebookRight && NotebookRight->GetSelection() == 1);

        if (m_selectedPartIndex >= 0 && m_selectedPartIndex < (int)m_parts.size()) {
            const auto& part = m_parts[m_selectedPartIndex];
            m_partShapePaths = computeAllPartShapePaths(m_dxfModel, part, toolDiameter, overcutPercent);

            if (isMachiningMode) {
                if (m_isOuterCutoutSelected) {
                    auto cutoutPaths = generateOuterCutoutPaths(m_dxfModel, part.shapes, toolDiameter);
                    m_activePassToolpaths = generateOuterCutoutMultiPassToolpaths(
                        cutoutPaths, toolDiameter, stepdown, rampAngle, feedXY, feedZ, safeZ, topHeight, 0.0);

                    if (!m_activePassToolpaths.empty()) {
                        m_levelMachiningPaths.connectedToolpath = m_activePassToolpaths.front();
                    }
                } else {
                    auto levels = computePartMachiningLevels(m_dxfModel, part);
                    const MachiningLevel* targetLevel = nullptr;
                    if (m_selectedMachiningLevelIndex >= 1) {
                        for (const auto& lvl : levels) {
                            if (lvl.levelIndex == m_selectedMachiningLevelIndex) {
                                targetLevel = &lvl;
                                break;
                            }
                        }
                    }
                    if (!targetLevel && !levels.empty()) {
                        targetLevel = &levels[0];
                    }

                    if (targetLevel) {
                        m_machPaths = computeMachiningLevelPaths(m_dxfModel, part, *targetLevel, m_partShapePaths);
                        m_levelMachiningPaths = computeLevelMachiningToolpaths(
                            m_dxfModel, part, m_machPaths, toolDiameter, bossMarginPercent, overcutPercent, stepoverPercent,
                            rampAngle, feedXY, feedZ, safeZ, topHeight);

                        m_activePassToolpaths = generateLevelMultiPassToolpaths(
                            m_dxfModel, part, m_machPaths, toolDiameter, bossMarginPercent, overcutPercent, stepoverPercent,
                            stepdown, rampAngle, feedXY, feedZ, safeZ, topHeight);
                    } else {
                        m_activePassToolpaths.clear();
                    }
                }

                // Update Stepdown Pass Inspector Controls
                int numPasses = (int)m_activePassToolpaths.size();
                if (numPasses <= 1) {
                    m_currentPassIndex = 0;
                    if (SliderStepdownPass) {
                        SliderStepdownPass->SetRange(1, 2);
                        SliderStepdownPass->SetValue(1);
                        SliderStepdownPass->Enable(false);
                    }
                    if (ButtonPrevPass) ButtonPrevPass->Enable(false);
                    if (ButtonNextPass) ButtonNextPass->Enable(false);
                    if (numPasses == 0) {
                        if (StaticTextPassInfo) StaticTextPassInfo->SetLabel(_("No stepdown passes"));
                    } else {
                        double curFloorZ = m_activePassToolpaths[0].floorZ;
                        double curDepthFromTop = topHeight - curFloorZ;
                        if (StaticTextPassInfo) {
                            StaticTextPassInfo->SetLabel(wxString::Format(
                                _("Pass 1 of 1  |  Z: %.2f mm  |  Depth: -%.2f mm"),
                                curFloorZ, curDepthFromTop));
                        }
                    }
                } else {
                    if (m_currentPassIndex < 0) m_currentPassIndex = 0;
                    if (m_currentPassIndex >= numPasses) m_currentPassIndex = numPasses - 1;

                    if (SliderStepdownPass) {
                        SliderStepdownPass->SetRange(1, numPasses);
                        SliderStepdownPass->SetValue(m_currentPassIndex + 1);
                        SliderStepdownPass->Enable(true);
                    }
                    if (ButtonPrevPass) ButtonPrevPass->Enable(m_currentPassIndex > 0);
                    if (ButtonNextPass) ButtonNextPass->Enable(m_currentPassIndex + 1 < numPasses);

                    double curFloorZ = m_activePassToolpaths[m_currentPassIndex].floorZ;
                    double curDepthFromTop = topHeight - curFloorZ;
                    if (StaticTextPassInfo) {
                        StaticTextPassInfo->SetLabel(wxString::Format(
                            _("Pass %d of %d  |  Z: %.2f mm  |  Depth: -%.2f mm"),
                            m_currentPassIndex + 1, numPasses, curFloorZ, curDepthFromTop));
                    }
                }

                if (m_machPaths.depth != 0.0 || m_isOuterCutoutSelected) {

                    // Render the machining level paths and their vertices
                    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
                    if (gc) {
                        wxColour colDarkAmber(230, 100, 0);     // Material outline & clearing
                        wxColour colDarkBlue(0, 0, 180);        // Material toolpath
                        wxColour colLightAmber(255, 175, 40);   // Shapes outline & clearing
                        wxColour colLightBlue(65, 130, 245);    // Shapes toolpath

                        auto drawPaths = [&](const std::vector<AnalyticalPath>& paths, const wxColour& col, bool dashed) {
                            gc->SetPen(wxPen(col, 2, dashed ? wxPENSTYLE_SHORT_DASH : wxPENSTYLE_SOLID));
                            gc->SetBrush(*wxTRANSPARENT_BRUSH);
                            for (const auto& path : paths) {
                                auto pts = sampleAnalyticalPath(path, 0.5);
                                if (pts.size() >= 3) {
                                    wxGraphicsPath gpath = gc->CreatePath();
                                    gpath.MoveToPoint(ToScreen(pts[0].x, pts[0].y));
                                    for (size_t i = 1; i < pts.size(); ++i) {
                                        gpath.AddLineToPoint(ToScreen(pts[i].x, pts[i].y));
                                    }
                                    gpath.CloseSubpath();
                                    gc->StrokePath(gpath);
                                }
                                for (const auto& prim : path) {
                                    if (prim.hasEndSpur) {
                                        wxGraphicsPath sp = gc->CreatePath();
                                        sp.MoveToPoint(ToScreen(prim.endPt.x, prim.endPt.y));
                                        sp.AddLineToPoint(ToScreen(prim.endSpurApex.x, prim.endSpurApex.y));
                                        gc->StrokePath(sp);
                                    }
                                }
                            }
                        };

                        auto drawVertices = [&](const std::vector<AnalyticalPath>& paths, const wxColour& strokeCol) {
                            double r = 2.5; // vertex dot radius
                            gc->SetBrush(*wxWHITE_BRUSH);
                            gc->SetPen(wxPen(strokeCol, 1.5));
                            for (const auto& path : paths) {
                                for (const auto& prim : path) {
                                    wxPoint p = ToScreen(prim.startPt.x, prim.startPt.y);
                                    gc->DrawEllipse(p.x - r, p.y - r, 2.0 * r, 2.0 * r);
                                }
                            }
                        };

                        bool showFloorClearing   = !CheckBoxShowFloorClearing || CheckBoxShowFloorClearing->IsChecked();
                        bool showStockOutline    = !CheckBoxShowStockOutline || CheckBoxShowStockOutline->IsChecked();
                        bool showStockCutZone    = !CheckBoxShowStockCutZone || CheckBoxShowStockCutZone->IsChecked();
                        bool showStockToolpath   = !CheckBoxShowStockToolpath || CheckBoxShowStockToolpath->IsChecked();
                        bool showIslandOutline   = !CheckBoxShowIslandOutline || CheckBoxShowIslandOutline->IsChecked();
                        bool showIslandCutZone   = !CheckBoxShowIslandCutZone || CheckBoxShowIslandCutZone->IsChecked();
                        bool showIslandToolpath  = !CheckBoxShowIslandToolpath || CheckBoxShowIslandToolpath->IsChecked();
                        bool showAllowedEnvelope = !CheckBoxShowAllowedEnvelope || CheckBoxShowAllowedEnvelope->IsChecked();
                        bool showClearedArea     = !CheckBoxShowClearedArea || CheckBoxShowClearedArea->IsChecked();
                        bool showBossToolpaths   = !CheckBoxShowBossToolpaths || CheckBoxShowBossToolpaths->IsChecked();

                        // 0. Floor Clearing Infill Toolpaths & Multi-Pass Connected Motion
                        if (showFloorClearing && !m_activePassToolpaths.empty()) {
                            bool showAllPasses = CheckBoxShowAllPasses && CheckBoxShowAllPasses->IsChecked();

                            auto drawConnectedPass = [&](const ConnectedLevelToolpath& conn, bool isActivePass, bool isAboveActive) {
                                wxColour colCutting = isActivePass ? wxColour(175, 195, 215) :
                                                      (isAboveActive ? wxColour(130, 150, 170) : wxColour(100, 120, 140));
                                wxColour colAirRapid = isActivePass ? wxColour(220, 100, 100) : wxColour(160, 80, 80);
                                wxColour colRamp = isActivePass ? wxColour(180, 80, 200) : wxColour(130, 60, 150);

                                int penW = isActivePass ? 2 : 1;

                                for (const auto& move : conn.moves) {
                                    if (move.motionType == ToolpathMotionType::RETRACT_LIFT) continue;

                                    if (move.motionType == ToolpathMotionType::CUTTING ||
                                        move.motionType == ToolpathMotionType::STAY_DOWN_TRANSIT) {
                                        gc->SetPen(wxPen(colCutting, penW, isActivePass ? wxPENSTYLE_SOLID : (isAboveActive ? wxPENSTYLE_SOLID : wxPENSTYLE_SHORT_DASH)));
                                    } else if (move.motionType == ToolpathMotionType::AIR_RAPID) {
                                        gc->SetPen(wxPen(colAirRapid, 1, wxPENSTYLE_DOT));
                                    } else if (move.motionType == ToolpathMotionType::RAMP_DESCENT) {
                                        gc->SetPen(wxPen(colRamp, penW, wxPENSTYLE_SOLID));
                                    }
                                    gc->SetBrush(*wxTRANSPARENT_BRUSH);

                                    const auto& prim = move.primitive;
                                    wxGraphicsPath gpath = gc->CreatePath();
                                    gpath.MoveToPoint(ToScreen(prim.startPt.x, prim.startPt.y));
                                    if (prim.type == PrimitiveType::LINE) {
                                        gpath.AddLineToPoint(ToScreen(prim.endPt.x, prim.endPt.y));
                                    } else if (prim.type == PrimitiveType::ARC) {
                                        double a1 = std::atan2(prim.startPt.y - prim.center.y, prim.startPt.x - prim.center.x);
                                        double a2 = std::atan2(prim.endPt.y - prim.center.y, prim.endPt.x - prim.center.x);
                                        double da = prim.isCCW ? (a2 - a1) : (a1 - a2);
                                        while (da <= 0.0) da += 2.0 * M_PI;
                                        while (da > 2.0 * M_PI) da -= 2.0 * M_PI;
                                        int steps = std::max(6, (int)(da * 10.0));
                                        for (int s = 1; s <= steps; ++s) {
                                            double t = (double)s / steps;
                                            double a = prim.isCCW ? (a1 + da * t) : (a1 - da * t);
                                            double px = prim.center.x + prim.radius * std::cos(a);
                                            double py = prim.center.y + prim.radius * std::sin(a);
                                            gpath.AddLineToPoint(ToScreen(px, py));
                                        }
                                    }
                                    gc->StrokePath(gpath);
                                }
                            };

                            // Draw passes
                            if (showAllPasses) {
                                for (size_t p = 0; p < m_activePassToolpaths.size(); ++p) {
                                    if ((int)p != m_currentPassIndex) {
                                        drawConnectedPass(m_activePassToolpaths[p], false, (int)p < m_currentPassIndex);
                                    }
                                }
                            }

                            // Draw active pass prominently on top
                            if (m_currentPassIndex >= 0 && m_currentPassIndex < (int)m_activePassToolpaths.size()) {
                                const auto& activePass = m_activePassToolpaths[m_currentPassIndex];
                                drawConnectedPass(activePass, true, false);

                                // Dedicated Entry & Exit Markers for Active Pass
                                const MachiningMovePrimitive* entryMove = nullptr;
                                const MachiningMovePrimitive* exitMove = nullptr;

                                for (const auto& m : activePass.moves) {
                                    if (m.motionType == ToolpathMotionType::RAMP_DESCENT ||
                                        m.motionType == ToolpathMotionType::CUTTING) {
                                        if (!entryMove) entryMove = &m;
                                        exitMove = &m;
                                    }
                                }

                                if (entryMove) {
                                    DxfPoint entryPt = entryMove->primitive.startPt;
                                    wxPoint sp = ToScreen(entryPt.x, entryPt.y);

                                    // Entry Marker: Emerald green double target + down triangle (▼)
                                    wxColour colEntry(0, 200, 70);
                                    gc->SetPen(wxPen(colEntry, 2));
                                    gc->SetBrush(*wxTRANSPARENT_BRUSH);
                                    gc->DrawEllipse(sp.x - 7, sp.y - 7, 14, 14);
                                    gc->DrawEllipse(sp.x - 4, sp.y - 4, 8, 8);

                                    // Inverted solid triangle
                                    gc->SetBrush(wxBrush(colEntry));
                                    wxPoint2DDouble triPts[3];
                                    triPts[0] = wxPoint2DDouble(sp.x - 3.5, sp.y - 1.5);
                                    triPts[1] = wxPoint2DDouble(sp.x + 3.5, sp.y - 1.5);
                                    triPts[2] = wxPoint2DDouble(sp.x, sp.y + 3.0);
                                    gc->DrawLines(3, triPts);
                                }

                                if (exitMove) {
                                    DxfPoint exitPt = exitMove->primitive.endPt;
                                    wxPoint sp = ToScreen(exitPt.x, exitPt.y);

                                    // Exit Marker: Crimson red square target + up triangle (▲)
                                    wxColour colExit(235, 45, 45);
                                    gc->SetPen(wxPen(colExit, 2));
                                    gc->SetBrush(*wxTRANSPARENT_BRUSH);
                                    gc->DrawRectangle(sp.x - 6, sp.y - 6, 12, 12);

                                    // Upward solid triangle
                                    gc->SetBrush(wxBrush(colExit));
                                    wxPoint2DDouble triPts[3];
                                    triPts[0] = wxPoint2DDouble(sp.x, sp.y - 3.0);
                                    triPts[1] = wxPoint2DDouble(sp.x - 3.5, sp.y + 1.5);
                                    triPts[2] = wxPoint2DDouble(sp.x + 3.5, sp.y + 1.5);
                                    gc->DrawLines(3, triPts);
                                }
                            }
                        } else if (showFloorClearing && !m_levelMachiningPaths.infillToolPaths.empty()) {
                            wxColour colFloorClearing(175, 195, 215);
                            gc->SetPen(wxPen(colFloorClearing, 1, wxPENSTYLE_SOLID));
                            gc->SetBrush(*wxTRANSPARENT_BRUSH);
                            for (const auto& path : m_levelMachiningPaths.infillToolPaths) {
                                if (path.empty()) continue;
                                wxGraphicsPath gpath = gc->CreatePath();
                                gpath.MoveToPoint(ToScreen(path[0].startPt.x, path[0].startPt.y));
                                for (const auto& prim : path) {
                                    gpath.AddLineToPoint(ToScreen(prim.endPt.x, prim.endPt.y));
                                }
                                gc->StrokePath(gpath);
                            }
                        }

                        // 1. Material (lower shape) paths: Dark Amber & Dark Blue
                        if (m_machPaths.material) {
                            const auto& mat = m_machPaths.material->material;
                            if (showStockOutline) {
                                drawPaths(mat.outline, colDarkAmber, true);
                                drawVertices(mat.outline, colDarkAmber);
                            }
                            if (showStockCutZone) {
                                drawPaths(mat.cutZoneInner, colDarkAmber, true);
                                drawPaths(mat.cutZoneOuter, colDarkAmber, true);
                                drawVertices(mat.cutZoneInner, colDarkAmber);
                                drawVertices(mat.cutZoneOuter, colDarkAmber);
                            }
                            if (showStockToolpath) {
                                drawPaths(mat.toolPath, colDarkBlue, true);
                                drawVertices(mat.toolPath, colDarkBlue);
                            }
                        }

                        // 2. All Shapes (islands) on this level: Light Amber & Light Blue
                        for (const auto* island : m_machPaths.islands) {
                            if (!island) continue;
                            const auto& isl = island->island;
                            if (showIslandOutline) {
                                drawPaths(isl.outline, colLightAmber, true);
                                drawVertices(isl.outline, colLightAmber);
                            }
                            if (showIslandCutZone) {
                                drawPaths(isl.cutZone, colLightAmber, true);
                                drawVertices(isl.cutZone, colLightAmber);
                            }
                            if (showIslandToolpath) {
                                drawPaths(isl.toolPath, colLightBlue, true);
                                drawVertices(isl.toolPath, colLightBlue);
                            }
                        }

                        // 3. Dual-Domain Level Floor Clearing Zones
                        if (!m_levelMachiningPaths.clearingZones.empty()) {
                            const auto& zones = m_levelMachiningPaths.clearingZones;
                            wxColour colReqCoverageOuter(0, 120, 230); // Solid Vibrant Blue for mandatory included floor coverage
                            wxColour colReqCoverageHole(220, 50, 50);  // Solid Vibrant Red for excluded boss cutouts
                            wxColour colAllowedOuter(80, 180, 240);          // Dashed Soft Cyan for allowed cutting boundary
                            wxColour colAllowedToolCenter(60, 210, 160);      // Dashed Soft Mint for allowed tool center boundary
                            wxColour colAllowedObstacle(230, 80, 80);        // Dashed Soft Red for boss cutting avoidance boundary (outline + bossAvoidance)
                            wxColour colAllowedToolCenterHole(255, 140, 90); // Dashed Soft Coral for boss tool center boundary (outline + bossAvoidance + toolRadius)

                            // A. Allowed Roaming Envelope (Dashed Guides)
                            if (showAllowedEnvelope) {
                                if (!zones.allowedEnvelope.outerBoundaries.empty()) {
                                    drawPaths(zones.allowedEnvelope.outerBoundaries, colAllowedOuter, true);
                                }
                                if (!zones.allowedEnvelope.toolCenterBoundaries.empty()) {
                                    drawPaths(zones.allowedEnvelope.toolCenterBoundaries, colAllowedToolCenter, true);
                                }
                                if (!zones.allowedEnvelope.holeBoundaries.empty()) {
                                    drawPaths(zones.allowedEnvelope.holeBoundaries, colAllowedObstacle, true);
                                }
                                if (!zones.allowedEnvelope.toolCenterHoleBoundaries.empty()) {
                                    drawPaths(zones.allowedEnvelope.toolCenterHoleBoundaries, colAllowedToolCenterHole, true);
                                }
                            }

                            // B. Required Target Coverage (Solid Lines with color-matched vertex rims)
                            if (showClearedArea) {
                                if (!zones.requiredCoverage.outerBoundaries.empty()) {
                                    drawPaths(zones.requiredCoverage.outerBoundaries, colReqCoverageOuter, false);
                                    drawVertices(zones.requiredCoverage.outerBoundaries, colReqCoverageOuter);
                                }
                                if (!zones.requiredCoverage.holeBoundaries.empty()) {
                                    drawPaths(zones.requiredCoverage.holeBoundaries, colReqCoverageHole, false);
                                    drawVertices(zones.requiredCoverage.holeBoundaries, colReqCoverageHole);
                                }
                            }
                        } else {
                            // Fallback: Legacy Derived Machining Pockets
                            if (showClearedArea) {
                                wxColour colMachPocket(0, 140, 240); // Solid Vibrant Blue for resulting pocket boundary
                                wxColour colMachIsland(240, 120, 0); // Solid Warm Amber for resulting island boundary
                                for (const auto& pocket : m_levelMachiningPaths.pockets) {
                                    if (!pocket.outerBoundary.empty()) {
                                        std::vector<AnalyticalPath> outerList = { pocket.outerBoundary };
                                        drawPaths(outerList, colMachPocket, false);
                                        drawVertices(outerList, colMachPocket);
                                    }
                                    if (!pocket.islandBoundaries.empty()) {
                                        drawPaths(pocket.islandBoundaries, colMachIsland, false);
                                        drawVertices(pocket.islandBoundaries, colMachIsland);
                                    }
                                }
                            }
                        }

                        // 4. Concrete Boss Outline Milling Toolpaths (Solid Vibrant Blue Lines)
                        if (showBossToolpaths) {
                            wxColour colMachBoss(0, 140, 240); // Solid Vibrant Blue
                            for (const auto& bossPath : m_levelMachiningPaths.bossToolpaths) {
                                if (!bossPath.empty()) {
                                    std::vector<AnalyticalPath> bossList = { bossPath };
                                    drawPaths(bossList, colMachBoss, false);
                                    drawVertices(bossList, colMachBoss);
                                }
                            }
                        }
                    }
                }
            } else {
                int shapeIdx = (m_selectedShapeInPartIndex >= 0 && m_selectedShapeInPartIndex < (int)part.shapes.size()) ? m_selectedShapeInPartIndex : 0;
                if (!part.shapes.empty() && shapeIdx >= 0 && shapeIdx < (int)part.shapes.size()) {
                    m_procPaths = computeSelectedShapeProcessingPaths(m_dxfModel, part, shapeIdx, m_partShapePaths);

                    // Render the paths and their vertices
                    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
                    if (gc) {
                        wxColour colAmber(230, 100, 0);        // Dark amber
                        wxColour colBlue(0, 0, 180);           // Dark blue
                        wxColour colBrightAmber(255, 175, 40); // Bright amber (islands)
                        wxColour colBrightBlue(65, 130, 245);  // Bright blue (islands toolpath)

                        auto drawPaths = [&](const std::vector<AnalyticalPath>& paths, const wxColour& col, bool dashed) {
                            gc->SetPen(wxPen(col, 2, dashed ? wxPENSTYLE_SHORT_DASH : wxPENSTYLE_SOLID));
                            gc->SetBrush(*wxTRANSPARENT_BRUSH);
                            for (const auto& path : paths) {
                                auto pts = sampleAnalyticalPath(path, 0.5);
                                if (pts.size() >= 3) {
                                    wxGraphicsPath gpath = gc->CreatePath();
                                    gpath.MoveToPoint(ToScreen(pts[0].x, pts[0].y));
                                    for (size_t i = 1; i < pts.size(); ++i) {
                                        gpath.AddLineToPoint(ToScreen(pts[i].x, pts[i].y));
                                    }
                                    gpath.CloseSubpath();
                                    gc->StrokePath(gpath);
                                }
                                for (const auto& prim : path) {
                                    if (prim.hasEndSpur) {
                                        wxGraphicsPath sp = gc->CreatePath();
                                        sp.MoveToPoint(ToScreen(prim.endPt.x, prim.endPt.y));
                                        sp.AddLineToPoint(ToScreen(prim.endSpurApex.x, prim.endSpurApex.y));
                                        gc->StrokePath(sp);
                                    }
                                }
                            }
                        };

                        auto drawVertices = [&](const std::vector<AnalyticalPath>& paths, const wxColour& strokeCol) {
                            double r = 2.5; // vertex dot radius
                            gc->SetBrush(*wxWHITE_BRUSH);
                            gc->SetPen(wxPen(strokeCol, 1.5));
                            for (const auto& path : paths) {
                                for (const auto& prim : path) {
                                    wxPoint p = ToScreen(prim.startPt.x, prim.startPt.y);
                                    gc->DrawEllipse(p.x - r, p.y - r, 2.0 * r, 2.0 * r);
                                }
                            }
                        };

                        // 1. Main selected shape paths (Island role)
                        if (m_procPaths.shape) {
                            const auto& shp = m_procPaths.shape->island;
                            drawPaths(shp.outline, colAmber, true);          // 1. ShapeOutline
                            drawPaths(shp.toolPath, colBlue, true);          // 2. ShapeToolPath
                            drawPaths(shp.cutZone, colAmber, true);          // 3. ShapeCutZone

                            drawVertices(shp.outline, colAmber);
                            drawVertices(shp.toolPath, colBlue);
                            drawVertices(shp.cutZone, colAmber);
                        }

                        // 2. Material (lower shape) paths
                        if (m_procPaths.material) {
                            const auto& mat = m_procPaths.material->material;
                            drawPaths(mat.outline, colAmber, true);       // 4. MaterialOutline
                            drawPaths(mat.cutZoneInner, colAmber, true);  // 5. MaterialCutZoneInner
                            drawPaths(mat.toolPath, colBlue, true);       // 6. MaterialToolPath
                            drawPaths(mat.cutZoneOuter, colAmber, true);  // 7. MaterialCutZoneOuter

                            drawVertices(mat.outline, colAmber);
                            drawVertices(mat.cutZoneInner, colAmber);
                            drawVertices(mat.toolPath, colBlue);
                            drawVertices(mat.cutZoneOuter, colAmber);
                        }

                        // 3. Island shapes paths (brighter dashed line to make main shape and material more prominent)
                        for (const auto* island : m_procPaths.islandShapes) {
                            if (!island) continue;
                            const auto& isl = island->island;
                            drawPaths(isl.outline, colBrightAmber, true);
                            drawPaths(isl.toolPath, colBrightBlue, true);
                            drawPaths(isl.cutZone, colBrightAmber, true);

                            drawVertices(isl.outline, colBrightAmber);
                            drawVertices(isl.toolPath, colBrightBlue);
                            drawVertices(isl.cutZone, colBrightAmber);
                        }
                    }
                }
            }
        }

    // --- Render Machining Zero (WCS Workpiece Coordinate System) ---
    {
        wxPoint originPt = ToScreen(m_machiningZero.x, m_machiningZero.y);
        int axisLen = 38;

        // X Axis (+X, Red)
        dc.SetPen(wxPen(wxColour(220, 40, 40), 2, wxPENSTYLE_SOLID));
        dc.DrawLine(originPt.x, originPt.y, originPt.x + axisLen, originPt.y);
        wxPoint xArr[3] = {
            wxPoint(originPt.x + axisLen + 4, originPt.y),
            wxPoint(originPt.x + axisLen - 4, originPt.y - 4),
            wxPoint(originPt.x + axisLen - 4, originPt.y + 4)
        };
        dc.SetBrush(wxBrush(wxColour(220, 40, 40)));
        dc.DrawPolygon(3, xArr);
        dc.SetFont(wxFont(8, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
        dc.SetTextForeground(wxColour(200, 20, 20));
        dc.DrawText(_T("+X"), originPt.x + axisLen + 7, originPt.y - 6);

        // Y Axis (+Y, Green)
        dc.SetPen(wxPen(wxColour(40, 160, 40), 2, wxPENSTYLE_SOLID));
        dc.DrawLine(originPt.x, originPt.y, originPt.x, originPt.y - axisLen);
        wxPoint yArr[3] = {
            wxPoint(originPt.x, originPt.y - axisLen - 4),
            wxPoint(originPt.x - 4, originPt.y - axisLen + 4),
            wxPoint(originPt.x + 4, originPt.y - axisLen + 4)
        };
        dc.SetBrush(wxBrush(wxColour(40, 160, 40)));
        dc.DrawPolygon(3, yArr);
        dc.SetTextForeground(wxColour(30, 140, 30));
        dc.DrawText(_T("+Y"), originPt.x - 8, originPt.y - axisLen - 17);

        // Reticle Center
        dc.SetPen(wxPen(wxColour(0, 102, 204), 2, wxPENSTYLE_SOLID));
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        dc.DrawCircle(originPt, 7);
        dc.SetPen(wxPen(wxColour(0, 102, 204), 1, wxPENSTYLE_SOLID));
        dc.DrawLine(originPt.x - 10, originPt.y, originPt.x + 10, originPt.y);
        dc.DrawLine(originPt.x, originPt.y - 10, originPt.x, originPt.y + 10);
        dc.SetTextForeground(wxColour(0, 90, 180));
        dc.DrawText(_T("WCS (0,0)"), originPt.x + 10, originPt.y + 8);
    }

    // --- Interactive "Set Zero" Reticle / Snapping Feedback ---
    if (m_canvasMode == CanvasInteractionMode::SET_ZERO) {
        wxPoint candPt = ToScreen(m_candidateZero.x, m_candidateZero.y);

        if (m_isCandidateSnapped) {
            // Snapped Vertex Diamond
            dc.SetPen(wxPen(wxColour(255, 120, 0), 2, wxPENSTYLE_SOLID));
            dc.SetBrush(*wxTRANSPARENT_BRUSH);
            wxPoint diamond[4] = {
                wxPoint(candPt.x, candPt.y - 9),
                wxPoint(candPt.x + 9, candPt.y),
                wxPoint(candPt.x, candPt.y + 9),
                wxPoint(candPt.x - 9, candPt.y)
            };
            dc.DrawPolygon(4, diamond);
        }

        // Crosshairs tracking cursor
        dc.SetPen(wxPen(wxColour(255, 120, 0), 1, wxPENSTYLE_DOT));
        dc.DrawLine(candPt.x - 22, candPt.y, candPt.x + 22, candPt.y);
        dc.DrawLine(candPt.x, candPt.y - 22, candPt.x, candPt.y + 22);

        // Tooltip badge near cursor
        wxString coordStr = wxString::Format(
            _T("X: %.3f  Y: %.3f%s"),
            m_candidateZero.x, m_candidateZero.y,
            m_isCandidateSnapped ? _(" (Snap)") : _(" (Free)"));
        dc.SetFont(wxFont(8, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
        dc.SetTextForeground(wxColour(30, 30, 30));
        dc.SetBrush(wxBrush(wxColour(255, 255, 220)));
        dc.SetPen(wxPen(wxColour(160, 160, 160), 1, wxPENSTYLE_SOLID));
        wxSize textSize = dc.GetTextExtent(coordStr);
        dc.DrawRectangle(candPt.x + 12, candPt.y - 20, textSize.x + 8, textSize.y + 4);
        dc.DrawText(coordStr, candPt.x + 16, candPt.y - 18);
    }
}

void BendiCAMFrame::OnPanel3DPaint(wxPaintEvent& event)
{
    wxAutoBufferedPaintDC dc(Panel3D);
    dc.SetBackground(wxBrush(wxColour(245, 245, 250)));
    dc.Clear();

    wxSize size = Panel3D->GetClientSize();
    int pw = size.GetWidth();
    int ph = size.GetHeight();
    if (pw <= 0 || ph <= 0) return;

    dc.SetFont(wxFont(9, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    dc.SetTextForeground(wxColour(80, 80, 90));
    dc.DrawText(_("3D Part View"), 10, 8);

    if (m_selectedPartIndex < 0 || m_selectedPartIndex >= (int)m_parts.size()) {
        dc.SetFont(wxFont(9, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_ITALIC, wxFONTWEIGHT_NORMAL));
        dc.SetTextForeground(wxColour(140, 140, 150));
        dc.DrawText(_("Select a Part to view 3D extrusion"), 10, 30);
        return;
    }

    const auto& part = m_parts[m_selectedPartIndex];
    if (part.shapes.empty()) return;

    DxfBoundingBox bbox3D;
    double maxPartDepth = 0.0;

    for (const auto& shape : part.shapes) {
        maxPartDepth = std::max(maxPartDepth, shape.depth);
        for (size_t idx : shape.entityIndices) {
            if (idx < m_dxfModel.entities.size()) {
                const auto& ent = m_dxfModel.entities[idx];
                for (const auto& pt : ent.points) {
                    bbox3D.update(pt.x, pt.y);
                }
                if (ent.type == DxfEntityType::CIRCLE || ent.type == DxfEntityType::ARC) {
                    bbox3D.update(ent.center.x - ent.radius, ent.center.y - ent.radius);
                    bbox3D.update(ent.center.x + ent.radius, ent.center.y + ent.radius);
                }
            }
        }
    }

    if (!bbox3D.valid) return;

    double minDepth = 0.0, maxDepthAll = 0.0;
    getMinMaxDepth(minDepth, maxDepthAll);

    double bboxW = bbox3D.maxX - bbox3D.minX;
    double bboxH = bbox3D.maxY - bbox3D.minY;
    double bboxZ = maxPartDepth;

    if (bboxW <= 0.000001) bboxW = 1.0;
    if (bboxH <= 0.000001) bboxH = 1.0;
    if (bboxZ <= 0.000001) bboxZ = 1.0;

    double centerX = (bbox3D.minX + bbox3D.maxX) / 2.0;
    double centerY = (bbox3D.minY + bbox3D.maxY) / 2.0;
    double centerZ = maxPartDepth / 2.0;

    double diag = std::sqrt(bboxW * bboxW + bboxH * bboxH + bboxZ * bboxZ);
    double margin = 30.0;
    double availDim = std::min(pw - 2.0 * margin, ph - 2.0 * margin);
    double baseScale = availDim / (diag * 1.2);
    double scale3D = baseScale * m_zoom3D;

    double rotXRad = m_rotX3D * M_PI / 180.0;
    double rotYRad = m_rotY3D * M_PI / 180.0;

    double cosX = std::cos(rotXRad), sinX = std::sin(rotXRad);
    double cosY = std::cos(rotYRad), sinY = std::sin(rotYRad);

    auto Project3D = [&](double x, double y, double z) -> wxPoint {
        double dx = x - centerX;
        double dy = y - centerY;
        double dz = z - centerZ;

        double x1 = dx * cosY + dz * sinY;
        double y1 = dy;
        double z1 = -dx * sinY + dz * cosY;

        double x2 = x1;
        double y2 = y1 * cosX - z1 * sinX;

        int px = (int)(pw / 2.0 + m_panX3D + x2 * scale3D);
        int py = (int)(ph / 2.0 + m_panY3D - y2 * scale3D);
        return wxPoint(px, py);
    };

    // Draw Axes first
    wxPoint origin = Project3D(centerX, centerY, 0.0);
    wxPoint xAxis = Project3D(centerX + bboxW * 0.3, centerY, 0.0);
    wxPoint yAxis = Project3D(centerX, centerY + bboxH * 0.3, 0.0);
    wxPoint zAxis = Project3D(centerX, centerY, maxPartDepth * 0.5);

    dc.SetPen(wxPen(wxColour(220, 100, 100), 1, wxPENSTYLE_DOT));
    dc.DrawLine(origin, xAxis);
    dc.SetPen(wxPen(wxColour(100, 200, 100), 1, wxPENSTYLE_DOT));
    dc.DrawLine(origin, yAxis);
    dc.SetPen(wxPen(wxColour(100, 100, 220), 1, wxPENSTYLE_DOT));
    dc.DrawLine(origin, zAxis);

    // Draw WCS Machining Zero in 3D
    wxPoint wcsOrigin = Project3D(m_machiningZero.x, m_machiningZero.y, 0.0);
    wxPoint wcsX = Project3D(m_machiningZero.x + bboxW * 0.15, m_machiningZero.y, 0.0);
    wxPoint wcsY = Project3D(m_machiningZero.x, m_machiningZero.y + bboxH * 0.15, 0.0);
    dc.SetPen(wxPen(wxColour(220, 40, 40), 2, wxPENSTYLE_SOLID));
    dc.DrawLine(wcsOrigin, wcsX);
    dc.SetPen(wxPen(wxColour(40, 160, 40), 2, wxPENSTYLE_SOLID));
    dc.DrawLine(wcsOrigin, wcsY);
    dc.SetPen(wxPen(wxColour(0, 102, 204), 2, wxPENSTYLE_SOLID));
    dc.SetBrush(*wxTRANSPARENT_BRUSH);
    dc.DrawCircle(wcsOrigin, 4);

    // --- 1. SOLID FACES GENERATION AND RENDERING ---
    // World light direction vector (upper-right-top)
    const double wlx = 0.35, wly = 0.35, wlz = 0.866; // Normalized (0.35, 0.35, 0.866)

    struct DxfPoint3D {
        double x = 0.0, y = 0.0, z = 0.0;
    };

    struct LineSegment3D {
        wxPoint p1;
        wxPoint p2;
        wxColour color;
        int penWidth = 1;

        LineSegment3D(wxPoint a, wxPoint b, wxColour c, int w = 1)
            : p1(a), p2(b), color(c), penWidth(w) {}
    };

    struct Face3D {
        std::vector<wxPoint> screenPts;
        std::vector<LineSegment3D> outlineEdges;
        double sortKey = 0.0;
        double avgZView = 0.0;
        double minZView = 0.0;
        double maxZView = 0.0;
        double nxWorld = 0.0, nyWorld = 0.0, nzWorld = 1.0;
        bool isFrontFacing = true;
    };

    auto BuildFace3D = [&](const std::vector<DxfPoint3D>& worldPts, double nxW, double nyW, double nzW) -> Face3D {
        Face3D face;
        face.nxWorld = nxW;
        face.nyWorld = nyW;
        face.nzWorld = nzW;

        size_t count = worldPts.size();
        if (count < 3) return face;

        double sumZ = 0.0;
        double sumXWorld = 0.0, sumYWorld = 0.0, sumZWorld = 0.0;
        double minZ = 1e9;
        double maxZ = -1e9;
        face.screenPts.reserve(count);

        for (size_t k = 0; k < count; ++k) {
            sumXWorld += worldPts[k].x;
            sumYWorld += worldPts[k].y;
            sumZWorld += worldPts[k].z;

            double dx = worldPts[k].x - centerX;
            double dy = worldPts[k].y - centerY;
            double dz = worldPts[k].z - centerZ;

            double x1 = dx * cosY + dz * sinY;
            double y1 = dy;
            double z1 = -dx * sinY + dz * cosY;

            double x2 = x1;
            double y2 = y1 * cosX - z1 * sinX;
            double z2 = y1 * sinX + z1 * cosX;

            int px = (int)(pw / 2.0 + m_panX3D + x2 * scale3D);
            int py = (int)(ph / 2.0 + m_panY3D - y2 * scale3D);

            face.screenPts.push_back(wxPoint(px, py));
            sumZ += z2;
            if (z2 < minZ) minZ = z2;
            if (z2 > maxZ) maxZ = z2;
        }
        face.avgZView = sumZ / count;
        face.minZView = minZ;
        face.maxZView = maxZ;

        double V_z = cosY * cosX;
        double V_x = -sinY * cosX;
        double V_y = sinX;

        double cdz = (sumZWorld / count) - centerZ;
        double cdx = (sumXWorld / count) - centerX;
        double cdy = (sumYWorld / count) - centerY;

        face.sortKey = cdz * V_z + 0.02 * (cdx * V_x + cdy * V_y);

        double ny1 = nyW;
        double nz1 = -nxW * sinY + nzW * cosY;
        double nz2 = ny1 * sinX + nz1 * cosX;

        face.isFrontFacing = (nz2 > -0.01);

        return face;
    };

    struct ShapePath {
        std::vector<DxfPoint> pts;
        bool isClosed = false;
    };

    struct BuiltShape3D {
        int shapeIndex = 0;
        double depth = 0.0;
        wxColour highlightCol;
        std::vector<ShapePath> paths;
        std::vector<Face3D> sideFaces;
        std::vector<Face3D> topCapFaces;
        std::vector<Face3D> bottomCapFaces;
    };

    std::vector<BuiltShape3D> builtShapes;
    std::vector<Face3D> allRenderFaces;

    for (size_t sIdx = 0; sIdx < part.shapes.size(); ++sIdx) {
        const auto& shape = part.shapes[sIdx];
        wxColour shapeCol = getDepthColor(shape.depth, minDepth, maxDepthAll);

        BuiltShape3D bShape;
        bShape.shapeIndex = (int)sIdx;
        bShape.depth = shape.depth;
        bShape.highlightCol = shapeCol;

        std::vector<ShapePath> rawPaths;

        for (size_t idx : shape.entityIndices) {
            if (idx >= m_dxfModel.entities.size()) continue;
            const auto& entity = m_dxfModel.entities[idx];
            const DxfLayer* layer = m_dxfModel.findLayer(entity.layerName);
            if (layer && !layer->visible) continue;

            std::vector<DxfPoint> geomPoints;
            if (entity.type == DxfEntityType::LINE && entity.points.size() >= 2) {
                geomPoints = { entity.points[0], entity.points[1] };
            } else if ((entity.type == DxfEntityType::POLYLINE || entity.type == DxfEntityType::SPLINE) && entity.points.size() >= 2) {
                geomPoints = entity.points;
            } else if (entity.type == DxfEntityType::CIRCLE) {
                int steps = 32;
                for (int i = 0; i < steps; ++i) {
                    double t = 2.0 * M_PI * i / steps;
                    geomPoints.push_back(DxfPoint(entity.center.x + entity.radius * std::cos(t),
                                                  entity.center.y + entity.radius * std::sin(t)));
                }
            } else if (entity.type == DxfEntityType::ARC) {
                double startRad = entity.startAngle * M_PI / 180.0;
                double endRad = entity.endAngle * M_PI / 180.0;
                if (endRad <= startRad) endRad += 2.0 * M_PI;
                int steps = std::max(8, (int)(std::abs(endRad - startRad) / (M_PI / 36.0)));
                for (int i = 0; i <= steps; ++i) {
                    double t = startRad + (endRad - startRad) * i / steps;
                    geomPoints.push_back(DxfPoint(entity.center.x + entity.radius * std::cos(t),
                                                  entity.center.y + entity.radius * std::sin(t)));
                }
            } else if (entity.type == DxfEntityType::ELLIPSE) {
                int steps = 36;
                double startP = entity.startParam;
                double endP = entity.endParam;
                if (endP <= startP) endP += 2.0 * M_PI;
                for (int i = 0; i <= steps; ++i) {
                    double t = startP + (endP - startP) * i / steps;
                    double ex = entity.center.x + entity.majorAxis.x * std::cos(t) - entity.majorAxis.y * entity.ratio * std::sin(t);
                    double ey = entity.center.y + entity.majorAxis.y * std::cos(t) + entity.majorAxis.x * entity.ratio * std::sin(t);
                    geomPoints.push_back(DxfPoint(ex, ey));
                }
            }

            if (geomPoints.size() < 2) continue;

            bool closed = entity.isClosed || entity.type == DxfEntityType::CIRCLE || entity.type == DxfEntityType::ELLIPSE;
            double distSq = (geomPoints.front().x - geomPoints.back().x)*(geomPoints.front().x - geomPoints.back().x) +
                            (geomPoints.front().y - geomPoints.back().y)*(geomPoints.front().y - geomPoints.back().y);
            if (distSq < 1e-6) {
                closed = true;
            }

            if (closed && geomPoints.size() > 2 && distSq < 1e-6) {
                geomPoints.pop_back();
            }

            rawPaths.push_back({ geomPoints, closed });
        }

        std::vector<ShapePath> finalPaths;
        std::vector<ShapePath> openPaths;

        for (auto& path : rawPaths) {
            if (path.isClosed) {
                finalPaths.push_back(path);
            } else {
                openPaths.push_back(path);
            }
        }

        while (!openPaths.empty()) {
            ShapePath current = openPaths.back();
            openPaths.pop_back();

            bool joined = true;
            while (joined && !current.isClosed) {
                joined = false;
                for (size_t i = 0; i < openPaths.size(); ++i) {
                    auto& candidate = openPaths[i];
                    double d1 = std::hypot(current.pts.back().x - candidate.pts.front().x, current.pts.back().y - candidate.pts.front().y);
                    double d2 = std::hypot(current.pts.back().x - candidate.pts.back().x, current.pts.back().y - candidate.pts.back().y);
                    double d3 = std::hypot(current.pts.front().x - candidate.pts.back().x, current.pts.front().y - candidate.pts.back().y);
                    double d4 = std::hypot(current.pts.front().x - candidate.pts.front().x, current.pts.front().y - candidate.pts.front().y);

                    double tol = 1e-3;
                    if (d1 < tol) {
                        current.pts.insert(current.pts.end(), candidate.pts.begin() + 1, candidate.pts.end());
                        openPaths.erase(openPaths.begin() + i);
                        joined = true;
                        break;
                    } else if (d2 < tol) {
                        std::vector<DxfPoint> rev(candidate.pts.rbegin(), candidate.pts.rend());
                        current.pts.insert(current.pts.end(), rev.begin() + 1, rev.end());
                        openPaths.erase(openPaths.begin() + i);
                        joined = true;
                        break;
                    } else if (d3 < tol) {
                        current.pts.insert(current.pts.begin(), candidate.pts.begin(), candidate.pts.end() - 1);
                        openPaths.erase(openPaths.begin() + i);
                        joined = true;
                        break;
                    } else if (d4 < tol) {
                        std::vector<DxfPoint> rev(candidate.pts.rbegin(), candidate.pts.rend());
                        current.pts.insert(current.pts.begin(), rev.begin(), rev.end() - 1);
                        openPaths.erase(openPaths.begin() + i);
                        joined = true;
                        break;
                    }
                }

                double closeDist = std::hypot(current.pts.front().x - current.pts.back().x, current.pts.front().y - current.pts.back().y);
                if (current.pts.size() >= 3 && closeDist < 1e-3) {
                    current.isClosed = true;
                    current.pts.pop_back();
                    break;
                }
            }

            finalPaths.push_back(current);
        }

        bShape.paths = finalPaths;
        builtShapes.push_back(bShape);
    }

    // Collect 2D closed boundaries of all shapes for CSG 3D wall splitting & base culling
    struct Shape2DInfo {
        size_t shapeIndex;
        double depth;
        std::vector<DxfPoint> pts;
    };

    std::vector<Shape2DInfo> closedShapes2D;
    for (size_t sIdx = 0; sIdx < builtShapes.size(); ++sIdx) {
        for (const auto& path : builtShapes[sIdx].paths) {
            if (path.isClosed && path.pts.size() >= 3) {
                std::vector<DxfPoint> pts = path.pts;
                double signedArea = 0.0;
                size_t n = pts.size();
                for (size_t i = 0; i < n; ++i) {
                    size_t nextIdx = (i + 1) % n;
                    signedArea += (pts[i].x * pts[nextIdx].y - pts[nextIdx].x * pts[i].y);
                }
                if (signedArea < 0.0) {
                    std::reverse(pts.begin(), pts.end());
                }
                closedShapes2D.push_back({ sIdx, builtShapes[sIdx].depth, pts });
            }
        }
    }

    auto IsPointInPolygon = [](double px, double py, const std::vector<DxfPoint>& pts) -> bool {
        bool inside = false;
        size_t n = pts.size();
        if (n < 3) return false;
        for (size_t i = 0, j = n - 1; i < n; j = i++) {
            double xi = pts[i].x, yi = pts[i].y;
            double xj = pts[j].x, yj = pts[j].y;
            bool intersect = ((yi > py) != (yj > py)) &&
                             (px < (xj - xi) * (py - yi) / (yj - yi + 1e-12) + xi);
            if (intersect) inside = !inside;
        }
        return inside;
    };

    // Build 3D Faces with CSG Wall Splitting & Coplanar Base Culling
    for (size_t sIdx = 0; sIdx < builtShapes.size(); ++sIdx) {
        auto& bShape = builtShapes[sIdx];
        double selfDepth = bShape.depth;
        wxColour shapeCol = bShape.highlightCol;
        bool isSelectedShape = (m_selectedShapeInPartIndex == (int)sIdx);
        int topWidth = isSelectedShape ? 3 : 2;
        wxColour bottomCol(std::max(0, shapeCol.Red() - 80),
                           std::max(0, shapeCol.Green() - 80),
                           std::max(0, shapeCol.Blue() - 80));

        for (auto path : bShape.paths) {
            size_t n = path.pts.size();
            if (n < 2) continue;

            // Ensure closed paths are oriented CCW (Counter-Clockwise)
            if (path.isClosed && n >= 3) {
                double signedArea = 0.0;
                for (size_t i = 0; i < n; ++i) {
                    size_t nextIdx = (i + 1) % n;
                    signedArea += (path.pts[i].x * path.pts[nextIdx].y - path.pts[nextIdx].x * path.pts[i].y);
                }
                if (signedArea < 0.0) {
                    std::reverse(path.pts.begin(), path.pts.end());
                }
            }

            // Side Quads
            size_t numSegments = path.isClosed ? n : (n - 1);
            for (size_t i = 0; i < numSegments; ++i) {
                size_t nextIdx = (i + 1) % n;
                const auto& p1 = path.pts[i];
                const auto& p2 = path.pts[nextIdx];

                // Outward normal in 2D
                double segDx = p2.x - p1.x;
                double segDy = p2.y - p1.y;
                double segLen = std::hypot(segDx, segDy);
                double nxW = 0.0, nyW = 0.0;
                if (segLen > 1e-9) {
                    nxW = segDy / segLen;
                    nyW = -segDx / segLen;
                }

                // Check 2D segment midpoint against all other shapes
                double mx = (p1.x + p2.x) / 2.0;
                double my = (p1.y + p2.y) / 2.0;

                double maxOccludingDepth = 0.0;
                bool isInsideAnotherBase = false;
                for (const auto& other : closedShapes2D) {
                    if (other.shapeIndex == sIdx) continue;
                    if (IsPointInPolygon(mx, my, other.pts)) {
                        isInsideAnotherBase = true;
                        if (other.depth > maxOccludingDepth) {
                            maxOccludingDepth = other.depth;
                        }
                    }
                }

                double zStart = 0.0;
                if (isInsideAnotherBase && maxOccludingDepth > 0.0) {
                    zStart = maxOccludingDepth;
                }

                if (selfDepth > zStart + 1e-4) {
                    // Quad from zStart to selfDepth (exposed portion above any occluding body)
                    std::vector<DxfPoint3D> quad1 = {
                        { p1.x, p1.y, zStart },
                        { p2.x, p2.y, zStart },
                        { p2.x, p2.y, selfDepth },
                        { p1.x, p1.y, selfDepth }
                    };

                    Face3D f1 = BuildFace3D(quad1, nxW, nyW, 0.0);
                    if (f1.isFrontFacing && f1.screenPts.size() == 4) {
                        f1.outlineEdges.push_back({ f1.screenPts[3], f1.screenPts[2], shapeCol, topWidth });
                        if (zStart < 1e-4 && !isInsideAnotherBase) {
                            f1.outlineEdges.push_back({ f1.screenPts[0], f1.screenPts[1], bottomCol, 1 });
                        }
                        f1.outlineEdges.push_back({ f1.screenPts[0], f1.screenPts[3], wxColour(120, 125, 135), 1 });
                        f1.outlineEdges.push_back({ f1.screenPts[1], f1.screenPts[2], wxColour(120, 125, 135), 1 });
                        bShape.sideFaces.push_back(f1);
                        allRenderFaces.push_back(f1);
                    }

                    // Reverse Quad for open paths
                    if (!path.isClosed) {
                        std::vector<DxfPoint3D> quad2 = {
                            { p1.x, p1.y, selfDepth },
                            { p2.x, p2.y, selfDepth },
                            { p2.x, p2.y, zStart },
                            { p1.x, p1.y, zStart }
                        };
                        Face3D f2 = BuildFace3D(quad2, -nxW, -nyW, 0.0);
                        if (f2.isFrontFacing && f2.screenPts.size() == 4) {
                            f2.outlineEdges.push_back({ f2.screenPts[0], f2.screenPts[1], shapeCol, topWidth });
                            if (zStart < 1e-4 && !isInsideAnotherBase) {
                                f2.outlineEdges.push_back({ f2.screenPts[3], f2.screenPts[2], bottomCol, 1 });
                            }
                            f2.outlineEdges.push_back({ f2.screenPts[0], f2.screenPts[3], wxColour(120, 125, 135), 1 });
                            f2.outlineEdges.push_back({ f2.screenPts[1], f2.screenPts[2], wxColour(120, 125, 135), 1 });
                            bShape.sideFaces.push_back(f2);
                            allRenderFaces.push_back(f2);
                        }
                    }
                }
            }

            // Top Cap (+Z normal at Z = selfDepth)
            if (path.isClosed && n >= 3) {
                std::vector<DxfPoint3D> topCap(n);
                for (size_t k = 0; k < n; ++k) {
                    topCap[k] = { path.pts[k].x, path.pts[k].y, selfDepth };
                }
                Face3D fTop = BuildFace3D(topCap, 0.0, 0.0, 1.0);
                if (fTop.isFrontFacing && fTop.screenPts.size() >= 3) {
                    size_t count = fTop.screenPts.size();
                    for (size_t k = 0; k < count; ++k) {
                        size_t nextK = (k + 1) % count;
                        fTop.outlineEdges.push_back({ fTop.screenPts[k], fTop.screenPts[nextK], shapeCol, topWidth });
                    }
                    bShape.topCapFaces.push_back(fTop);
                    allRenderFaces.push_back(fTop);
                }

                // Bottom Cap (-Z normal at Z = 0.0)
                std::vector<DxfPoint3D> bottomCap(n);
                for (size_t k = 0; k < n; ++k) {
                    bottomCap[k] = { path.pts[n - 1 - k].x, path.pts[n - 1 - k].y, 0.0 };
                }
                Face3D fBottom = BuildFace3D(bottomCap, 0.0, 0.0, -1.0);
                if (fBottom.isFrontFacing && fBottom.screenPts.size() >= 3) {
                    size_t count = fBottom.screenPts.size();
                    for (size_t k = 0; k < count; ++k) {
                        size_t nextK = (k + 1) % count;
                        fBottom.outlineEdges.push_back({ fBottom.screenPts[k], fBottom.screenPts[nextK], bottomCol, 1 });
                    }
                    bShape.bottomCapFaces.push_back(fBottom);
                    allRenderFaces.push_back(fBottom);
                }
            }
        }
    }

    // Depth sort front-facing faces back-to-front with Line-of-Sight distance key
    std::sort(allRenderFaces.begin(), allRenderFaces.end(), [](const Face3D& a, const Face3D& b) {
        if (std::abs(a.sortKey - b.sortKey) > 1e-4) {
            return a.sortKey < b.sortKey;
        }
        if (std::abs(a.avgZView - b.avgZView) > 1e-3) {
            return a.avgZView < b.avgZView;
        }
        if (std::abs(a.maxZView - b.maxZView) > 1e-3) {
            return a.maxZView < b.maxZView;
        }
        return a.minZView < b.minZView;
    });

    // Render solid faces back-to-front with metallic CAD shading
    const wxColour baseGray(195, 200, 208);

    for (const auto& face : allRenderFaces) {
        // World-space diffuse lighting for crisp, rich CAD surface tones
        double dot = face.nxWorld * wlx + face.nyWorld * wly + face.nzWorld * wlz;
        double diffuse = std::max(0.0, dot);

        // Transform normal to view space for specular highlights
        double nx1 = face.nxWorld * cosY + face.nzWorld * sinY;
        double ny1 = face.nyWorld;
        double nz1 = -face.nxWorld * sinY + face.nzWorld * cosY;

        double nx2 = nx1;
        double ny2 = ny1 * cosX - nz1 * sinX;
        double nz2 = ny1 * sinX + nz1 * cosX;

        // Specular highlight
        double spec = 0.0;
        if (diffuse > 0.0) {
            double hx = 0.4082, hy = 0.4082, hz = 1.8165;
            double hLen = std::sqrt(hx*hx + hy*hy + hz*hz);
            if (hLen > 1e-9) {
                double NdotH = std::max(0.0, (nx2 * hx + ny2 * hy + nz2 * hz) / hLen);
                spec = std::pow(NdotH, 24) * 0.15;
            }
        }

        double ambient = 0.32;
        double intensity = std::min(1.0, ambient + 0.58 * diffuse);

        int r = std::max(0, std::min(255, (int)(baseGray.Red() * intensity + spec * 255)));
        int g = std::max(0, std::min(255, (int)(baseGray.Green() * intensity + spec * 255)));
        int b = std::max(0, std::min(255, (int)(baseGray.Blue() * intensity + spec * 255)));

        wxColour faceColour(r, g, b);
        dc.SetPen(wxPen(faceColour, 1, wxPENSTYLE_SOLID));
        dc.SetBrush(wxBrush(faceColour, wxBRUSHSTYLE_SOLID));
        dc.DrawPolygon((int)face.screenPts.size(), face.screenPts.data());

        // Render face outline edges immediately over the solid polygon
        for (const auto& edge : face.outlineEdges) {
            dc.SetPen(wxPen(edge.color, edge.penWidth, wxPENSTYLE_SOLID));
            dc.DrawLine(edge.p1, edge.p2);
        }
    }
}

void BendiCAMFrame::OnTimerTrigger(wxTimerEvent& event)
{
}

void BendiCAMFrame::UpdateWindowTitle()
{
    wxString title;
    if (!m_loadedFileName.IsEmpty()) {
        title = m_loadedFileName;
    } else if (!m_currentDxfPath.empty()) {
        wxFileName fn(wxString::FromUTF8(m_currentDxfPath.c_str()));
        title = fn.GetFullName();
    } else {
        title = _T("drawing.dxf");
    }

    if (m_isDirty) {
        title += _T(" *");
    }
    title += _T(" - BendiCAM");
    SetTitle(title);
}

void BendiCAMFrame::MarkDirty()
{
    if (!m_isDirty) {
        m_isDirty = true;
        UpdateWindowTitle();
    }
}

void BendiCAMFrame::MarkClean()
{
    m_isDirty = false;
    UpdateWindowTitle();
}

void BendiCAMFrame::OnToolOrMaterialSettingChange(wxCommandEvent& event)
{
    MarkDirty();
    if (PanelDrawing) PanelDrawing->Refresh();
}

void BendiCAMFrame::AutoCreatePartsFromDxf()
{
    if (!m_parts.empty() || m_dxfModel.entities.empty()) return;

    double connTol = 0.1;
    if (TextCtrlConnTolerance) TextCtrlConnTolerance->GetValue().ToDouble(&connTol);
    bool closeCoinciding = CheckBoxClosePolylines ? CheckBoxClosePolylines->IsChecked() : true;

    double defaultDepth = 5.0;
    if (TextCtrlDepth) TextCtrlDepth->GetValue().ToDouble(&defaultDepth);

    std::set<size_t> assignedIndices;
    size_t numEntities = m_dxfModel.entities.size();

    for (size_t i = 0; i < numEntities; ++i) {
        if (assignedIndices.count(i)) continue;

        std::set<size_t> connected = m_dxfModel.findConnectedEntities(i, connTol, closeCoinciding);
        if (connected.empty()) continue;

        CamPart part;
        part.id = m_nextPartId++;

        CamShape shape;
        shape.shapeId = 1;
        shape.depth = defaultDepth;
        for (size_t idx : connected) {
            shape.entityIndices.insert(idx);
            assignedIndices.insert(idx);
        }

        part.shapes.push_back(shape);
        part.name = wxString::Format(_("Part %d (%zu shape(s))"), part.id, part.shapes.size()).ToStdString();
        m_parts.push_back(part);
    }

    RebuildPartsTree();
    UpdatePartButtonStates();
}

bool BendiCAMFrame::ExportGCodeToFile(const wxString& filePath)
{
    if (m_parts.empty()) {
        AutoCreatePartsFromDxf();
    }

    if (m_parts.empty()) {
        TextCtrlStatus->AppendText(_("No parts defined or auto-detected. Unable to generate G-Code.\n"));
        return false;
    }

    GenerateGCode(filePath);
    return true;
}

void BendiCAMFrame::OnExportGCode(wxCommandEvent& event)
{
    if (m_canvasMode != CanvasInteractionMode::NORMAL) {
        wxMessageBox(_("Please confirm or cancel (Esc) the current operation before exporting G-Code."),
                     _("Export G-Code"), wxOK | wxICON_INFORMATION, this);
        return;
    }

    if (m_parts.empty()) {
        AutoCreatePartsFromDxf();
    }

    if (m_parts.empty()) {
        wxMessageBox(_("No parts defined. Please create parts before exporting G-Code."), _("Export G-Code"), wxOK | wxICON_INFORMATION, this);
        return;
    }

    wxString defaultName = _T("output.cnc");
    if (!m_currentProjectPath.empty()) {
        wxFileName fn(wxString::FromUTF8(m_currentProjectPath.c_str()));
        defaultName = fn.GetName() + _T(".cnc");
    } else if (!m_currentDxfPath.empty()) {
        wxFileName fn(wxString::FromUTF8(m_currentDxfPath.c_str()));
        defaultName = fn.GetName() + _T(".cnc");
    }

    wxFileDialog saveFileDialog(this, _("Export EdingCNC G-Code"), "", defaultName,
                                _("CNC Files (*.cnc)|*.cnc|GCode Files (*.gcode;*.nc)|*.gcode;*.nc|All Files (*.*)|*.*"),
                                wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

    if (saveFileDialog.ShowModal() == wxID_CANCEL)
        return;

    ExportGCodeToFile(saveFileDialog.GetPath());
}

void BendiCAMFrame::GenerateGCode(const wxString& filePath)
{
    std::ofstream out(filePath.ToStdString());
    if (!out.is_open()) {
        TextCtrlStatus->AppendText(wxString::Format(_("Failed to open G-code output file: %s\n"), filePath));
        return;
    }

    double diameter = 2.0, rpm = 12000.0, feedXY = 500.0, feedZ = 250.0, stepdown = 1.0, stepover = 70.0, rampAngle = 20.0;
    double topHeight = 10.0, safeZ = 10.0;
    double bossMargin = 20.0, overcut = 30.0;

    if (TextCtrlToolDiameter) TextCtrlToolDiameter->GetValue().ToDouble(&diameter);
    if (TextCtrlToolRPM) TextCtrlToolRPM->GetValue().ToDouble(&rpm);
    if (TextCtrlToolFeedXY) TextCtrlToolFeedXY->GetValue().ToDouble(&feedXY);
    if (TextCtrlToolFeedZ) TextCtrlToolFeedZ->GetValue().ToDouble(&feedZ);
    if (TextCtrlToolStepdown) TextCtrlToolStepdown->GetValue().ToDouble(&stepdown);
    if (TextCtrlToolStepover) TextCtrlToolStepover->GetValue().ToDouble(&stepover);
    if (TextCtrlToolRampAngle) TextCtrlToolRampAngle->GetValue().ToDouble(&rampAngle);
    if (TextCtrlToolBossMargin) TextCtrlToolBossMargin->GetValue().ToDouble(&bossMargin);
    if (TextCtrlToolOvercut) TextCtrlToolOvercut->GetValue().ToDouble(&overcut);
    if (TextCtrlMatTopHeight) TextCtrlMatTopHeight->GetValue().ToDouble(&topHeight);
    if (TextCtrlSafeZ) TextCtrlSafeZ->GetValue().ToDouble(&safeZ);

    double retractZ = topHeight + safeZ;
    char buf[512];

    std::vector<std::string> allHeaderWarnings;
    for (const auto& part : m_parts) {
        auto valRes = validatePartHierarchy(m_dxfModel, part.shapes, topHeight);
        if (valRes.hasViolation) {
            for (const auto& warnMsg : valRes.warnings) {
                allHeaderWarnings.push_back(warnMsg);
                TextCtrlStatus->AppendText(wxString::Format(_("Warning: %s\n"), wxString::FromUTF8(warnMsg.c_str())));
                std::cerr << "Warning: " << warnMsg << std::endl;
            }
        }
    }

    // Header
    out << "( BendiCAM EdingCNC G-Code Export )\n";
    wxFileName fnDxf(wxString::FromUTF8(m_currentDxfPath.c_str()));
    out << "( Source Drawing: " << fnDxf.GetFullName().ToStdString() << " )\n";
    snprintf(buf, sizeof(buf), "( Tool Diameter: %.3f mm )\n", diameter); out << buf;
    snprintf(buf, sizeof(buf), "( Spindle RPM: %.3f min^-1 )\n", rpm); out << buf;
    snprintf(buf, sizeof(buf), "( Feed XY: %.3f mm/min )\n", feedXY); out << buf;
    snprintf(buf, sizeof(buf), "( Feed Z: %.3f mm/min )\n", feedZ); out << buf;
    snprintf(buf, sizeof(buf), "( Stepdown: %.3f mm )\n", stepdown); out << buf;
    snprintf(buf, sizeof(buf), "( Stepover: %.3f %% )\n", stepover); out << buf;
    snprintf(buf, sizeof(buf), "( Boss Margin: %.3f %% )\n", bossMargin); out << buf;
    snprintf(buf, sizeof(buf), "( Ramp Angle: %.3f deg )\n", rampAngle); out << buf;
    snprintf(buf, sizeof(buf), "( Material Top Height: %.3f mm )\n", topHeight); out << buf;
    snprintf(buf, sizeof(buf), "( Safe Z: %.3f mm )\n", safeZ); out << buf;
    snprintf(buf, sizeof(buf), "( Workpiece Zero / WCS Origin: CAD X = %.3f mm, CAD Y = %.3f mm )\n",
             m_machiningZero.x, m_machiningZero.y); out << buf;

    for (const auto& wMsg : allHeaderWarnings) {
        out << "( WARNING: Containment hierarchy violation detected - " << wMsg << " )\n";
    }

    out << "%\n";
    out << "G21 ( Metric units )\n";
    out << "G90 ( Absolute positioning )\n";
    out << "G17 ( XY plane )\n";
    out << "G94 ( Feed rate per minute )\n";
    out << "G40 ( Cancel cutter compensation )\n";
    out << "G49 ( Cancel tool length offset )\n";
    out << "G80 ( Cancel canned cycles )\n\n";

    snprintf(buf, sizeof(buf), "T1 M6 ( Select Tool 1 )\n"); out << buf;
    snprintf(buf, sizeof(buf), "S%.0f M3 ( Spindle ON CW )\n", rpm); out << buf;
    out << "G04 P1.0 ( Pause 1s for spindle spin-up )\n\n";

    snprintf(buf, sizeof(buf), "G0 Z%.3f\n\n", retractZ); out << buf;

    DxfPoint currentToolPos(0, 0);
    bool isRetracted = true;

    for (const auto& part : m_parts) {
        out << "( --- Part " << part.id << ": " << part.name << " --- )\n";

        auto allShapePaths = computeAllPartShapePaths(m_dxfModel, part, diameter, overcut);
        auto levels = computePartMachiningLevels(m_dxfModel, part);

        for (const auto& level : levels) {
            auto machPaths = computeMachiningLevelPaths(m_dxfModel, part, level, allShapePaths);
            auto passes = generateLevelMultiPassToolpaths(
                m_dxfModel, part, machPaths, diameter, bossMargin, overcut, stepover,
                stepdown, rampAngle, feedXY, feedZ, safeZ, topHeight);

            if (passes.empty()) continue;

            snprintf(buf, sizeof(buf), "( Level %d: Depth = %.3f mm, %zu pass(es) )\n",
                     level.levelIndex, machPaths.depth, passes.size());
            out << buf;

            for (size_t pIdx = 0; pIdx < passes.size(); ++pIdx) {
                snprintf(buf, sizeof(buf), "( Level %d Pass %zu/%zu at Z = %.3f mm )\n",
                         level.levelIndex, pIdx + 1, passes.size(), passes[pIdx].floorZ);
                out << buf;
                emitConnectedToolpathGCode(out, passes[pIdx], safeZ, currentToolPos, isRetracted, m_machiningZero);
            }
        }

        auto cutoutPaths = generateOuterCutoutPaths(m_dxfModel, part.shapes, diameter);
        if (!cutoutPaths.empty()) {
            double targetProfileZ = 0.0;
            auto cutoutPasses = generateOuterCutoutMultiPassToolpaths(
                cutoutPaths, diameter, stepdown, rampAngle, feedXY, feedZ, safeZ, topHeight, targetProfileZ);

            if (!cutoutPasses.empty()) {
                snprintf(buf, sizeof(buf), "( Outer Profile Contour Milling around Part down to Z = %.3f mm, %zu pass(es) )\n",
                         targetProfileZ, cutoutPasses.size());
                out << buf;

                for (size_t pIdx = 0; pIdx < cutoutPasses.size(); ++pIdx) {
                    snprintf(buf, sizeof(buf), "( Profile Pass %zu/%zu at Z = %.3f mm )\n",
                             pIdx + 1, cutoutPasses.size(), cutoutPasses[pIdx].floorZ);
                    out << buf;
                    emitConnectedToolpathGCode(out, cutoutPasses[pIdx], safeZ, currentToolPos, isRetracted, m_machiningZero);
                }
            }
        }

        isRetracted = true;
    }

    out << "\n( End of Job )\n";
    out << "M5 ( Spindle OFF )\n";
    snprintf(buf, sizeof(buf), "G0 Z%.3f ( Retract to Safe Z )\n", retractZ); out << buf;
    out << "M30 ( Program End )\n";
    out << "%\n";

    out.close();
    TextCtrlStatus->AppendText(wxString::Format(_("Exported EdingCNC G-code: %s\n"), filePath));
}

void BendiCAMFrame::OnQuit(wxCloseEvent& event)
{
    Close(false);
}

void BendiCAMFrame::OnClose(wxCloseEvent& event)
{
    if (m_isDirty) {
        int res = wxMessageBox(_("The project has unsaved changes. Do you want to save them before closing?"),
                               _("Unsaved Changes"),
                               wxYES_NO | wxCANCEL | wxICON_QUESTION, this);
        if (res == wxYES) {
            wxCommandEvent dummyEvt;
            OnSaveProject(dummyEvt);
            if (m_isDirty) {
                if (event.CanVeto()) event.Veto();
                return;
            }
        } else if (res == wxCANCEL) {
            if (event.CanVeto()) event.Veto();
            return;
        }
    }
    Destroy();
}

