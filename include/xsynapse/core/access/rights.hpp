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
##  @file rights.hpp

File Description:
##  Who may do what: levels, scopes and the ceiling of each way in
\**************************************************************/

#ifndef RIGHTS_H
    #define RIGHTS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <string>           // std::string
    #include <vector>           // std::vector
    #include <map>              // std::map

    //----------------------------------------------------------------//
    /* ENUM */

namespace xsynapse::access { // namespace start

// Each level holds the ones before it
enum class Level {
    None,
    Read,
    Add,   // new notes and sections
    Edit,  // change what is written
    Admin, // delete, rename, move, push, devices
};

// How a request reaches the computer
enum class Way {
    Local, // this computer
    Lan,
    Tailscale,
    Upnp,
    Bore,
    Cloudflared,
    Ngrok,
    Manual,
};

    //----------------------------------------------------------------//
    /* STRUCT */

// What is held on one vault
struct Share {
    xsynapse::access::Level level = xsynapse::access::Level::None;
    std::vector<std::string> folders; // with their sub folders, empty: all
};

struct Grant {
    xsynapse::access::Level level = xsynapse::access::Level::None;
    std::vector<std::string> vaults;  // names, empty: all
    std::vector<std::string> folders; // with their sub folders, empty: all
    std::map<std::string, xsynapse::access::Share> perVault{}; // by vault slug, wins over the three above
};

// A remote agent: only the hash of its key is kept
struct Key {
    std::string name;
    std::string hash; // sha256, hexadecimal
    xsynapse::access::Grant grant;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

_nodiscard std::string_view level_name(const xsynapse::access::Level level);
_nodiscard std::optional<xsynapse::access::Level> level_from(std::string_view name);
_nodiscard std::string_view way_name(const xsynapse::access::Way way);
_nodiscard std::optional<xsynapse::access::Way> way_from(std::string_view name);

_nodiscard xsynapse::access::Share share_of(const xsynapse::access::Grant& grant, std::string_view vault);
// The least and the most held on any vault: what concerns the computer needs it everywhere
_nodiscard xsynapse::access::Level lowest_level(const xsynapse::access::Grant& grant);
_nodiscard xsynapse::access::Level highest_level(const xsynapse::access::Grant& grant);

// The grant held to one vault, and to one of its folders ("": all of them). Nothing when it holds no right there
_nodiscard std::optional<xsynapse::access::Grant> narrowed(const xsynapse::access::Grant& grant, std::string_view vault,
    std::string_view folder);

_nodiscard inline bool covers_vault(const xsynapse::access::Grant& grant, std::string_view vault) {return xsynapse::access::share_of(grant, vault).level != xsynapse::access::Level::None;};
// `folder`: of a note in the vault, "" for its root
_nodiscard bool allows(const xsynapse::access::Grant& grant, const xsynapse::access::Level needed,
    std::string_view vault, std::string_view folder);

// The grant with its level capped
_nodiscard xsynapse::access::Grant lower(xsynapse::access::Grant grant, const xsynapse::access::Level ceiling);

    //----------------------------------------------------------------//
    /* CLASS */

// rights.json of the settings folder: never read from a vault, a cloned one grants nothing
class Rights {
    private:
        std::filesystem::path _file;
        xsynapse::access::Grant _agent{xsynapse::access::Level::Edit, {}, {}};
        std::map<xsynapse::access::Way, xsynapse::access::Level> _ceilings;
        std::map<std::string, xsynapse::access::Grant> _devices; // by device id
        std::vector<xsynapse::access::Key> _keys;

    public:

        // ---------- Pre-Function -------- //

        void load(void); // no file: the defaults. Throws Parser
        void save(void) const;

        // The agent leaves the default on this vault, or comes back to it (false: it followed it already)
        void setAgentShare(std::string_view vault, const xsynapse::access::Share& share);
        bool resetAgentShare(std::string_view vault);

        _nodiscard xsynapse::access::Level ceiling(const xsynapse::access::Way way) const; // default: edit, local: admin

        // What the device may do through this way. Unknown device: the default of the agent
        _nodiscard xsynapse::access::Grant device(std::string_view id, const xsynapse::access::Way way) const;

        // The new key in clear, shown once. Throws Override: name used
        _nodiscard std::string addKey(std::string_view name, const xsynapse::access::Grant& grant);
        bool removeKey(std::string_view name);
        bool setKey(std::string_view name, const xsynapse::access::Grant& grant); // false: no key of this name
        _nodiscard const xsynapse::access::Key* findKey(std::string_view secret) const; // nullptr: unknown

        // ------------ Function ---------- //

        _nodiscard inline const xsynapse::access::Grant& agent(void) const                           {return this->_agent;};
        _nodiscard inline const std::vector<xsynapse::access::Key>& keys(void) const                 {return this->_keys;};
        inline void setAgent(const xsynapse::access::Grant& grant)                                   {this->_agent = grant;};
        inline void setCeiling(const xsynapse::access::Way way, const xsynapse::access::Level level) {this->_ceilings[way] = level;};
        inline void setDevice(std::string_view id, const xsynapse::access::Grant& grant)             {this->_devices[std::string(id)] = grant;};
        inline void removeDevice(std::string_view id)                                                {this->_devices.erase(std::string(id));};

        // ---------- Constructor --------- //

        explicit Rights(const std::filesystem::path& config): _file{config / "rights.json"} { /* Nothing */ };
};

} // namespace end

#endif /* RIGHTS_H */
