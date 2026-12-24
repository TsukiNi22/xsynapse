/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file run.cpp

File Description:
##  The loop of the terminal interface, left while the editor of the person runs
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/settings/Settings.hpp"
#include "xsynapse/core/meaning/meaning.hpp"
#include "xsynapse/core/edit/operations.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include "xsynapse/ui/tty/Screen.hpp"
#include "xsynapse/ui/tty/run.hpp"
#include <x/term/tui/terminal/capabilities.hpp>
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/app/process/Command.hpp>
#include <x/app/paths/files.hpp>
#include <x/term/tui/Loop.hpp>
#include <sstream>
#include <chrono>

static constexpr std::chrono::milliseconds TICK{200};
static constexpr unsigned RELOAD_EVERY = 25; // ticks: agents and other editors change the notes
static constexpr unsigned COMMIT_EVERY = 50; // ticks

std::vector<std::string> xsynapse::tty::editor_command(const x::app::Environment& environment, const bool windows)
{
    for (const char* name: {"VISUAL", "EDITOR"}) {
        const std::optional<std::string> value = environment(name);
        if (!value) continue;
        std::istringstream words(*value);
        std::vector<std::string> command;
        std::string word;
        while (words >> word)
            command.push_back(word);
        if (!command.empty()) return command;
    }
    return {windows ? "notepad" : "vi"};
}

// The note in a file of its own, saved when the editor ends. The file stays when it cannot be saved
static void edit_note(xsynapse::tty::Screen& screen, const xsynapse::tty::Edited& edited, const xsynapse::vault::Places& places)
{
    const std::filesystem::path file = places.cache / "edit" / std::filesystem::path(edited.path).filename();
    #ifdef _WIN32
        std::vector<std::string> command = xsynapse::tty::editor_command(x::app::process_environment(), true);
    #else
        std::vector<std::string> command = xsynapse::tty::editor_command(x::app::process_environment(), false);
    #endif

    try {
        x::app::write_file(file, edited.source);
        const std::string program = command.front();
        command.erase(command.begin());
        command.push_back(file.string());
        const int code = x::app::run_attached(program, command);
        if (code != 0) {
            screen.report("not saved, the editor ended with " + std::to_string(code) + ": " + file.string(),
                x::term::Tone::Warn);
            return;
        }
        screen.save(edited, x::app::read_file(file).value_or(edited.source));
        std::error_code error;
        std::filesystem::remove(file, error);
    } catch (const utils::exception::IException& error) {
        screen.report("not saved, your text is in " + file.string() + ": " + error.info(), x::term::Tone::Danger);
    }
}

static x::term::Theme theme_of(const std::string& name, const x::term::Capabilities& capabilities)
{
    return x::term::fit_theme(name == "light" ? x::term::light_theme() : x::term::dark_theme(), capabilities);
}

int xsynapse::tty::run(const xsynapse::vault::Places& places, const std::string& note, std::ostream& warnings)
{
    const x::term::Capabilities capabilities = x::term::detect_capabilities("XSYNAPSE_TTY");
    const std::unique_ptr<x::term::ITerminal> terminal = x::term::make_terminal();
    const xsynapse::settings::Settings settings = xsynapse::settings::load_settings(places.config);
    xsynapse::agent::Service service{xsynapse::vault::Library(places)};

    try {service.setEmbedder(xsynapse::meaning::embedder_of(settings.vectors, places.cache));}
    catch (const utils::exception::IException& error) {warnings << "! " << error.info() << std::endl;}
    xsynapse::tty::Screen screen(service, {.name = settings.author},
        theme_of(settings.theme, capabilities), capabilities.unicode);

    if (!note.empty()) {
        service.sync();
        const xsynapse::edit::Found found = xsynapse::edit::locate(service.indexes(), note);
        screen.open(found.index->vault().name(), found.path);
    }

    unsigned ticks = 0;
    while (!screen.done()) {
        // A new loop after the editor: the whole frame is written again
        x::term::Loop loop(*terminal, capabilities);
        loop.every(TICK, [&screen, &service, &ticks]() {
            ++ticks;
            (void)screen.search(std::chrono::steady_clock::now());
            if (ticks % RELOAD_EVERY == 0) screen.reload();
            if (ticks % COMMIT_EVERY != 0) return;
            for (const xsynapse::vault::Vault& vault: service.library().openAll()) {
                try {
                    (void)xsynapse::sync::auto_commit(vault);
                } catch (const utils::exception::IException& error) {
                    screen.report("not committed, " + vault.name() + ": " + error.info(), x::term::Tone::Warn);
                }
            }
        });
        loop.run(
            [&screen, &loop](const x::term::Event& event) {
                screen.handle(event);
                if (screen.done() || screen.editing()) loop.quit();
            },
            [&screen](x::term::Grid& grid) {return screen.draw(grid);});
        const std::optional<xsynapse::tty::Edited> edited = screen.takeEdit();
        // The input closed: nothing more will come
        if (!edited) break;
        edit_note(screen, *edited, places);
    }
    return 0;
}
