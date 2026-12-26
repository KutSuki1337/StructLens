## StructLens 1.0.0 for Windows

Import a self-contained C++ header, inspect how MSVC lays out the record and save the analysis as a .slens project.

### Try it in a minute

Extract the ZIP and open StructLens.exe. Choose **Import header** and select **examples/Particle.hpp**. Inspect the base class and template buffer, then switch between x86 and x64 to see the owner pointer move. Save with Ctrl+S or reopen the included **examples/Particle.slens** with Ctrl+O.

### New in 1.0

- typedef and using aliases, explicit alignas on records and fields
- Single and multiple non-virtual inheritance with navigable bases
- Nested record templates with type and integer arguments
- UTF-8 header import with common guard and comment handling
- Versioned projects that preserve source, architecture, packing and reorder preference

Both portable binaries analyze both targets. Choose x86 for 32-bit Windows or x64 for 64-bit Windows. SHA256SUMS.txt lists both archives. The executables are unsigned.

The built-in parser models a subset of C++. Headers need self-contained declarations. Virtual and empty bases, arbitrary preprocessing and template metaprogramming are outside the supported subset. See the bundled README for details.
