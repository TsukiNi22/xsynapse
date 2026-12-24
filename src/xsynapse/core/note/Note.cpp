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
##  @file Note.cpp

File Description:
##  Helpers of the notes: names, ids, dates and digests
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xsynapse/core/note/Note.hpp"
#include <x/security/crypto/random.hpp>
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/hash.hpp>
#include <x/app/text.hpp>
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <format>
#include <chrono>
#include <cctype>

static constexpr std::string_view ID_ALPHABET = "abcdefghjkmnpqrstuvwxyz23456789"; // 31 characters, no i l o 0 1

bool xsynapse::note::device_name(std::string_view name)
{
    std::string stem(name.substr(0, name.find('.')));

    for (char& c: stem)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (stem == "con" || stem == "prn" || stem == "aux" || stem == "nul") return true;
    return stem.size() == 4 && (stem.starts_with("com") || stem.starts_with("lpt")) && stem.back() >= '1' && stem.back() <= '9';
}

// What a slug keeps: ASCII letters and digits, '_' and the other UTF-8 bytes
static bool is_kept(const char c)
{
    const unsigned char byte = static_cast<unsigned char>(c);

    return byte >= 0x80 || std::isalnum(byte) || c == '_';
}

// xstyle: ignore-next CPP-SINGLE-STATEMENT (needs the helper of this file)
bool xsynapse::note::has_name(std::string_view text)
{
    return std::ranges::any_of(text, is_kept);
}

std::string xsynapse::note::slug(std::string_view text)
{
    std::string result;
    bool gap = false;

    // ASCII letters are lowered, other UTF-8 bytes are kept: a name in any language stays readable
    for (const char c: text) {
        const unsigned char byte = static_cast<unsigned char>(c);
        if (!is_kept(c)) {
            gap = !result.empty();
            continue;
        }
        if (gap) result += '-';
        gap = false;
        result += static_cast<char>(byte < 0x80 ? std::tolower(byte) : byte);
    }
    if (result.empty()) return "note";
    return xsynapse::note::device_name(result) ? result + "_" : result;
}

std::string xsynapse::note::new_id(const std::size_t length)
{
    const x::security::Bytes random = x::security::random_bytes(length);
    std::string id;

    for (const char c: random)
        id += ID_ALPHABET[static_cast<unsigned char>(c) % ID_ALPHABET.size()];
    // An id made of digits only would read as a section number
    if (std::ranges::all_of(id, [](const char c) {return std::isdigit(static_cast<unsigned char>(c)) != 0;})) id.front() = 'n';
    return id;
}

// In UTC, to the minute
// xstyle: ignore-next CPP-SINGLE-STATEMENT (the header keeps <format> and <chrono> out)
std::string xsynapse::note::now_stamp(void)
{
    return std::format("{:%Y-%m-%dT%H:%MZ}", std::chrono::floor<std::chrono::minutes>(std::chrono::system_clock::now()));
}

static std::size_t index_of(const xsynapse::note::Note& note, std::string_view key)
{
    unsigned number = 0;
    const std::from_chars_result read = std::from_chars(key.data(), key.data() + key.size(), number);
    const bool numeric = !key.empty() && read.ec == std::errc() && read.ptr == key.data() + key.size();
    const std::string wanted = xsynapse::note::slug(key);

    for (std::size_t i = 0; i < note.sections.size(); ++i) {
        if (numeric ? note.sections[i].number == number : xsynapse::note::slug(note.sections[i].name) == wanted)
            return i;
    }
    return note.sections.size();
}

xsynapse::note::Section* xsynapse::note::find_section(xsynapse::note::Note& note, std::string_view key)
{
    const std::size_t index = index_of(note, key);

    return index == note.sections.size() ? nullptr : &note.sections[index];
}

const xsynapse::note::Section* xsynapse::note::find_section(const xsynapse::note::Note& note, std::string_view key)
{
    const std::size_t index = index_of(note, key);

    return index == note.sections.size() ? nullptr : &note.sections[index];
}

xsynapse::note::Section& xsynapse::note::add_section(xsynapse::note::Note& note, std::string name)
{
    xsynapse::note::Section section;

    section.number = note.next++;
    section.name = std::move(name);
    note.sections.push_back(std::move(section));
    return note.sections.back();
}

std::string xsynapse::note::capital_lines(const xsynapse::note::Section& section)
{
    std::string lines;
    std::size_t start = 0;

    while (start < section.brief.size()) {
        std::size_t end = section.brief.find('\n', start);
        if (end == std::string::npos) end = section.brief.size();
        if (section.brief[start] == '!') {
            if (!lines.empty()) lines += '\n';
            lines.append(section.brief, start, end - start);
        }
        start = end + 1;
    }
    return lines;
}

std::string xsynapse::note::digest(const xsynapse::note::Section& section)
{
    std::string content = section.name;

    content += '\0';
    content += section.brief;
    content += '\0';
    content += section.detail;
    return x::security::to_hex(x::security::sha256(content)).substr(0, 16);
}
