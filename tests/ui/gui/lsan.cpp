/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file lsan.cpp

File Description:
##  What Qt and the font libraries keep until the end of the process: not reported by LeakSanitizer
\**************************************************************/

//----------------------------------------------------------------//
/* FUNCTION */

// Read by LeakSanitizer before its report (Asan builds), never called otherwise.
// Only the font caches: a suppression of all of Qt would hide the leaks of the application too.
extern "C" const char* __lsan_default_suppressions(void) {
    return "leak:libfontconfig\n"
        "leak:libfreetype\n"
        "leak:libharfbuzz\n"
        "leak:QFont::QFont\n"
        "leak:QFontDatabasePrivate\n"
        "leak:QFontconfigDatabase\n"
        "leak:QFontEngine\n"
        "leak:QFreetypeFace\n"
        "leak:QTextEngine\n";
}
