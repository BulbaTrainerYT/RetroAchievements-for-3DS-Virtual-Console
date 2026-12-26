#include <CTRPluginFramework.hpp>
#include <string>
#include <vector>
#include <map>
#include <cstring>

using namespace CTRPluginFramework;

// Config
static const std::string CONFIG_PATH = "sd:/_nds/ra_vc.cfg";
static std::string g_username = "";
static std::string g_password = "";
static bool g_configLoaded = false;

// Memory research state
static u32 g_ramBase = 0;          // User-set base of emulated system RAM
static u32 g_watchAddress = 0;     // Address to watch for demo unlock
static u32 g_watchValue = 0;       // Value that triggers demo unlock
static bool g_watchArmed = false;
static bool g_demoUnlocked = false;

// Simple TitleID -> descriptive name map (expand as needed)
static const std::map<u64, std::string> TITLE_NAMES = {
    // Add real VC Title IDs here as you discover them
    // Example placeholders:
    // {0x00040000000XXXXX, "NES - Super Mario Bros."},
};

void LoadConfig() {
    File file;
    if (!File::Open(file, CONFIG_PATH, File::READ)) {
        g_configLoaded = false;
        return;
    }

    std::string content;
    file.Read(content);
    file.Close();

    // Very simple key=value parser
    size_t pos = 0;
    while (pos < content.size()) {
        size_t end = content.find('\n', pos);
        if (end == std::string::npos) end = content.size();
        std::string line = content.substr(pos, end - pos);
        pos = end + 1;

        if (line.empty() || line[0] == '#') continue;

        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);

        // Trim whitespace
        auto trim = [](std::string &s) {
            size_t start = s.find_first_not_of(" \t\r");
            if (start == std::string::npos) { s.clear(); return; }
            size_t last = s.find_last_not_of(" \t\r");
            s = s.substr(start, last - start + 1);
        };
        trim(key);
        trim(val);

        if (key == "username") g_username = val;
        else if (key == "password") g_password = val;
    }

    g_configLoaded = !g_username.empty();
    OSD::Notify(g_configLoaded ? "Config loaded" : "Config missing username");
}

void ShowTitleID(MenuEntry *entry) {
    u64 titleID = Process::GetTitleID();
    std::string msg = Utils::Format("Title ID: %016llX", titleID);

    auto it = TITLE_NAMES.find(titleID);
    if (it != TITLE_NAMES.end()) {
        msg += "\n" + it->second;
    }

    OSD::Notify(msg);
    MessageBox("Title ID", msg)();
}

void DumpMemory(MenuEntry *entry) {
    Keyboard kb("Enter address to dump (hex):");
    std::string input;
    if (kb.Open(input) != 0) return;

    u32 addr = 0;
    if (sscanf(input.c_str(), "%x", &addr) != 1 && sscanf(input.c_str(), "0x%x", &addr) != 1) {
        OSD::Notify("Invalid address");
        return;
    }

    u8 buffer[64];
    if (Process::Read(addr, buffer, sizeof(buffer))) {
        std::string dump = Utils::Format("Dump @ %08X:\n", addr);
        for (int i = 0; i < 32; i += 8) {
            dump += Utils::Format("%02X %02X %02X %02X %02X %02X %02X %02X\n",
                buffer[i], buffer[i+1], buffer[i+2], buffer[i+3],
                buffer[i+4], buffer[i+5], buffer[i+6], buffer[i+7]);
        }
        MessageBox("Memory Dump", dump)();
    } else {
        OSD::Notify("Read failed");
    }
}

void SetRAMBase(MenuEntry *entry) {
    Keyboard kb("Enter emulated RAM base address (hex):");
    std::string input;
    if (kb.Open(input) != 0) return;

    u32 addr = 0;
    if (sscanf(input.c_str(), "%x", &addr) != 1 && sscanf(input.c_str(), "0x%x", &addr) != 1) {
        OSD::Notify("Invalid address");
        return;
    }

    g_ramBase = addr;
    OSD::Notify(Utils::Format("RAM base set to %08X", g_ramBase));
}

void ScanForPattern(MenuEntry *entry) {
    Keyboard kb("Enter pattern to search (hex bytes, e.g. 01 02 03 04):");
    std::string input;
    if (kb.Open(input) != 0) return;

    std::vector<u8> pattern;
    const char *p = input.c_str();
    while (*p) {
        while (*p == ' ' || *p == ',') p++;
        if (!*p) break;
        unsigned int byte = 0;
        if (sscanf(p, "%02x", &byte) != 1) break;
        pattern.push_back((u8)byte);
        p += 2;
    }

    if (pattern.empty()) {
        OSD::Notify("No valid pattern");
        return;
    }

    // Simple linear scan in a common process range (adjust as needed)
    // VC processes typically live in the application region
    const u32 start = 0x00100000;
    const u32 end   = 0x08000000;
    const u32 step  = 0x1000;

    OSD::Notify("Scanning... (this may take a moment)");

    u32 found = 0;
    for (u32 addr = start; addr < end && found < 5; addr += step) {
        u8 buf[256];
        if (!Process::Read(addr, buf, sizeof(buf))) continue;

        for (size_t i = 0; i + pattern.size() <= sizeof(buf); i++) {
            if (memcmp(buf + i, pattern.data(), pattern.size()) == 0) {
                u32 hit = addr + i;
                OSD::Notify(Utils::Format("Hit @ %08X", hit));
                found++;
                if (found >= 5) break;
            }
        }
    }

    if (found == 0) OSD::Notify("No matches in scanned range");
    else OSD::Notify(Utils::Format("Found %d hit(s)", found));
}

void ArmDemoWatch(MenuEntry *entry) {
    Keyboard kbAddr("Watch address (hex, relative to RAM base or absolute):");
    std::string inAddr;
    if (kbAddr.Open(inAddr) != 0) return;

    Keyboard kbVal("Trigger value (hex byte):");
    std::string inVal;
    if (kbVal.Open(inVal) != 0) return;

    u32 addr = 0, val = 0;
    sscanf(inAddr.c_str(), "%x", &addr);
    sscanf(inVal.c_str(), "%x", &val);

    g_watchAddress = addr;
    g_watchValue = val & 0xFF;
    g_watchArmed = true;
    g_demoUnlocked = false;

    OSD::Notify(Utils::Format("Watching %08X for 0x%02X", g_watchAddress, g_watchValue));
}

void DemoUnlockNotify() {
    if (g_demoUnlocked) return;
    g_demoUnlocked = true;

    std::string msg = "Achievement unlocked!\n(Demo notification)";
    if (!g_username.empty()) {
        msg += "\nUser: " + g_username;
    }
    OSD::Notify(msg);
    MessageBox("RetroAchievements", msg)();
}

void OnFrame(void) {
    if (!g_watchArmed || g_demoUnlocked) return;

    u32 readAddr = g_watchAddress;
    // If a RAM base is set and the watch address looks small, treat it as relative
    if (g_ramBase != 0 && g_watchAddress < 0x10000) {
        readAddr = g_ramBase + g_watchAddress;
    }

    u8 value = 0;
    if (Process::Read8(readAddr, value)) {
        if (value == g_watchValue) {
            DemoUnlockNotify();
        }
    }
}

void CheckConfig(MenuEntry *entry) {
    LoadConfig();
    std::string msg;
    if (g_configLoaded) {
        msg = "Username: " + g_username + "\nPassword: " + std::string(g_password.size(), '*');
    } else {
        msg = "No valid config at\n" + CONFIG_PATH;
    }
    MessageBox("Config", msg)();
}

void RAStatus(MenuEntry *entry) {
    u64 titleID = Process::GetTitleID();
    std::string status = "RA VC Research Build\n";
    status += Utils::Format("Title: %016llX\n", titleID);
    status += g_configLoaded ? ("User: " + g_username + "\n") : "Config: not loaded\n";
    status += Utils::Format("RAM base: %08X\n", g_ramBase);
    status += g_watchArmed ? Utils::Format("Watch: %08X = 0x%02X\n", g_watchAddress, g_watchValue) : "Watch: not armed\n";
    status += "\nFull rcheevos + network\nunlocks still require:\n- Memory map research\n- rcheevos integration\n- HTTP client";
    MessageBox("Status", status)();
}

void InitMenu(PluginMenu &menu) {
    menu += new MenuEntry("Show Title ID", ShowTitleID);
    menu += new MenuEntry("Dump Memory", DumpMemory);
    menu += new MenuEntry("Set RAM Base", SetRAMBase);
    menu += new MenuEntry("Scan for Pattern", ScanForPattern);
    menu += new MenuEntry("Arm Demo Watch", ArmDemoWatch);
    menu += new MenuEntry("Check Config", CheckConfig);
    menu += new MenuEntry("Status", RAStatus);
}

int main(void) {
    PluginMenu *menu = new PluginMenu("RA VC Research", 0, 2, 0,
        "RetroAchievements for 3DS VC\nMemory research + demo unlocks");

    menu->SynchronizeWithFrame(true);
    menu->ShowWelcomeMessage(true);
    menu->Callback(OnFrame);

    InitMenu(*menu);

    LoadConfig();

    u64 titleID = Process::GetTitleID();
    OSD::Notify(Utils::Format("RA VC loaded - %016llX", titleID));

    menu->Run();
    delete menu;
    return 0;
}
