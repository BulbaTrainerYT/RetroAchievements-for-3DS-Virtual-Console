#include <CTRPluginFramework.hpp>
#include <string>
#include <vector>

using namespace CTRPluginFramework;

// Simple config path for RA credentials (plain text for prototype)
static const std::string CONFIG_PATH = "sd:/_nds/ra_vc.cfg";

void ShowTitleID(MenuEntry *entry) {
    u64 titleID = Process::GetTitleID();
    std::string msg = Utils::Format("Title ID: %016llX", titleID);
    OSD::Notify(msg);
    MessageBox("Title ID", msg)();
}

void DumpMemory(MenuEntry *entry) {
    // Prototype: dump a small range from a common process base or user input
    Keyboard kb("Enter address to dump (hex, e.g. 0x00100000):");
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
        OSD::Notify("Dump complete");
    } else {
        OSD::Notify("Read failed at that address");
    }
}

void CheckConfig(MenuEntry *entry) {
    File file;
    if (File::Open(file, CONFIG_PATH, File::READ)) {
        std::string content;
        file.Read(content);
        file.Close();
        MessageBox("ra_vc.cfg found", content.empty() ? "(empty)" : content.substr(0, 200))();
    } else {
        OSD::Notify("No config at " + CONFIG_PATH);
        MessageBox("Config missing", "Create sd:/_nds/ra_vc.cfg with:\nusername=YourName\npassword=YourPass")();
    }
}

void RAStatus(MenuEntry *entry) {
    u64 titleID = Process::GetTitleID();
    std::string status = "Prototype status:\n";
    status += Utils::Format("Running Title: %016llX\n", titleID);
    status += "RA client: not yet connected\n";
    status += "Next: integrate rcheevos + HTTP\n";
    status += "Memory reader: use Dump tool to explore";
    MessageBox("RA VC Prototype", status)();
}

void InitMenu(PluginMenu &menu) {
    menu += new MenuEntry("Show Title ID", ShowTitleID);
    menu += new MenuEntry("Dump Memory", DumpMemory);
    menu += new MenuEntry("Check RA Config", CheckConfig);
    menu += new MenuEntry("RA Status", RAStatus);
}

int main(void) {
    PluginMenu *menu = new PluginMenu("RA VC Prototype", 0, 1, 0,
        "RetroAchievements for 3DS Virtual Console\nPrototype - Title ID + memory tools");

    menu->SynchronizeWithFrame(true);
    menu->ShowWelcomeMessage(true);

    InitMenu(*menu);

    // Auto-notify Title ID on load
    u64 titleID = Process::GetTitleID();
    OSD::Notify(Utils::Format("RA VC loaded - Title: %016llX", titleID));

    menu->Run();
    delete menu;
    return 0;
}
