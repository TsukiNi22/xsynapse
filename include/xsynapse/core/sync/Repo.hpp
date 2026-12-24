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
##  @file Repo.hpp

File Description:
##  The git repository that holds a folder, driven by the git program
\**************************************************************/

#ifndef REPO_H
    #define REPO_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <filesystem>      // std::filesystem::path
    #include <optional>        // std::optional
    #include <string>          // std::string
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xsynapse::sync { // namespace start

struct Done {
    int code = -1;
    std::string output; // the errors with it, unless asked alone
};

    //----------------------------------------------------------------//
    /* CLASS */

class Repo {
    private:
        std::filesystem::path _root; // top of the work tree

        // ---------- Constructor --------- //

        explicit Repo(std::filesystem::path root): _root{std::move(root)} { /* Nothing */ };

    public:

        // ---------- Pre-Function -------- //

        // nullopt: no repository holds `folder`
        _nodiscard static std::optional<xsynapse::sync::Repo> of(const std::filesystem::path& folder);
        xsynapse::sync::Done run(const std::vector<std::string>& arguments) const;
        // The output alone. Throws Read with what git said when it fails
        std::string check(const std::vector<std::string>& arguments) const;
        // A file as a revision has it, nullopt: not in it
        _nodiscard std::optional<std::string> show(std::string_view revision, std::string_view path) const;
        // Of the work tree: '/' separated, "" for its top
        _nodiscard std::string relative(const std::filesystem::path& path) const;
        _nodiscard bool merging(void) const;

        // ------------ Function ---------- //

        _nodiscard inline const std::filesystem::path& root(void) const {return this->_root;};
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// git in `folder`, never asking anything on a terminal
_nodiscard xsynapse::sync::Done run_git(const std::filesystem::path& folder, const std::vector<std::string>& arguments, const bool alone = false);
// The parts of a "-z" output
_nodiscard std::vector<std::string> split_zero(std::string_view output);

} // namespace end

#endif /* REPO_H */
