# Build (CMake)

## Dependencies

OpenCAD is split into clean libraries:

- `opencad_base` / `opencad_core` are pure C++ (no Qt)
- `opencad_storage` persists Documents (preferred: JsonCpp)
- `opencad_vcs` provides local commit/log/diff/checkout (JsonCpp)
- `OpenCADStudio` is the only Qt UI target

### Recommended: vcpkg

Install dependencies:

- `jsoncpp`
- `boost-uuid` (enables UUIDv4 IDs + SHA1 hashing; otherwise OpenCAD falls back)

Example (classic mode):

```bash
vcpkg install jsoncpp boost-uuid
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

## Options

- `OPENCAD_USE_JSONCPP` (default ON): uses JsonCpp for storage (and required for VCS)
- `OPENCAD_USE_BOOST` (default ON): uses Boost for UUID generation + SHA1 hashing when available

If you cannot install JsonCpp, disable these layers:

```bash
cmake -S . -B build -DOPENCAD_ENABLE_VCS=OFF -DOPENCAD_ENABLE_STORAGE=OFF
```
