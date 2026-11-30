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

#include <cstring>
#include <filesystem>
#include <span>
#include <system_error>
#include <unordered_map>
#include <utility>

#include "zz/elf/result.h"
#include "zz/file/mapped_file.h"

namespace zz::elf {

namespace {

SectionHdr ReadSectionHdr(std::span<const uint8_t> data, ElfClass elf_class) {
  SectionHdr hdr;
  hdr.name = *reinterpret_cast<const uint32_t *>(data.data());
  data = data.subspan(sizeof(uint32_t));

  hdr.type = *reinterpret_cast<const SectionType *>(data.data());
  data = data.subspan(sizeof(SectionType));

  if (elf_class == ElfClass::k32) {
    hdr.flags = *reinterpret_cast<const uint32_t *>(data.data());
    data = data.subspan(sizeof(uint32_t));

    hdr.addr = *reinterpret_cast<const uint32_t *>(data.data());
    data = data.subspan(sizeof(uint32_t));

    hdr.offset = *reinterpret_cast<const uint32_t *>(data.data());
    data = data.subspan(sizeof(uint32_t));

    hdr.size = *reinterpret_cast<const uint32_t *>(data.data());
    data = data.subspan(sizeof(uint32_t));
  } else {
    hdr.flags = *reinterpret_cast<const uint64_t *>(data.data());
    data = data.subspan(sizeof(uint64_t));

    hdr.addr = *reinterpret_cast<const uint64_t *>(data.data());
    data = data.subspan(sizeof(uint64_t));

    hdr.offset = *reinterpret_cast<const uint64_t *>(data.data());
    data = data.subspan(sizeof(uint64_t));

    hdr.size = *reinterpret_cast<const uint64_t *>(data.data());
    data = data.subspan(sizeof(uint64_t));
  }

  hdr.link = *reinterpret_cast<const uint32_t *>(data.data());
  data = data.subspan(sizeof(uint32_t));

  hdr.info = *reinterpret_cast<const uint32_t *>(data.data());
  data = data.subspan(sizeof(uint32_t));

  if (elf_class == ElfClass::k32) {
    hdr.addralign = *reinterpret_cast<const uint32_t *>(data.data());
    data = data.subspan(sizeof(uint32_t));

    hdr.entsize = *reinterpret_cast<const uint32_t *>(data.data());
  } else {
    hdr.addralign = *reinterpret_cast<const uint64_t *>(data.data());
    data = data.subspan(sizeof(uint64_t));

    hdr.entsize = *reinterpret_cast<const uint64_t *>(data.data());
  }

  return hdr;
}

bool IsValidStringTable(const SectionHdr &hdr,
                        std::span<const uint8_t> file_data) {
  if (hdr.size == 0 || hdr.offset > file_data.size() ||
      hdr.size > file_data.size() - hdr.offset) {
    return false;
  }
  return file_data[static_cast<size_t>(hdr.offset + hdr.size - 1)] == 0;
}

}  // Anonymous namespace

Elf::Elf(Hdr hdr, zz::file::MappedFile mapped_file, StrTab strtab,
         StrTab shstrtab, std::unordered_map<std::string, SectionHdr> sections)
    : hdr_(std::move(hdr)),
      mapped_file_(std::move(mapped_file)),
      strtab_(strtab),
      shstrtab_(shstrtab),
      sections_(std::move(sections)) {}

Result<Elf> Elf::Load(const std::filesystem::path &path) {
  std::string path_str = path.native();
  auto const kInvalidElfError =
      Error{ErrorCode::kInvalidElfFile, path_str + " is not a valid ELF file"};

  std::error_code ec;

  if (!std::filesystem::exists(path, ec)) {
    return Error{ErrorCode::kFileNotFound,
                 "File " + path.native() + " not found" +
                     (ec.value() ? ": " + ec.message() : "")};
  }

  auto mapped_file_or_error = zz::file::MappedFile::Load(path);
  if (!mapped_file_or_error.has_value()) {
    auto &error = mapped_file_or_error.error();
    return Error{ErrorCode::kFileLoadFailed,
                 "Loading " + path_str + " failed: " + error};
  }
  auto mapped_file = std::move(mapped_file_or_error.value());

  auto data = mapped_file.data();
  if (data.size() < sizeof(kMagic)) {
    return Error{ErrorCode::kNotElfFile, path_str + " is not an ELF file"};
  }
  auto magic_data = data.subspan<0, sizeof(kMagic)>();
  if (std::memcmp(magic_data.data(), kMagic, sizeof(kMagic)) != 0) {
    return Error{ErrorCode::kNotElfFile, path_str + " is not an ELF file"};
  }

  data = data.subspan<sizeof(kMagic)>();
  constexpr size_t kIdentSize = 12;
  if (data.size() < kIdentSize) {
    return kInvalidElfError;
  }

  Hdr elf_hdr;

  elf_hdr.elf_class = static_cast<ElfClass>(data[0]);
  elf_hdr.endianness = static_cast<Endianness>(data[1]);
  elf_hdr.header_version = data[2];
  elf_hdr.os_abi = static_cast<OsAbi>(data[3]);

  data = data.subspan<kIdentSize>();
  if (data.size() < sizeof(Type)) {
    return kInvalidElfError;
  }
  elf_hdr.type = *reinterpret_cast<Type *>(data.data());

  data = data.subspan(sizeof(Type));
  if (data.size() < sizeof(Machine)) {
    return kInvalidElfError;
  }
  elf_hdr.machine = *reinterpret_cast<Machine *>(data.data());

  data = data.subspan(sizeof(Machine));
  if (data.size() < sizeof(uint32_t)) {
    return kInvalidElfError;
  }
  elf_hdr.version = *reinterpret_cast<uint32_t *>(data.data());

  data = data.subspan<sizeof(uint32_t)>();
  if (elf_hdr.elf_class == ElfClass::k32) {
    if (data.size() < sizeof(uint32_t) * 3) {
      return kInvalidElfError;
    }

    elf_hdr.entry = *reinterpret_cast<uint32_t *>(data.data());
    data = data.subspan<sizeof(uint32_t)>();

    elf_hdr.phoff = *reinterpret_cast<uint32_t *>(data.data());
    data = data.subspan<sizeof(uint32_t)>();

    elf_hdr.shoff = *reinterpret_cast<uint32_t *>(data.data());
    data = data.subspan<sizeof(uint32_t)>();
  } else if (elf_hdr.elf_class == ElfClass::k64) {
    if (data.size() < sizeof(uint64_t) * 3) {
      return kInvalidElfError;
    }

    elf_hdr.entry = *reinterpret_cast<uint64_t *>(data.data());
    data = data.subspan<sizeof(uint64_t)>();

    elf_hdr.phoff = *reinterpret_cast<uint64_t *>(data.data());
    data = data.subspan<sizeof(uint64_t)>();

    elf_hdr.shoff = *reinterpret_cast<uint64_t *>(data.data());
    data = data.subspan<sizeof(uint64_t)>();
  } else {
    return Error{ErrorCode::kInvalidElfFile,
                 "Invalid ELF class; Expected Elf32 or Elf64"};
  }

  // The remaining fields in the Hdr are sized exactly like how they
  // would exist on disk for both ELF32 and ELF64. Hence, check for the
  // size once and read them all in one go.

  if (data.size() < (6 * sizeof(uint16_t) + sizeof(uint32_t))) {
    // One uint32_t field:
    //   flags
    // Six uint16_t fields:
    //   ehsize
    //   phentsize
    //   phnum
    //   shentsize
    //   shnum
    //   shstrndx
    return kInvalidElfError;
  }

  elf_hdr.flags = *reinterpret_cast<uint32_t *>(data.data());
  data = data.subspan<sizeof(uint32_t)>();

  elf_hdr.ehsize = *reinterpret_cast<uint16_t *>(data.data());
  data = data.subspan<sizeof(uint16_t)>();

  elf_hdr.phentsize = *reinterpret_cast<uint16_t *>(data.data());
  data = data.subspan<sizeof(uint16_t)>();

  elf_hdr.phnum = *reinterpret_cast<uint16_t *>(data.data());
  data = data.subspan<sizeof(uint16_t)>();

  elf_hdr.shentsize = *reinterpret_cast<uint16_t *>(data.data());
  data = data.subspan<sizeof(uint16_t)>();

  elf_hdr.shnum = *reinterpret_cast<uint16_t *>(data.data());
  data = data.subspan<sizeof(uint16_t)>();

  elf_hdr.shstrndx = *reinterpret_cast<uint16_t *>(data.data());
  data = data.subspan<sizeof(uint16_t)>();

  // Read the section headers. But, to read the section header table and
  // populate the section map, we need to read the section name string table.
  // So, we will read the section name table first.
  data = mapped_file.data().subspan(elf_hdr.shoff +
                                    elf_hdr.shstrndx * elf_hdr.shentsize);
  auto shstrtab_hdr = ReadSectionHdr(data, elf_hdr.elf_class);
  if (!IsValidStringTable(shstrtab_hdr, mapped_file.data())) {
    return Error{ErrorCode::kBadStringTable,
                 path_str + " has an invalid section name string table"};
  }
  data = mapped_file.data().subspan(shstrtab_hdr.offset, shstrtab_hdr.size);
  StrTab shstrtab(data);

  std::unordered_map<std::string, SectionHdr> sections;
  for (uint16_t sect_index = 0; sect_index < elf_hdr.shnum; ++sect_index) {
    auto data = mapped_file.data();
    data = data.subspan(elf_hdr.shoff + sect_index * elf_hdr.shentsize);
    auto hdr = ReadSectionHdr(data, elf_hdr.elf_class);

    std::string section_name(shstrtab.GetStringAtOffet(hdr.name));
    sections[section_name] = hdr;
  }

  const char *const kStringTables[] = {".strtab", ".shstrtab"};
  for (const char *name : kStringTables) {
    auto it = sections.find(name);
    if (it != sections.end() &&
        !IsValidStringTable(it->second, mapped_file.data())) {
      return Error{ErrorCode::kBadStringTable,
                   path_str + " has an invalid " + name + " section"};
    }
  }

  std::span<const uint8_t> strtab_data;
  auto strtab_it = sections.find(".strtab");
  if (strtab_it != sections.end()) {
    strtab_data = mapped_file.data().subspan(strtab_it->second.offset,
                                             strtab_it->second.size);
  }
  StrTab strtab(strtab_data);

  return Elf(std::move(elf_hdr), std::move(mapped_file), strtab, shstrtab,
             std::move(sections));
}

}  // namespace zz::elf
