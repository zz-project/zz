/******************************************************************************/
/*                                                                            */
/*  Copyright 2026 The ZZ Project                                             */
/*                                                                            */
/*  Licensed under the Apache License, Version 2.0 (the "License");           */
/*  you may not use this file except in compliance with the License.          */
/*  You may obtain a copy of the License at                                   */
/*                                                                            */
/*      http://www.apache.org/licenses/LICENSE-2.0                            */
/*                                                                            */
/*  Unless required by applicable law or agreed to in writing, software       */
/*  distributed under the License is distributed on an "AS IS" BASIS,         */
/*  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  */
/*  See the License for the specific language governing permissions and       */
/*  limitations under the License.                                            */
/*                                                                            */
/******************************************************************************/

#include "zz/elf/elf.h"

#include <gtest/gtest.h>
#include <unistd.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace zz::elf {
namespace {

const std::filesystem::path kTestdataPath = "zz/elf/testdata/elf_64";

class ElfTest : public ::testing::Test {
 protected:
  void SetUp() override {
    temp_dir_ = std::filesystem::temp_directory_path() /
                ("zz_elf_test_" + std::to_string(::getpid()));
    std::error_code ec;
    std::filesystem::remove_all(temp_dir_, ec);
    ASSERT_TRUE(std::filesystem::create_directories(temp_dir_, ec))
        << ec.message();
  }

  void TearDown() override {
    std::error_code ec;
    std::filesystem::remove_all(temp_dir_, ec);
  }

  std::filesystem::path CopyWithPatchedByte(const std::string &name,
                                            uint64_t offset) const {
    const std::filesystem::path path = temp_dir_ / name;
    std::filesystem::copy_file(kTestdataPath, path);
    std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);
    file.seekp(static_cast<std::streamoff>(offset));
    file.put('\1');
    return path;
  }

  std::filesystem::path temp_dir_;
};

TEST_F(ElfTest, LoadCountsSections) {
  auto result = Elf::Load(kTestdataPath);
  ASSERT_TRUE(result.has_value()) << result.error().message();

  EXPECT_EQ(result.value().SectionCount(), 31);
}

TEST_F(ElfTest, LoadHasExpectedSections) {
  auto result = Elf::Load(kTestdataPath);
  ASSERT_TRUE(result.has_value()) << result.error().message();

  const Elf &elf = result.value();
  const char *const kExpectedSections[] = {
      ".dynsym",  ".dynstr", ".rela.dyn", ".rela.plt", ".plt", ".plt.got",
      ".plt.sec", ".text",   ".fini",     ".dynamic",  ".got", ".data",
      ".bss",     ".symtab", ".strtab",   ".shstrtab",
  };
  for (const char *name : kExpectedSections) {
    EXPECT_TRUE(elf.HasSection(name)) << name;
  }
}

TEST_F(ElfTest, LoadRejectsStrTabWithoutTrailingNull) {
  // .strtab has file offset 0x3398 and size 0x1da.
  const std::filesystem::path path =
      CopyWithPatchedByte("bad_strtab", 0x3398 + 0x1da - 1);

  auto result = Elf::Load(path);
  ASSERT_TRUE(result.is_error());
  EXPECT_EQ(result.error().code(), ErrorCode::kBadStringTable);
}

TEST_F(ElfTest, LoadRejectsShStrTabWithoutTrailingNull) {
  // .shstrtab has file offset 0x3572 and size 0x11a.
  const std::filesystem::path path =
      CopyWithPatchedByte("bad_shstrtab", 0x3572 + 0x11a - 1);

  auto result = Elf::Load(path);
  ASSERT_TRUE(result.is_error());
  EXPECT_EQ(result.error().code(), ErrorCode::kBadStringTable);
}

}  // namespace
}  // namespace zz::elf
