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
##  @file transfer_test.cpp

File Description:
##  Tests of the import of an Obsidian vault and of the export
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/obsidian/markdown.hpp"
#include "xsynapse/core/obsidian/transfer.hpp"
#include "support.hpp"
#include <x/app/paths/files.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

static xsynapse::obsidian::Imported bring(const xsynapse::test::World& world)
{
    unsigned number = 0;

    return xsynapse::obsidian::import_vault(world.vault(), {.source = world.path("source"), .folder = "", .author = "you",
        .id = [&number](void) {return "id" + std::to_string(++number);}});
}

TEST(Markdown, CutsTheBrief)
{
    const std::string long_text = "The first sentence says it. " + std::string(300, 'x');

    EXPECT_EQ(xsynapse::obsidian::split_brief("\n\nshort text\n").brief, "short text");
    EXPECT_FALSE(xsynapse::obsidian::split_brief("short text").cut);
    EXPECT_EQ(xsynapse::obsidian::split_brief(long_text).brief, "The first sentence says it.");
    EXPECT_EQ(xsynapse::obsidian::split_brief("port: 80\nhost: a\n\n" + long_text).brief, "port: 80\nhost: a");
    EXPECT_EQ(xsynapse::obsidian::split_brief("![[image.png]]").brief, " ![[image.png]]");
    EXPECT_TRUE(xsynapse::obsidian::split_brief("```\n" + long_text).brief.empty());
}

TEST(Markdown, ReadsFrontMatterAndSections)
{
    const xsynapse::obsidian::Page page = xsynapse::obsidian::read_markdown(
        "---\ntags: [a, b]\naliases:\n  - Other name\nstatus: draft\n---\nIntro\n\n## Use\n\n```\n# not a heading\n```\n## Traps\nOne\n");

    EXPECT_EQ(page.tags, (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(page.aliases, (std::vector<std::string>{"Other name"}));
    ASSERT_EQ(page.sections.size(), 4u);
    EXPECT_EQ(page.sections[0].brief, "status: draft");
    EXPECT_EQ(page.sections[1].brief, "Intro");
    EXPECT_EQ(page.sections[2].name, "Use");
    EXPECT_EQ(page.sections[3].brief, "One");
}

TEST(Markdown, WritesWhatItReadsBack)
{
    xsynapse::note::Note note;

    note.tags = {"a"};
    xsynapse::note::Section& section = xsynapse::note::add_section(note, "Use");
    section.brief = "short";
    section.detail = "long";
    const xsynapse::obsidian::Page page = xsynapse::obsidian::read_markdown(xsynapse::obsidian::write_markdown(note));
    ASSERT_EQ(page.sections.size(), 1u);
    EXPECT_EQ(page.tags, note.tags);
    EXPECT_EQ(page.sections.front().brief, "short");
    EXPECT_EQ(page.sections.front().detail, "long");
    EXPECT_FALSE(page.sections.front().automatic);
}

TEST(Import, ResolvesLinksAndCopiesAttachments)
{
    const xsynapse::test::World world;

    x::app::write_file(world.path("source/Home.md"), "See [[sub/Other]], [[picture.png]] and [[Nowhere]].\n");
    x::app::write_file(world.path("source/sub/Other.md"), "text\n");
    x::app::write_file(world.path("source/picture.png"), "png");
    x::app::write_file(world.path("source/.obsidian/app.json"), "{}");

    const xsynapse::obsidian::Imported report = bring(world);
    EXPECT_EQ(report.created, 2u);
    EXPECT_EQ(report.attachments, 1u);
    ASSERT_EQ(report.unresolved.size(), 1u);
    EXPECT_EQ(report.unresolved.front(), "Home.md: [[Nowhere]]");
    EXPECT_TRUE(std::filesystem::exists(world.vault().root() / "files" / "picture.png"));
}

TEST(Import, AgainKeepsWhatWasEditedHere)
{
    const xsynapse::test::World world;

    x::app::write_file(world.path("source/A.md"), "one\n");
    x::app::write_file(world.path("source/B.md"), "one\n");
    EXPECT_EQ(bring(world).created, 2u);
    EXPECT_EQ(bring(world).unchanged, 2u);

    const xsynapse::vault::Vault vault = world.vault();
    for (const std::string& path: vault.notes()) {
        xsynapse::note::Note note = vault.load(path);
        if (note.title != "B") continue;
        note.sections.front().brief = "mine";
        vault.save(note, path);
    }
    x::app::write_file(world.path("source/A.md"), "two\n");
    x::app::write_file(world.path("source/B.md"), "two\n");
    const xsynapse::obsidian::Imported report = bring(world);
    EXPECT_EQ(report.updated, 1u);
    EXPECT_EQ(report.edited, (std::vector<std::string>{"B.md"}));
}

TEST(Import, GoesOnPastATooLargeFile)
{
    const xsynapse::test::World world;

    std::filesystem::create_directories(world.path("source"));
    x::app::write_file(world.path("source") / "huge.md", std::string(4 * 1024 * 1024 + 1, 'x'));
    x::app::write_file(world.path("source") / "small.md", "kept\n");
    const xsynapse::obsidian::Imported report = bring(world);

    ASSERT_EQ(report.skipped.size(), 1u);
    EXPECT_NE(report.skipped[0].find("huge.md"), std::string::npos);
    EXPECT_EQ(world.vault().notes(), (std::vector<std::string>{"small.syn"}));
}

TEST(Import, RefusesTheVaultItself)
{
    const xsynapse::test::World world;

    EXPECT_THROW((void)xsynapse::obsidian::import_vault(world.vault(),
        {.source = world.vault().root(), .folder = "", .author = "you", .id = {}}), utils::exception::IException);
}

TEST(Export, NeedsAnEmptyFolder)
{
    xsynapse::test::World world;

    (void)world.note("dir", "A: title", "brief");
    const xsynapse::obsidian::Exported report = xsynapse::obsidian::export_vault(world.vault(), world.path("out"));
    EXPECT_EQ(report.notes, 1u);
    EXPECT_TRUE(std::filesystem::exists(world.path("out/dir/A- title.md")));
    EXPECT_THROW((void)xsynapse::obsidian::export_vault(world.vault(), world.path("out")), utils::exception::IException);
}
