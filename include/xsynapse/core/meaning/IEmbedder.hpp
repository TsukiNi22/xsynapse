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
##  @file IEmbedder.hpp

File Description:
##  What turns texts into vectors, a model server or a fake of the tests
\**************************************************************/

#ifndef IEMBEDDER_H
    #define IEMBEDDER_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <string>          // std::string
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::meaning { // namespace start

class IEmbedder {
    public:

        // ---------- Pre-Function -------- //

        // One vector by text, in the same order. Throws when the model can't answer
        _nodiscard virtual std::vector<std::vector<float>> embed(const std::vector<std::string>& texts) = 0;
        _nodiscard virtual std::string key(void) const = 0; // model and size: names the vectors stored
        _nodiscard virtual unsigned dimensions(void) const = 0; // values kept, 0: all of them

        // ------------ Function ---------- //

        // Some models want a question said differently from a text
        _nodiscard virtual std::string asQuery(std::string_view text) const {return std::string(text);};

        // ---------- Destructor ---------- //

        virtual ~IEmbedder(void) = default;
};

} // namespace end

#endif /* IEMBEDDER_H */
