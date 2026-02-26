# OpenCAD Architecture (Industrial Baseline)

This repository is being refactored towards a commercial-grade structure.

## Layering

- **opencad_base**: error handling primitives (`Status`, `Result<T>`), version macros, and cross-cutting build hygiene.
- **opencad_core**: kernel layer. Qt-free. Owns `Document`, `DocumentObject`, `Feature`, regeneration graph, and stable IDs.
- **opencad_storage**: persistence layer. Currently uses QtCore for JSON & atomic save (`QSaveFile`). Encodes/decodes documents via `DocumentJsonCodec`.
- **opencad_vcs**: repository layer. Provides commit/log/diff/checkout over snapshots.
- **apps/**: UIs. Qt Widgets.

## Design rules

1. **Kernel must not depend on Qt** (or any UI framework). Only `apps/` (and temporarily `opencad_storage`) may depend on Qt.
2. **Stable IDs**: every `DocumentObject` has an `ObjectId` (32-hex) that is preserved through save/load.
3. **Explicit error propagation**: use `Status`/`Result<T>` for IO and regeneration failures; no silent partial failures.
4. **No JSON in kernel**: serialization belongs in `opencad_storage`.

## Build toggles

- `OPENCAD_ENABLE_STORAGE` / `OPENCAD_ENABLE_VCS` let you build just the kernel without Qt.
- `OPENCAD_BUILD_STUDIO` enables the GUI.

