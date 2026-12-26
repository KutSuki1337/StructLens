# StructLens

[![Windows](https://github.com/KutSuki1337/StructLens/actions/workflows/windows.yml/badge.svg)](https://github.com/KutSuki1337/StructLens/actions/workflows/windows.yml)
[Download Windows builds](https://github.com/KutSuki1337/StructLens/releases) · [Report a bug](https://github.com/KutSuki1337/StructLens/issues/new/choose)

Inspect a C++ record as you type. Compare MSVC x86 and x64 layouts from either executable. Built with C++23, Dear ImGui and Direct3D 11.

## Try it

Extract the ZIP and open StructLens.exe. Paste this into the left pane.

~~~cpp
struct Event {
    char kind;
    void* owner;
    int count;
};
~~~

With pack 8, x64 takes 24 bytes including 11 bytes of padding. Enable **Reorder preview** to fit the same fields into 16 bytes. Switch to x86 to see a 12-byte record. Changing order can break an ABI or a file format. The preview leaves the editor untouched.

Each row represents 16 bytes. Mint rules mark 64-byte boundaries assuming an aligned base. Hover for the absolute offset. The table shows decimal offsets. **Copy C++ layout** exports the selected order with packing and a size assertion. Copy your work before closing.

## Supported declarations

One named struct, one member per declaration. Use bool, char, wchar_t, short, int, long, float, double, size_t, fixed-width integers, pointers and one-dimensional arrays with decimal bounds. Line comments are supported. Select packing 1, 2, 4 or 8 in the toolbar. Limits are 256 fields and 16 KiB of input.

This is a layout model for a subset of C++, not a compiler. No bit-fields, inheritance, nested definitions, unions, macros or alignas. Supply declarations for external pointer types yourself. Verify exported code with your target compiler.

## Build and test

Install Git, CMake 3.24+ and Visual Studio 2022 or newer with Desktop development with C++ and Windows SDK. The first configure fetches a pinned Dear ImGui revision.

~~~powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\StructLens.exe
~~~

For 32-bit Windows use -A Win32 in a separate build directory. MIT licensed. Win32/DX11 integration adapted from the Dear ImGui example under IMGUI-LICENSE.txt.
