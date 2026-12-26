## StructLens 0.1.0 for Windows

Inspect C++ member offsets, alignment and wasted bytes as you type. Switch between x86 and x64, experiment with packing, or preview a smaller layout without rewriting your input.

- Explore a color-coded byte map with 64-byte cache-line markers.
- Hover over a byte to identify its field and offset.
- Copy the displayed declaration with a compile-time size check.

Choose **StructLens-x64.zip** for 64-bit Windows or **StructLens-x86.zip** for 32-bit Windows. Extract and run StructLens.exe. Both builds model both targets. The binaries are unsigned.

This first release handles flat records with scalar fields, pointers and fixed arrays. See the README for limits. The editor does not save sessions.
