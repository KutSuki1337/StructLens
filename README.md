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

Each row represents 16 bytes. Mint rules mark 64-byte boundaries assuming an aligned base. Hover for the absolute offset. The table shows decimal offsets. **Copy C++ layout** exports the selected order with packing and a size assertion. Use **Save** to keep a project between sessions.

## Import and projects

Select **Import header** and choose `examples/Particle.hpp`. The table shows the base subobject at offset 0, the float buffer at 4 and mass at 16. The owner pointer starts at 24 for x64 and 20 for x86. Click the base or buffer to navigate inside it.

The importer reads one self-contained UTF-8 header (.h, .hpp, .hh or .hxx). It removes comments, #pragma once, conventional #ifndef guards and includes for cstdint, cstddef, stdint.h and stddef.h. Other directives are rejected. It does not recursively read dependencies. The editor holds the normalized declarations. The original header stays unchanged.

| Action | Shortcut | Result |
| --- | --- | --- |
| Open | Ctrl+O | Load a .slens file, including the bundled Particle.slens |
| Save | Ctrl+S | Save editor text, target architecture, packing and reorder preference |
| Save as | Ctrl+Shift+S | Create a separate project |

A star in the title indicates unsaved edits. You can save incomplete declarations. Files use a versioned UTF-8 text format. Imports are independent snapshots. Opening a project restores its saved source even if the original header has changed.

## Supported declarations

The last top-level struct, class, union or explicit template instantiation is the inspected record. Define its dependencies first or directly inside it. Select a member marked **>** to drill down, change the array index and use **Back** to return. The path shows the absolute byte offset. Table offsets are local to the current record.

~~~cpp
struct Header { unsigned kind : 4; unsigned flags : 5; unsigned length : 7; };
union Payload { float value; uint32_t raw; char bytes[4]; };
struct Packet { Header headers[2]; Payload data; void* owner; };
~~~

- **Union member** chooses which alternative the byte map displays. The table keeps all alternatives at offset zero. Anonymous records appear as expandable groups.
- **Bits** shows inclusive positions in the allocation unit. Colored segments run from low to high bits within each byte. Hover for a field name. Bytes is the shared storage size, so adding rows can double-count storage. Unnamed fields and zero-width barriers are supported.
- **Local padding** excludes holes inside child records and unused bits. The reorder preview is available only for a single flat struct without bit-fields. Export from the root includes all definitions.
- Use one member per declaration. Supported types include bool, char, wchar_t, short, int, long, long long, float, double, size_t, fixed-width integers, pointers and one-dimensional arrays with decimal bounds. Line comments are supported. Select packing 1, 2, 4 or 8 in the toolbar.
- **Aliases** support single-name typedef and using declarations for scalars, pointers and records, including anonymous typedef structs. Function pointers and array aliases are outside the grammar.
- **Alignment** supports alignas on members and records using decimal powers of two up to 8192 or known scalar and record types.
- **Inheritance** supports single and multiple non-virtual data bases in declaration order. Access labels are accepted. Empty base optimization, virtual functions and virtual inheritance are unsupported.
- **Templates** support record definitions with named type parameters and integer parameters such as `template<class T, int N> struct Buffer { T values[N]; };`. Use a concrete member or append `template struct Buffer<float, 3>;` to inspect an instantiation. Nested instances are supported. No variadics, default arguments, partial specializations or expression evaluation.
- Limits are just under 256 KiB of input, 256 fields per record, 32 inline nesting levels and 1 MiB per record. The parser models a C++ subset. It does not evaluate macros, arbitrary constant expressions or member functions. Supply declarations for external pointer types yourself. Verify layout on your target compiler.

## Build and test

Install Git, CMake 3.24+ and Visual Studio 2022 or newer with Desktop development with C++ and Windows SDK. The first configure fetches a pinned Dear ImGui revision.

~~~powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\StructLens.exe
~~~

For 32-bit Windows use -A Win32 in a separate build directory. MIT licensed. Win32/DX11 integration adapted from the Dear ImGui example under IMGUI-LICENSE.txt.
