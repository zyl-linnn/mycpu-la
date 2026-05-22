#include "mem/elf_loader.h"

#include "mem/memory.h"

#include <cstring>
#include <fstream>
#include <vector>

namespace mycpu {

namespace {

constexpr unsigned char kElfMagic[4] = {0x7F, 'E', 'L', 'F'};
constexpr std::uint32_t kPtLoad = 1;

#pragma pack(push, 1)
struct Elf64Ehdr {
    unsigned char e_ident[16];
    std::uint16_t e_type;
    std::uint16_t e_machine;
    std::uint32_t e_version;
    std::uint64_t e_entry;
    std::uint64_t e_phoff;
    std::uint64_t e_shoff;
    std::uint32_t e_flags;
    std::uint16_t e_ehsize;
    std::uint16_t e_phentsize;
    std::uint16_t e_phnum;
    std::uint16_t e_shentsize;
    std::uint16_t e_shnum;
    std::uint16_t e_shstrndx;
};

struct Elf64Phdr {
    std::uint32_t p_type;
    std::uint32_t p_flags;
    std::uint64_t p_offset;
    std::uint64_t p_vaddr;
    std::uint64_t p_paddr;
    std::uint64_t p_filesz;
    std::uint64_t p_memsz;
    std::uint64_t p_align;
};
#pragma pack(pop)

bool ReadFile(const std::string& path, std::vector<std::uint8_t>* out) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) {
        return false;
    }
    ifs.seekg(0, std::ios::end);
    const auto size = static_cast<std::size_t>(ifs.tellg());
    ifs.seekg(0, std::ios::beg);
    out->resize(size);
    if (size > 0) {
        ifs.read(reinterpret_cast<char*>(out->data()), static_cast<std::streamsize>(size));
    }
    return ifs.good() || ifs.eof();
}

}  // namespace

bool ElfLoader::Load64(const std::string& path, Memory& memory, std::uint64_t* entry_pc, std::string* error) const {
    std::vector<std::uint8_t> image;
    if (!ReadFile(path, &image)) {
        if (error != nullptr) {
            *error = "failed to read ELF file";
        }
        return false;
    }

    if (image.size() < sizeof(Elf64Ehdr)) {
        if (error != nullptr) {
            *error = "ELF file too small";
        }
        return false;
    }

    const auto* ehdr = reinterpret_cast<const Elf64Ehdr*>(image.data());
    if (std::memcmp(ehdr->e_ident, kElfMagic, 4) != 0) {
        if (error != nullptr) {
            *error = "invalid ELF magic";
        }
        return false;
    }
    if (ehdr->e_ident[4] != 2 || ehdr->e_ident[5] != 1) {
        if (error != nullptr) {
            *error = "only ELF64 little-endian is supported";
        }
        return false;
    }

    const std::size_t ph_end = static_cast<std::size_t>(ehdr->e_phoff) +
                               static_cast<std::size_t>(ehdr->e_phnum) * sizeof(Elf64Phdr);
    if (ph_end > image.size()) {
        if (error != nullptr) {
            *error = "program header table out of range";
        }
        return false;
    }

    for (std::uint16_t i = 0; i < ehdr->e_phnum; ++i) {
        const auto ph_off = static_cast<std::size_t>(ehdr->e_phoff) + static_cast<std::size_t>(i) * sizeof(Elf64Phdr);
        const auto* phdr = reinterpret_cast<const Elf64Phdr*>(image.data() + ph_off);
        if (phdr->p_type != kPtLoad) {
            continue;
        }

        const std::size_t file_end = static_cast<std::size_t>(phdr->p_offset + phdr->p_filesz);
        if (file_end > image.size()) {
            if (error != nullptr) {
                *error = "segment file range out of image";
            }
            return false;
        }

        if (phdr->p_filesz > 0) {
            memory.WriteBytes(phdr->p_paddr, image.data() + phdr->p_offset, static_cast<std::size_t>(phdr->p_filesz));
        }

        for (std::uint64_t j = phdr->p_filesz; j < phdr->p_memsz; ++j) {
            memory.Store8(phdr->p_paddr + j, 0);
        }
    }

    if (entry_pc != nullptr) {
        *entry_pc = ehdr->e_entry;
    }
    if (error != nullptr) {
        error->clear();
    }
    return true;
}

}  // namespace mycpu
