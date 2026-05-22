cmake_minimum_required(VERSION 3.16)
project(mycpu_la LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_executable(mycpu_la
  src/main.cpp
  src/cli/options.cpp
  src/cpu/cpu.cpp
  src/cpu/pipeline.cpp
  src/cpu/decode.cpp
  src/cpu/execute.cpp
  src/cpu/csr.cpp
  src/cpu/exception.cpp
  src/cpu/branch_predictor.cpp
  src/mem/memory.cpp
  src/mem/mmu.cpp
  src/mem/tlb.cpp
  src/mem/icache.cpp
  src/mem/elf_loader.cpp
  src/device/uart.cpp
  src/device/timer.cpp
  src/debug/trace.cpp
  src/debug/stats.cpp
  src/debug/difftest.cpp
  src/debug/gdb_stub.cpp
  src/util/log.cpp
)

target_include_directories(mycpu_la PRIVATE src)

if(MSVC)
  target_link_options(mycpu_la PRIVATE /STACK:16777216)
  target_link_libraries(mycpu_la PRIVATE ws2_32)
endif()
