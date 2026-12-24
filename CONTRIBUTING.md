# Contributing

## Build

```bash
bash build_develop.bash -DSS_BACKEND=vulkan   # Linux -> build_vulkan/
build_develop.bat -DSS_BACKEND=vulkan         # Windows -> build_vulkan\
```

Prerequisites and options: [docs/build.md](docs/build.md).

## Test

```bash
cmake -E chdir build_vulkan ctest -L headless --output-on-failure --no-tests=error
```

CI also runs the source checks in `tools/check_*.sh`. Run one by hand with, for
example, `bash tools/check_private_paths.sh`.

## Private data

Do not commit local dataset paths, private capture names, personal directory
layouts or real locations. Academic dataset names such as Mip-NeRF 360 are fine.

## Reporting

Open an issue for a bug. Report a security problem as described in
[SECURITY.md](SECURITY.md), not in an issue or pull request.
