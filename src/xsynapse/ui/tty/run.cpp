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
#include "xsynapse/core/agent/Refresher.hpp"
#include "xsynapse/core/meaning/meaning.hpp"
#include "xsynapse/core/sync/sync.hpp"
#include "xsynapse/ui/tty/Screen.hpp"
#include "xsynapse/ui/tty/run.hpp"
#include <x/term/tui/terminal/capabilities.hpp>
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/app/process/Command.hpp>
#include <x/app/doctor/Doctor.hpp>
#include <x/app/paths/files.hpp>
#include <x/term/tui/Loop.hpp>
#include <utility>
#include <atomic>
#include <chrono>
#include <cctype>

static constexpr std::chrono::milliseconds TICK{200};
static constexpr unsigned RELOAD_EVERY = 25; // ticks: agents and other editors change the notes
static constexpr unsigned COMMIT_EVERY = 50; // ticks

// The words of a variable: blanks separate them, quotes keep them in one
static std::vector<std::string> words_of(std::string_view value)
{
    std::vector<std::string> words;
    std::string word;
    bool open = false; // a word is being read
    char quote = 0;

    for (const char c: value) {
        if (quote != 0) {
            if (c == quote) quote = 0;
            else word += c;
        } else if (c == '"' || c == '\'') {
            quote = c;
            open = true;
        } else if (std::isspace(static_cast<unsigned char>(c)) != 0) {
            if (open) words.push_back(std::exchange(word, {}));
            open = false;
        } else {
            word += c;
            open = true;
        }
    }
    if (open) words.push_back(word);
    return words;
}

std::vector<std::string> xsynapse::tty::editor_command(const x::app::Environment& environment,
    const std::function<bool(std::string_view)>& installed, const bool windows)
{
    for (const char* name: {"VISUAL", "EDITOR"}) {
        const std::vector<std::string> command = words_of(environment(name).value_or(""));
        if (!command.empty()) return command;
    }
    if (windows) return {"notepad"};
    return {installed("nano") ? "nano" : "vi"};
}

// A file of its own for the text, never over one left there by an edit that was not saved
static std::filesystem::path edit_file(const std::filesystem::path& folder, const std::filesystem::path& note)
{
    std::filesystem::path file = folder / note.filename();
    std::error_code error;

    for (unsigned n = 2; std::filesystem::exists(file, error); ++n)
        file = folder / (note.stem().string() + "-" + std::to_string(n) + note.extension().string());
    return file;
}

// The note in a file of its own, saved when the editor ends. The file stays when it cannot be saved
static void edit_note(xsynapse::tty::Screen& screen, const xsynapse::tty::Edited& edited, const xsynapse::vault::Places& places)
{
    const std::filesystem::path file = edit_file(places.cache / "edit", edited.path);
    const std::function<bool(std::string_view)> installed = [](std::string_view name) {
        return x::app::find_program(name).has_value();
    };
    #ifdef _WIN32
        constexpr bool windows = true;
    #else
        constexpr bool windows = false;
    #endif
    std::vector<std::string> command = xsynapse::tty::editor_command(x::app::process_environment(), installed, windows);

    try {
        x::app::write_file(file, edited.source);
        const std::string program = command.front();
        command.erase(command.begin());
        command.push_back(file.string());
        const int code = x::app::run_attached(program, command);
        if (code != 0) {
            const std::string number = std::to_string(code);
            screen.report(screen.texts().get("save.editor", {{"code", number}, {"file", file.string()}}), x::term::Tone::Warn);
            return;
        }
        screen.save(edited, x::app::read_file(file).value_or(edited.source));
        std::error_code error;
        std::filesystem::remove(file, error);
    } catch (const utils::exception::IException& error) {
        const std::string where = file.string();
        const std::string reason = error.info();
        screen.report(screen.texts().get("save.failed", {{"file", where}, {"reason", reason}}), x::term::Tone::Danger);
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
    std::atomic<bool> scanned = false;
    xsynapse::agent::Refresher refresher(places, [&scanned](void) {scanned = true;});

    // A big vault is indexed by another thread, the screen shows what is there meanwhile
    service.setScan(false);

    // Said before the screen takes the terminal; the search itself goes on with words
    try {(void)xsynapse::meaning::embedder_of(settings.vectors);}
    catch (const utils::exception::IException& error) {warnings << "! " << error.info() << std::endl;}
    xsynapse::tty::Screen screen(service, {.name = settings.author},
        theme_of(settings.theme, capabilities), capabilities.unicode, x::design::system_language());

    // Not known yet: it may be new, shown once the disk is read
    std::string wanted = note;
    if (!wanted.empty() && screen.reach(wanted)) wanted.clear();

    unsigned ticks = 0;
    refresher.ask();
    while (!screen.done()) {
        // A new loop after the editor: the whole frame is written again
        x::term::Loop loop(*terminal, capabilities);
        loop.every(TICK, [&screen, &service, &refresher, &scanned, &ticks, &wanted]() {
            ++ticks;
            (void)screen.poll(std::chrono::steady_clock::now());
            if (ticks % RELOAD_EVERY == 0) refresher.ask();
            // Also between two scans: a first indexing shows as it goes
            const bool read = scanned.exchange(false);
            if (read || ticks % RELOAD_EVERY == 0) {
                const std::string error = refresher.takeError();
                if (!error.empty()) screen.report(error, x::term::Tone::Warn);
                screen.reload();
            }
            if (read && !wanted.empty()) {
                if (!screen.reach(wanted)) screen.report(screen.texts().get("note.missing", {{"name", wanted}}), x::term::Tone::Warn);
                wanted.clear();
            }
            if (ticks % COMMIT_EVERY != 0) return;
            for (const xsynapse::vault::Vault& vault: service.library().openAll()) {
                try {
                    (void)xsynapse::sync::auto_commit(vault);
                } catch (const utils::exception::IException& error) {
                    const std::string name = vault.name();
                    const std::string reason = error.info();
                    screen.report(screen.texts().get("commit.failed", {{"vault", name}, {"reason", reason}}), x::term::Tone::Warn);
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
