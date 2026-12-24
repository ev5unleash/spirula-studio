# Contributing

## Build

```bash
bash build_develop.bash -DSS_BACKEND=vulkan   # Linux -> build_vulkan/
build_develop.bat -DSS_BACKEND=vulkan         # Windows -> build_vulkan\
```

macOS uses `build/` in place of `build_vulkan/`, here and below.
Prerequisites and options: [docs/build.md](docs/build.md).

## Test

```bash
cmake -E chdir build_vulkan ctest -L headless --output-on-failure --no-tests=error
```

CI also runs most of the source checks in `tools/check_*.sh`. Run one by hand with, for
example, `bash tools/check_private_paths.sh`.

## Private data

Do not commit local dataset paths, private capture names, personal directory
layouts or real locations. Academic dataset names such as Mip-NeRF 360 are fine.

## Reporting

This fork has no issue tracker; reach its owner through the
[GitHub profile](https://github.com/ev5unleash). Report a security problem as
described in [SECURITY.md](SECURITY.md), not publicly.
