## StructLens 0.2.0 for Windows

Inspect nested C++ records, overlapping union members and individual bits in a shared allocation unit.

Open the built-in Packet example. Select headers and move the array index to 1 to inspect the second Header. Go back, open data and switch between three interpretations of the same four bytes. Hover over the split byte at offset 8 to inspect mode and state.

- Named and inline structures, arrays of records and anonymous unions
- MSVC bit-field packing with unnamed fields and zero-width barriers
- Absolute offsets in navigation, local offsets in the member table and export of complete definitions
- Higher contrast controls and independent scrolling for large byte maps

Download StructLens-x64.zip or StructLens-x86.zip, extract it and start StructLens.exe. Both builds model either architecture. Binaries are unsigned. Copy your source before closing.

See the README for syntax limits. Reordering is restricted to flat structs to preserve complex layouts.
