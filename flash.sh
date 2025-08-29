#!/bin/bash

# 获取脚本所在目录（项目根目录）
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR" || { echo "Error: Failed to change to project root directory"; exit 1; }

# 获取项目名称（从项目根目录名）
PROJECT_NAME=$(basename "$SCRIPT_DIR")

# 检查参数
if [ "$1" == "elf" ]; then
    echo "Flashing .elf file..."
    if [ ! -f "build/${PROJECT_NAME}.elf" ]; then
        echo "Error: ${PROJECT_NAME}.elf not found in build directory!"
        echo "Please run './build.sh' first to build the project."
        exit 1
    fi
    openocd -f openocd.cfg -c "init" -c "reset init" -c "flash erase_sector 0 0 last" -c "program build/${PROJECT_NAME}.elf verify" -c "reset run" -c "shutdown"
elif [ "$1" == "elf-no-verify" ]; then
    echo "Flashing .elf file (without verification)..."
    if [ ! -f "build/${PROJECT_NAME}.elf" ]; then
        echo "Error: ${PROJECT_NAME}.elf not found in build directory!"
        echo "Please run './build.sh' first to build the project."
        exit 1
    fi
    openocd -f openocd.cfg -c "init" -c "reset init" -c "flash erase_sector 0 0 last" -c "program build/${PROJECT_NAME}.elf" -c "reset run" -c "shutdown"
elif [ "$1" == "bin" ]; then
    echo "Flashing .bin file..."
    if [ ! -f "build/${PROJECT_NAME}.bin" ]; then
        echo "Error: ${PROJECT_NAME}.bin not found in build directory!"
        echo "Please run './build.sh' first to build the project."
        exit 1
    fi
    openocd -f openocd.cfg -c "init" -c "reset init" -c "flash erase_sector 0 0 last" -c "program build/${PROJECT_NAME}.bin verify" -c "reset run" -c "shutdown"
elif [ "$1" == "bin-no-verify" ]; then
    echo "Flashing .bin file (without verification)..."
    if [ ! -f "build/${PROJECT_NAME}.bin" ]; then
        echo "Error: ${PROJECT_NAME}.bin not found in build directory!"
        echo "Please run './build.sh' first to build the project."
        exit 1
    fi
    openocd -f openocd.cfg -c "init" -c "reset init" -c "flash erase_sector 0 0 last" -c "program build/${PROJECT_NAME}.bin" -c "reset run" -c "shutdown"
elif [ "$1" == "build-and-flash" ]; then
    echo "Building and flashing project..."
    # 先构建项目
    ./build.sh Debug
    if [ $? -ne 0 ]; then
        echo "Build failed! Cannot flash."
        exit 1
    fi
    # 然后下载.elf文件
    echo "Build successful! Now flashing .elf file..."
    openocd -f openocd.cfg -c "init" -c "reset init" -c "flash erase_sector 0 0 last" -c "program build/${PROJECT_NAME}.elf verify" -c "reset run" -c "shutdown"
elif [ "$1" == "build-and-flash-no-verify" ]; then
    echo "Building and flashing project (without verification)..."
    # 先构建项目
    ./build.sh Debug
    if [ $? -ne 0 ]; then
        echo "Build failed! Cannot flash."
        exit 1
    fi
    # 然后下载.elf文件（跳过验证）
    echo "Build successful! Now flashing .elf file (no verification)..."
    openocd -f openocd.cfg -c "init" -c "reset init" -c "flash erase_sector 0 0 last" -c "program build/${PROJECT_NAME}.elf" -c "reset run" -c "shutdown"
elif [ "$1" == "help" ] || [ "$1" == "-h" ] || [ "$1" == "--help" ]; then
    echo "Usage: ./flash.sh [OPTION]"
    echo ""
    echo "Options:"
    echo "  elf                    Flash .elf file to STM32 (with verification)"
    echo "  elf-no-verify         Flash .elf file to STM32 (without verification)"
    echo "  bin                    Flash .bin file to STM32 (with verification)"
    echo "  bin-no-verify         Flash .bin file to STM32 (without verification)"
    echo "  build-and-flash       Build project first, then flash .elf file (with verification)"
    echo "  build-and-flash-no-verify  Build project first, then flash .elf file (without verification)"
    echo "  help, -h, --help      Show this help message"
    echo ""
    echo "Examples:"
    echo "  ./flash.sh elf                    # Download .elf file with verification"
    echo "  ./flash.sh elf-no-verify         # Download .elf file without verification"
    echo "  ./flash.sh bin                    # Download .bin file with verification"
    echo "  ./flash.sh bin-no-verify         # Download .bin file without verification"
    echo "  ./flash.sh build-and-flash       # Build and download with verification"
    echo "  ./flash.sh build-and-flash-no-verify  # Build and download without verification"
    echo ""
    echo "Note: Use *-no-verify options if you encounter verification errors."
    echo "      Make sure to run './build.sh' first if you haven't built the project yet."
    exit 0
else
    echo "Error: Invalid option '$1'"
    echo ""
    echo "Usage: ./flash.sh [elf|elf-no-verify|bin|bin-no-verify|build-and-flash|build-and-flash-no-verify|help]"
    echo "Run './flash.sh help' for more information."
    exit 1
fi

# 检查OpenOCD执行结果
if [ $? -eq 0 ]; then
    echo "Flash completed successfully!"
    echo "STM32 has been programmed and reset."
else
    echo "Error: Flash operation failed!"
    echo ""
    echo "Troubleshooting tips:"
    echo "  1. Check if OpenOCD is installed and accessible"
    echo "  2. Verify debugger is connected to STM32"
    echo "  3. Ensure STM32 is powered on"
    echo "  4. Check if openocd.cfg file exists and is correct"
    echo "  5. Try using *-no-verify options if verification fails"
    echo "  6. Check STM32 memory mapping and program validity"
    exit 1
fi
