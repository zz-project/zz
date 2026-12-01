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

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "zz/elf/elf.h"

namespace zz::elf {
namespace {

const std::filesystem::path kTestdataPath = "zz/elf/testdata/elf_64";

TEST(SymbolTableTest, SymTabMatchesExpectedSymbols) {
  auto elf_result = Elf::Load(kTestdataPath);
  ASSERT_TRUE(elf_result.has_value()) << elf_result.error().message();

  auto symtab_result = elf_result.value().GetSymbolTable(".symtab");
  ASSERT_TRUE(symtab_result.has_value()) << symtab_result.error().message();

  const SymbolTable &symtab = *symtab_result.value();

  const std::vector<Symbol> expected = {
      {"", 0x0, 0, SymType::kNoType, SymBind::kLocal, SymVisibility::kDefault,
       ""},
      {"Scrt1.o", 0x0, 0, SymType::kFile, SymBind::kLocal,
       SymVisibility::kDefault, ""},
      {"__abi_tag", 0x2120, 32, SymType::kObject, SymBind::kLocal,
       SymVisibility::kDefault, ".note.ABI-tag"},
      {"main.c", 0x0, 0, SymType::kFile, SymBind::kLocal,
       SymVisibility::kDefault, ""},
      {"crtstuff.c", 0x0, 0, SymType::kFile, SymBind::kLocal,
       SymVisibility::kDefault, ""},
      {"deregister_tm_clones", 0x10b0, 0, SymType::kFunc, SymBind::kLocal,
       SymVisibility::kDefault, ".text"},
      {"register_tm_clones", 0x10e0, 0, SymType::kFunc, SymBind::kLocal,
       SymVisibility::kDefault, ".text"},
      {"__do_global_dtors_aux", 0x1120, 0, SymType::kFunc, SymBind::kLocal,
       SymVisibility::kDefault, ".text"},
      {"completed.0", 0x4010, 1, SymType::kObject, SymBind::kLocal,
       SymVisibility::kDefault, ".bss"},
      {"__do_global_dtors_aux_fini_array_entry", 0x3dc0, 0, SymType::kObject,
       SymBind::kLocal, SymVisibility::kDefault, ".fini_array"},
      {"frame_dummy", 0x1160, 0, SymType::kFunc, SymBind::kLocal,
       SymVisibility::kDefault, ".text"},
      {"__frame_dummy_init_array_entry", 0x3db8, 0, SymType::kObject,
       SymBind::kLocal, SymVisibility::kDefault, ".init_array"},
      {"crtstuff.c", 0x0, 0, SymType::kFile, SymBind::kLocal,
       SymVisibility::kDefault, ""},
      {"__FRAME_END__", 0x20e8, 0, SymType::kObject, SymBind::kLocal,
       SymVisibility::kDefault, ".eh_frame"},
      {"", 0x0, 0, SymType::kFile, SymBind::kLocal, SymVisibility::kDefault,
       ""},
      {"_DYNAMIC", 0x3dc8, 0, SymType::kObject, SymBind::kLocal,
       SymVisibility::kDefault, ".dynamic"},
      {"__GNU_EH_FRAME_HDR", 0x2014, 0, SymType::kNoType, SymBind::kLocal,
       SymVisibility::kDefault, ".eh_frame_hdr"},
      {"_GLOBAL_OFFSET_TABLE_", 0x3fb8, 0, SymType::kObject, SymBind::kLocal,
       SymVisibility::kDefault, ".got"},
      {"__libc_start_main@GLIBC_2.34", 0x0, 0, SymType::kFunc, SymBind::kGlobal,
       SymVisibility::kDefault, ""},
      {"_ITM_deregisterTMCloneTable", 0x0, 0, SymType::kNoType, SymBind::kWeak,
       SymVisibility::kDefault, ""},
      {"data_start", 0x4000, 0, SymType::kNoType, SymBind::kWeak,
       SymVisibility::kDefault, ".data"},
      {"puts@GLIBC_2.2.5", 0x0, 0, SymType::kFunc, SymBind::kGlobal,
       SymVisibility::kDefault, ""},
      {"_edata", 0x4010, 0, SymType::kNoType, SymBind::kGlobal,
       SymVisibility::kDefault, ".data"},
      {"_fini", 0x116c, 0, SymType::kFunc, SymBind::kGlobal,
       SymVisibility::kHidden, ".fini"},
      {"__data_start", 0x4000, 0, SymType::kNoType, SymBind::kGlobal,
       SymVisibility::kDefault, ".data"},
      {"__gmon_start__", 0x0, 0, SymType::kNoType, SymBind::kWeak,
       SymVisibility::kDefault, ""},
      {"__dso_handle", 0x4008, 0, SymType::kObject, SymBind::kGlobal,
       SymVisibility::kHidden, ".data"},
      {"_IO_stdin_used", 0x2000, 4, SymType::kObject, SymBind::kGlobal,
       SymVisibility::kDefault, ".rodata"},
      {"_end", 0x4018, 0, SymType::kNoType, SymBind::kGlobal,
       SymVisibility::kDefault, ".bss"},
      {"_start", 0x1080, 38, SymType::kFunc, SymBind::kGlobal,
       SymVisibility::kDefault, ".text"},
      {"__bss_start", 0x4010, 0, SymType::kNoType, SymBind::kGlobal,
       SymVisibility::kDefault, ".bss"},
      {"main", 0x1060, 27, SymType::kFunc, SymBind::kGlobal,
       SymVisibility::kDefault, ".text"},
      {"__TMC_END__", 0x4010, 0, SymType::kObject, SymBind::kGlobal,
       SymVisibility::kHidden, ".data"},
      {"_ITM_registerTMCloneTable", 0x0, 0, SymType::kNoType, SymBind::kWeak,
       SymVisibility::kDefault, ""},
      {"__cxa_finalize@GLIBC_2.2.5", 0x0, 0, SymType::kFunc, SymBind::kWeak,
       SymVisibility::kDefault, ""},
      {"_init", 0x1000, 0, SymType::kFunc, SymBind::kGlobal,
       SymVisibility::kHidden, ".init"},
  };

  ASSERT_EQ(symtab.size(), expected.size());

  for (size_t i = 0; i < expected.size(); ++i) {
    const Symbol &sym = symtab[i];
    const Symbol &exp = expected[i];
    SCOPED_TRACE("symbol index " + std::to_string(i) + " name=" + exp.name);
    EXPECT_EQ(sym.name, exp.name);
    EXPECT_EQ(sym.value, exp.value);
    EXPECT_EQ(sym.size, exp.size);
    EXPECT_EQ(sym.type, exp.type);
    EXPECT_EQ(sym.binding, exp.binding);
    EXPECT_EQ(sym.visibility, exp.visibility);
    EXPECT_EQ(sym.section, exp.section);
  }
}

}  // namespace
}  // namespace zz::elf
