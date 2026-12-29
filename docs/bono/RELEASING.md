# Build and release Bono

Set PYTHON, JIELI_TOOLCHAIN and AC79_SDK to the Python interpreter, JieLi compiler directory and pinned AC79 SDK checkout. The linker and compiler setup is described in the inherited [build guide](../tono/BUILD.md). From the repository root run:

```sh
bash ambplus/build.sh --release 0.6.1-opt
```

Set the source version in `firmware/src/tono_version.h` for a new release. The build checks the requested version and the application slot. Bono’s package and running application report FM-1_992. The package includes the inherited Felucca update loader. Each public tag is `v<version>`.

Package the checked firmware, source from the tagged tree, sources lock, notices, checksums, test card and test results. Include the matching macOS emulator with VERSION and launch.sh. Boot the distributed image using a fresh, disposable emulator state. Verify the public downloads against their SHA-256 checksums. Keep recordings, backups and emulator save files outside distribution archives.
