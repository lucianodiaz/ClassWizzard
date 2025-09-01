#include "imgui.h"
#include "imgui-SFML.h"
#include "TemplatesClasses.h"
#include <filesystem>
#include <fstream>
#include <regex>
#include <SFML/Graphics.hpp>
#include <exception>
#include <sstream>
#include <unordered_set>
#include <random>
#include <iomanip>
#include "resource.h"   
#include <windows.h>  
namespace fs = std::filesystem;

static std::string ReplaceAll(std::string s,
    const std::unordered_map<std::string, std::string>& vars)
{
    for (auto& [k, v] : vars) {
        s = std::regex_replace(s, std::regex("<" + k + ">"), v);
    }
    return s;
}

static bool IsValidClassName(const std::string& n) {
    return std::regex_match(n, std::regex("^[A-Za-z][A-Za-z0-9_]*$"));
}

static std::string ReadAll(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return {};
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

static bool WriteAll(const fs::path& p, const std::string& data) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f << data;
    return true;
}

static std::string ToBackslashes(std::string s) {
    for (auto& ch : s) if (ch == '/') ch = '\\';
    return s;
}

static std::string Trim(const std::string& s) {
    auto b = s.find_first_not_of(" \t\r\n");
    auto e = s.find_last_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    return s.substr(b, e - b + 1);
}

static std::string NewGuid() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    static std::uniform_int_distribution<uint64_t> dis;

    auto rnd64 = []() { return dis(gen); };
    uint64_t a = rnd64();
    uint64_t b = rnd64();
    std::ostringstream oss;
    oss << '{'
        << std::hex << std::setfill('0')
        << std::setw(8) << (uint32_t)(a >> 32) << '-'
        << std::setw(4) << (uint16_t)((a >> 16) & 0xFFFF) << '-'
        << std::setw(4) << (uint16_t)(a & 0xFFFF) << '-'
        << std::setw(4) << (uint16_t)(b >> 48) << '-'
        << std::setw(12) << (uint64_t)(b & 0xFFFFFFFFFFFFULL)
        << '}';
    return oss.str();
}

static bool PathAlreadyListed(const std::string& content,
    const std::string& tagName,
    const std::string& incPathNormalized) {
    // Case-insensitive regex with support for single/double quotes and flexible attribute order
    std::regex rgx("<" + tagName + R"(\s+[^>]*Include\s*=\s*["']([^"']+)["']\s*[^>]*>)", std::regex::icase);
    std::sregex_iterator it(content.begin(), content.end(), rgx);
    std::sregex_iterator end;

    for (; it != end; ++it) {
        std::string matchedPath = ToBackslashes((*it)[1].str());
        if (matchedPath == incPathNormalized) {
            return true;
        }
    }
    return false;
}


static size_t FindProjectClose(const std::string& content) {
    return content.rfind("</Project>");
}

static bool InsertIntoItemGroup(std::string& content,
    const std::string& tagName,
    const std::string& lineToInsert)
{
    size_t pos = 0, bestStart = std::string::npos, bestEnd = std::string::npos;
    while (true) {
        size_t grpStart = content.find("<ItemGroup", pos);
        if (grpStart == std::string::npos) break;
        size_t grpOpenEnd = content.find('>', grpStart);
        if (grpOpenEnd == std::string::npos) break;
        size_t grpEnd = content.find("</ItemGroup>", grpOpenEnd);
        if (grpEnd == std::string::npos) break;

        std::string view = content.substr(grpOpenEnd + 1, grpEnd - (grpOpenEnd + 1));
        if (view.find("<" + tagName) != std::string::npos) {
            bestStart = grpOpenEnd + 1;
            bestEnd = grpEnd;
        }
        pos = grpEnd + 12;
    }

    if (bestEnd != std::string::npos) {
        content.insert(bestEnd, "    " + lineToInsert + "\n");
        return true;
    }

    size_t projClose = FindProjectClose(content);
    if (projClose == std::string::npos) return false;

    std::string block;
    block += "  <ItemGroup>\n";
    block += "    " + lineToInsert + "\n";
    block += "  </ItemGroup>\n";
    content.insert(projClose, block);
    return true;
}

static bool EnsureFilterNode(std::string& filtersXml, const std::string& filterName) {
    std::regex rgx(R"(<Filter\s+Include=")" + filterName + R"(")");
    if (std::regex_search(filtersXml, rgx)) return true;

    size_t projClose = filtersXml.rfind("</Project>");
    if (projClose == std::string::npos) return false;

    std::string guid = NewGuid();
    std::string block;
    block += "  <ItemGroup>\n";
    block += "    <Filter Include=\"" + filterName + "\">\n";
    block += "      <UniqueIdentifier>" + guid + "</UniqueIdentifier>\n";
    block += "    </Filter>\n";
    block += "  </ItemGroup>\n";

    filtersXml.insert(projClose, block);
    return true;
}

static bool PathAlreadyListedInFilters(const std::string& content,
    const std::string& tagName,
    const std::string& incPathNormalized) {
    // Case-insensitive regex with support for single/double quotes and flexible attribute order
    std::regex rgx("<" + tagName + R"(\s+[^>]*Include\s*=\s*["']([^"']+)["']\s*[^>]*>)", std::regex::icase);
    std::sregex_iterator it(content.begin(), content.end(), rgx);
    std::sregex_iterator end;

    for (; it != end; ++it) {
        std::string matchedPath = ToBackslashes((*it)[1].str());
        if (matchedPath == incPathNormalized) {
            return true;
        }
    }
    return false;
}

static bool InsertIntoFiltersItemGroup(std::string& content,
    const std::string& tagName,
    const std::string& lineToInsert)
{

    size_t pos = 0, bestEnd = std::string::npos;
    while (true) {
        size_t grpStart = content.find("<ItemGroup", pos);
        if (grpStart == std::string::npos) break;
        size_t grpOpenEnd = content.find('>', grpStart);
        if (grpOpenEnd == std::string::npos) break;
        size_t grpEnd = content.find("</ItemGroup>", grpOpenEnd);
        if (grpEnd == std::string::npos) break;

        std::string view = content.substr(grpOpenEnd + 1, grpEnd - (grpOpenEnd + 1));
        if (view.find("<" + tagName) != std::string::npos) {
            bestEnd = grpEnd;
        }
        pos = grpEnd + 12;
    }

    if (bestEnd != std::string::npos) {
        content.insert(bestEnd, "    " + lineToInsert + "\n");
        return true;
    }

    size_t projClose = content.rfind("</Project>");
    if (projClose == std::string::npos) return false;

    std::string block;
    block += "  <ItemGroup>\n";
    block += "    " + lineToInsert + "\n";
    block += "  </ItemGroup>\n";
    content.insert(projClose, block);
    return true;
}

static bool UpdateVcxproj(const fs::path& vcxprojPath,
    const fs::path& projectRoot,
    const fs::path& headerAbs,
    const fs::path& sourceAbs,
    std::string& outMsg)
{
    if (!fs::exists(vcxprojPath)) { outMsg = "vcxproj not found: " + vcxprojPath.string(); return false; }

    std::string xml = ReadAll(vcxprojPath);
    if (xml.empty()) { outMsg = "Cannot read vcxproj: " + vcxprojPath.string(); return false; }

    fs::path baseDir = projectRoot.empty() ? vcxprojPath.parent_path() : projectRoot;
    auto relOrSame = [&](const fs::path& p) -> fs::path {
        std::error_code ec;
        fs::path rel = fs::relative(p, baseDir, ec);
        if (ec) return p;
        return rel;
        };

    std::string relHeader = ToBackslashes(relOrSame(headerAbs).generic_string());
    std::string relSource = sourceAbs.empty() ? "" : ToBackslashes(relOrSame(sourceAbs).generic_string());

    bool modified = false;
    if (!relHeader.empty() && !PathAlreadyListed(xml, "ClInclude", relHeader)) {
        std::string line = R"(<ClInclude Include=")" + relHeader + R"("/>)";
        if (!InsertIntoItemGroup(xml, "ClInclude", line)) { outMsg = "Failed to insert <ClInclude>."; return false; }
        modified = true;
    }
    if (!relSource.empty() && !PathAlreadyListed(xml, "ClCompile", relSource)) {
        std::string line = R"(<ClCompile Include=")" + relSource + R"("/>)";
        if (!InsertIntoItemGroup(xml, "ClCompile", line)) { outMsg = "Failed to insert <ClCompile>."; return false; }
        modified = true;
    }

    if (modified) {
        if (!WriteAll(vcxprojPath, xml)) { outMsg = "Cannot write updated vcxproj."; return false; }
        outMsg = "vcxproj updated.\n  + " + relHeader + (relSource.empty() ? "" : ("\n  + " + relSource));
    }
    else {
        outMsg = "vcxproj already contained the entries.";
    }
    return true;
}

static bool UpdateVcxprojFilters(const fs::path& vcxprojPath,
    const fs::path& projectRoot,
    const fs::path& headerAbs,
    const fs::path& sourceAbs,
    std::string& outMsg)
{
    fs::path filtersPath = vcxprojPath;
    filtersPath += ".filters";

    std::string xml;
    bool existed = fs::exists(filtersPath);
    if (existed) {
        xml = ReadAll(filtersPath);
    }
    if (xml.empty()) {
        xml =
            R"(<?xml version="1.0" encoding="utf-8"?>
<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
</Project>
)";
    }

    if (!EnsureFilterNode(xml, "Header Files")) {
        outMsg = "Failed to ensure Header Files filter.";
        return false;
    }
    if (!EnsureFilterNode(xml, "Source Files")) {
        outMsg = "Failed to ensure Source Files filter.";
        return false;
    }

    fs::path baseDir = projectRoot.empty() ? vcxprojPath.parent_path() : projectRoot;
    auto relOrSame = [&](const fs::path& p) -> fs::path {
        std::error_code ec;
        fs::path rel = fs::relative(p, baseDir, ec);
        if (ec) return p;
        return rel;
        };

    std::string relHeader = headerAbs.empty() ? "" : ToBackslashes(relOrSame(headerAbs).generic_string());
    std::string relSource = sourceAbs.empty() ? "" : ToBackslashes(relOrSame(sourceAbs).generic_string());

    bool modified = false;

    if (!relHeader.empty() && !PathAlreadyListedInFilters(xml, "ClInclude", relHeader)) {
        std::string line;
        line += R"(<ClInclude Include=")" + relHeader + R"(">)" "\n";
        line += "      <Filter>Header Files</Filter>\n";
        line += "    </ClInclude>";
        if (!InsertIntoFiltersItemGroup(xml, "ClInclude", line)) { outMsg = "Failed to insert ClInclude in .filters."; return false; }
        modified = true;
    }

    if (!relSource.empty() && !PathAlreadyListedInFilters(xml, "ClCompile", relSource)) {
        std::string line;
        line += R"(<ClCompile Include=")" + relSource + R"(">)" "\n";
        line += "      <Filter>Source Files</Filter>\n";
        line += "    </ClCompile>";
        if (!InsertIntoFiltersItemGroup(xml, "ClCompile", line)) { outMsg = "Failed to insert ClCompile in .filters."; return false; }
        modified = true;
    }

    if (modified) {
        if (!WriteAll(filtersPath, xml)) { outMsg = "Cannot write updated .filters."; return false; }
        outMsg = std::string(existed ? "vcxproj.filters updated." : "vcxproj.filters created and updated.");
    }
    else {
        outMsg = "vcxproj.filters already contained the entries.";
    }
    return true;
}


static fs::path FindVcxproj(const fs::path& startDir) {
    fs::path cur = startDir;
    while (!cur.empty()) {
        for (auto& entry : fs::directory_iterator(cur)) {
            if (entry.is_regular_file() && entry.path().extension() == ".vcxproj") {
                return entry.path();
            }
        }
        if (cur == cur.root_path()) break;
        cur = cur.parent_path();
    }
    return {};
}


struct CreateParams {
    std::string className;
    std::string base;
    std::string headerDir;
    std::string sourceDir;
    std::string nameSpace;
    bool separatedFolders{ false };
    std::string headerSuffix;
    std::string sourceSuffix;
    fs::path vcxprojPath;
    fs::path projectRoot;
};

static bool CreateClassFiles(const CreateParams& p, std::string& outMsg, std::string& outVcxMsg, std::string& outFiltersMsg) {
    if (!IsValidClassName(p.className)) { outMsg = "Invalid class name. use [A-Za-z][A-Za-z0-9_]*"; return false; }
    if (classTemplates.find(p.base) == classTemplates.end()) { outMsg = "Base not supported: " + p.base; return false; }

    const auto& vec = classTemplates.at(p.base);

    fs::path hdrDir = p.separatedFolders ? fs::path(p.headerDir) : fs::path(p.sourceDir);
    fs::path srcDir = fs::path(p.sourceDir);

    std::error_code ec;
    fs::create_directories(hdrDir, ec);
    fs::create_directories(srcDir, ec);

    const std::string headerFileName = p.className + p.headerSuffix + ".h";
    const std::string sourceFileName = p.className + p.sourceSuffix + ".cpp";
    fs::path headerPath = hdrDir / headerFileName;
    fs::path sourcePath = srcDir / sourceFileName;

    if (fs::exists(headerPath)) { outMsg = "header already exist: " + headerPath.string(); return false; }
    bool hasSource = (vec.size() >= 2);
    if (hasSource && fs::exists(sourcePath)) { outMsg = "source already exist: " + sourcePath.string(); return false; }

    const std::string nsOpen = p.nameSpace.empty() ? "" : ("namespace " + p.nameSpace + " {\n");
    const std::string nsClose = p.nameSpace.empty() ? "" : "}\n";
    std::unordered_map<std::string, std::string> repl = {
        {"CLASS_NAME", p.className},
        {"BASE", p.base},
        {"HEADER_FILE", headerFileName},
        {"NAMESPACE_OPEN", nsOpen},
        {"NAMESPACE_CLOSE", nsClose},
        {"YOUR COMPONENT", ""}
    };

    {
        std::string headerCode = ReplaceAll(vec[0], repl);
        std::ofstream oh(headerPath);
        if (!oh) { outMsg = "Can't open to write: " + headerPath.string(); return false; }
        oh << headerCode;
    }

    if (hasSource) {
        std::string sourceCode = ReplaceAll(vec[1], repl);
        std::ofstream oc(sourcePath);
        if (!oc) { outMsg = "Can't open to write: " + sourcePath.string(); return false; }
        oc << sourceCode;
    }

    outVcxMsg.clear();
    outFiltersMsg.clear();

    if (!p.vcxprojPath.empty()) {
        // .vcxproj
        if (!UpdateVcxproj(p.vcxprojPath, p.projectRoot,
            fs::absolute(headerPath),
            hasSource ? fs::absolute(sourcePath) : fs::path{},
            outVcxMsg)) {
            outVcxMsg = "vcxproj update failed: " + outVcxMsg;
        }
        else {
            // .filters
            std::string filtersMsg;
            if (!UpdateVcxprojFilters(p.vcxprojPath, p.projectRoot,
                fs::absolute(headerPath),
                hasSource ? fs::absolute(sourcePath) : fs::path{},
                filtersMsg)) {
                outFiltersMsg = "filters update failed: " + filtersMsg;
            }
            else {
                outFiltersMsg = filtersMsg;
            }
        }
    }

    outMsg = "Created:\n  " + headerPath.string() + (hasSource ? ("\n  " + sourcePath.string()) : "");
    return true;
}


void SetIconToTittleBar(HICON hIcon, sf::RenderWindow& window)
{
    if (hIcon)
    {
        ICONINFO iconInfo;
        BITMAP bmp;
        GetIconInfo(hIcon, &iconInfo);
        GetObject(iconInfo.hbmColor, sizeof(bmp), &bmp);

        // Extraer los píxeles del HICON para pasarlos a SFML
        HDC hdc = GetDC(NULL);
        HDC hdcMem = CreateCompatibleDC(hdc);
        HBITMAP hBitmap = CreateCompatibleBitmap(hdc, bmp.bmWidth, bmp.bmHeight);
        HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hBitmap);

        DrawIconEx(hdcMem, 0, 0, hIcon, bmp.bmWidth, bmp.bmHeight, 0, NULL, DI_NORMAL);

        BITMAPINFO bmi;
        ZeroMemory(&bmi, sizeof(bmi));
        bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
        bmi.bmiHeader.biWidth = bmp.bmWidth;
        bmi.bmiHeader.biHeight = -bmp.bmHeight; // invertido para que no salga al revés
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        std::vector<sf::Uint8> pixels(bmp.bmWidth * bmp.bmHeight * 4);
        GetDIBits(hdcMem, hBitmap, 0, bmp.bmHeight, pixels.data(), &bmi, DIB_RGB_COLORS);
        for (std::size_t i = 0; i + 3 < pixels.size(); i += 4) {
            std::swap(pixels[i + 0], pixels[i + 2]); // B <-> R  (BGRA -> RGBA)
        }
        // Aplicar icono a la ventana SFML
        sf::Image icon;
        icon.create(bmp.bmWidth, bmp.bmHeight, pixels.data());
        window.setIcon(bmp.bmWidth, bmp.bmHeight, icon.getPixelsPtr());

        // Liberar
        SelectObject(hdcMem, hOld);
        DeleteObject(hBitmap);
        DeleteDC(hdcMem);
        ReleaseDC(NULL, hdc);
        DestroyIcon(hIcon);
    }
}

int main()
{
    HICON hIcon = (HICON)LoadImage(
        GetModuleHandle(NULL),
        MAKEINTRESOURCE(IDI_ICON1),
        IMAGE_ICON,
        32, 32,
        LR_DEFAULTCOLOR
    );

    sf::RenderWindow window(sf::VideoMode({ 1280, 560 }), "Class Wizard", sf::Style::Titlebar | sf::Style::Close);
    if (!ImGui::SFML::Init(window)) std::runtime_error("Window cannot be initialized");
	SetIconToTittleBar(hIcon, window);
	window.setIcon(0, 0, nullptr);
    static char className[128] = "";
    static int baseIndex = 0;
    static const char* bases[] = { "Actor", "IComponent", "System", "UserWidget","IScene","ISceneTransition" };

    static char headerOutDir[256] = "include";
    static char sourceOutDir[256] = "src";
    static char nameSpace[128] = "";
    static bool useSeparatedFolder = false;
    static char headerSuffix[32] = "";
    static char sourceSuffix[32] = "";

    static std::string resultMsg;
    static std::string vcxResultMsg;
    static std::string filtersResultMsg;
    static bool showResultPopup = false;

    sf::Clock deltaClock;
    bool opened = true;

    fs::path detectedProj = FindVcxproj(fs::current_path());

    while (window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event))
        {
            ImGui::SFML::ProcessEvent(window, event);
            if (event.type == sf::Event::Closed) window.close();
        }

        sf::Vector2u windowSize = window.getSize();
        float sfmlWindowWidth = static_cast<float>(windowSize.x);
        float sfmlWindowHeight = static_cast<float>(windowSize.y);

        ImGui::SFML::Update(window, deltaClock.restart());
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2(sfmlWindowWidth, sfmlWindowHeight);

        ImGui::Begin("Class Creator", &opened,
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoTitleBar );

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(sfmlWindowWidth, sfmlWindowHeight));
        ImGui::SetWindowFontScale(1.8f);

        ImGui::InputText("Class Name", className, IM_ARRAYSIZE(className));
        ImGui::Combo("Base", &baseIndex, bases, IM_ARRAYSIZE(bases));

        if (bases[baseIndex] != std::string("IComponent")) {
            ImGui::Checkbox("Use separated Folder", &useSeparatedFolder);
        }

        if (useSeparatedFolder && bases[baseIndex] != std::string("IComponent")) {
            ImGui::InputText("Header Output Dir", headerOutDir, IM_ARRAYSIZE(headerOutDir));
            ImGui::InputText("Source Output Dir", sourceOutDir, IM_ARRAYSIZE(sourceOutDir));
        }
        else {
            ImGui::InputText("Output Dir", sourceOutDir, IM_ARRAYSIZE(sourceOutDir));
        }

        ImGui::InputText("Namespace (optional)", nameSpace, IM_ARRAYSIZE(nameSpace));

        ImGui::Separator();
        if (!detectedProj.empty()) {
            ImGui::Text("Detected vcxproj:");
            ImGui::TextWrapped("%s", detectedProj.string().c_str());
        }
        else {
            ImGui::TextWrapped("No .vcxproj detected. Place the wizard inside the project tree or above.");
        }
        ImGui::Separator();

        if (ImGui::Button("Create Class")) {
            CreateParams params;
            params.className = className;
            params.base = bases[baseIndex];
            params.separatedFolders = useSeparatedFolder;
            params.nameSpace = nameSpace;
            params.headerSuffix = headerSuffix;
            params.sourceSuffix = sourceSuffix;

            if (useSeparatedFolder && std::string(bases[baseIndex]) != "IComponent") {
                params.headerDir = headerOutDir;
                params.sourceDir = sourceOutDir;
            }
            else {
                params.headerDir = sourceOutDir;
                params.sourceDir = sourceOutDir;
            }

            if (!detectedProj.empty()) {
                params.vcxprojPath = detectedProj;
                params.projectRoot = detectedProj.parent_path();
            }
            else {
                params.vcxprojPath.clear();
                params.projectRoot.clear();
            }

            bool ok = CreateClassFiles(params, resultMsg, vcxResultMsg, filtersResultMsg);
            (void)ok;

            ImGui::OpenPopup("ClassWizardResult");
            showResultPopup = true;
        }

        if (showResultPopup &&
            ImGui::BeginPopupModal("ClassWizardResult", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::SetWindowFontScale(1.7f);
            ImGui::Text("%s", resultMsg.c_str());
            if (!vcxResultMsg.empty()) { ImGui::Separator(); ImGui::TextWrapped("%s", vcxResultMsg.c_str()); }
            if (!filtersResultMsg.empty()) { ImGui::Separator(); ImGui::TextWrapped("%s", filtersResultMsg.c_str()); }
            ImGui::Separator();
            ImGui::Text("if the project already open in VisualStudio: ");
            ImGui::Text("Project -> Reload Project (or reopen solution) to see files in filter");

            if (ImGui::Button("OK", ImVec2(120, 0))) { ImGui::CloseCurrentPopup(); showResultPopup = false; }
            ImGui::EndPopup();
        }

        ImGui::End();
        window.clear();
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    return 0;
}
