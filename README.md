# myCPU-LA：LoongArch 指令集模拟器

> 从零实现的 LoongArch LA64 教学模拟器，支持五级流水线、UART 外设、GDB 调试和 Web 可视化

## 项目简介

本项目是一个 LoongArch 64 位指令集架构（LA64）的 C++ 指令集模拟器，支持 ELF64 可执行文件的加载与运行。项目实现了五级流水线（取指→译码→执行→访存→写回），包含分支预测、TLB/MMU 内存管理、UART/Timer 外设模拟等核心功能。

## 核心特性

- **指令集支持**：35+ 条基础整数指令，含 CSR 寄存器操作
- **五级流水线**：IF → ID → EXE → MEM → WB，支持数据前递与冒险处理
- **分支预测**：BTB + 2-bit 饱和计数器
- **内存管理**：TLB + MMU + I-Cache，支持地址合法性检查
- **外设模拟**：UART 串口输出、Timer 定时器
- **ELF 加载**：ELF64 PT_LOAD 段解析与加载
- **GDB 调试**：最小 GDB Remote Serial Protocol 桩
- **差分测试**：PC/GPR/CSR 快照比对
- **Web 看板**：可视化流水线状态与 JSON 导出

## 快速开始

```bash
# 构建
mkdir build && cd build
cmake .. && make -j$(nproc)

# 单步模式运行
./mycpu-la --mode single --elf ../tests/hello.elf

# 流水线模式 + 追踪
./mycpu-la --mode pipeline --trace --elf ../tests/hello.elf

# 演示模式
./mycpu-la --demo
```

## 项目结构

```
.
├── README.md
├── CMakeLists.txt / Makefile
├── src/
│   ├── cpu/          # CPU 核心（流水线、译码、执行、CSR）
│   ├── mem/          # 内存管理（MMU、TLB、I-Cache、ELF加载）
│   ├── device/       # 外设（UART、Timer）
│   ├── debug/        # 调试工具（GDB桩、Trace、Stats、DiffTest）
│   ├── cli/          # 命令行参数解析
│   ├── util/         # 工具类（日志、位操作）
│   └── main.cpp      # 主入口
├── tests/            # 测试程序和脚本
├── webviz/           # Web 可视化看板
└── docs/             # 结项文档（技术报告、PPT草案等）
```

## 文档

详细文档见 `docs/` 目录：

- `docs/README.md` — 结项交付入口
- `docs/02_完整项目技术报告.md` — 主报告
- `docs/08_测试结果汇总.md` — 测试结果

## 环境要求

- C++17 兼容编译器
- CMake 3.16+
- Linux / Windows（GDB 桩仅 Windows）

## 许可证

本项目为课程设计，仅用于学术交流与学习参考。
