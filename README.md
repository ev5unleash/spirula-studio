<div align="center">

![](assets/banner.png)

# Spirula Studio

![GPLv3 License](https://img.shields.io/badge/License-GPLv3-blue.svg)&nbsp;
![GitHub Releases](https://img.shields.io/github/v/release/ev5unleash/spirula-studio)&nbsp;
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-blue)

[**Download**](https://github.com/ev5unleash/spirula-studio/releases/) &#8226;
[**Build from Source**](#build-from-source) &#8226;
[**Gallery**](#gallery) &#8226;
[**Web Viewer**](https://harry7557558.github.io/spirula-studio/viewer/) (original project)

</div>

Spirula Studio trains 3D Gaussian Splatting models &ndash; from raw photo/video to splat to textured mesh &ndash; in one self-contained binary. No Python/PyTorch, no separate COLMAP install. Runs on NVIDIA, AMD, Intel, and Apple GPUs via Vulkan, trains 10M full-SH Gaussians in 8 GB VRAM, and has native support for fisheye and 360° cameras.

<div align="center">

![Spirula Studio - Open Source 3D Gaussian Splatting Pipeline](https://spirula.studio/assets/video/spirula-studio-hero.webp?md5=0ff79909f5c779509664da20b9f9dd61)

<sup>Dataset credit: [Garage](https://www.kaggle.com/datasets/simonbethke/garage) by Simon Bethke (CC BY-SA 4.0); Flight Systems and Control Lab at UTIAS; MegaDepth-X; Mip-NeRF 360.</sup>

</div>

## Features

- Cross vendor support via Vulkan compute &ndash; Runs on **NVIDIA, AMD, Intel, and Apple** GPUs

- One strategy combining advantages of **MCMC/IGS+/MRNF** &ndash; Sharper results, fewer floaters, from objects to large scenes

- Extreme **VRAM efficiency** with quantized training &ndash; Up to 10 million SH3 Gaussians in 8GB VRAM

- Native **360° camera** and **equirectangular** support &ndash; Load a dataset and train, no undistortion needed

- Modified **Bilateral grid** and **PPISP** for exposure/WB correction &ndash; Improving quality without unwanted color shift or darkening

- Built-in **lightning-fast SfM**, **AI masking**, frame extraction from videos &ndash; No need to wait for COLMAP or run separate scripts

- Depth/normal, meshing, skybox, linear color... And more.

<!-- ## News

# TODO: keep it up to date

- **September 23, 2026: Editing and rendering features** &ndash; Editing features for 3DGS models, sparse reconstructions, meshes, and masks have been added, along with support for exporting image and video renders.

- **September 10, 2026: Metric scale** &ndash; The dataset creation module now uses telemetry metadata in common video and image formats to recover metric scale and orientation, addressing the popular report that reconstruction results are too large/small or tilted.

- **September 3, 2026: LoMa feature support** &ndash; The SfM module now supports [LoMa](https://github.com/davnords/LoMa) for feature detection and matching on difficult datasets.

- **August 14, 2026: macOS support** &ndash; Support for training on macOS/Apple Silicon has been validated. The app can now be downloaded from [Releases page](https://github.com/ev5unleash/spirula-studio/releases/).

- **August 8, 2026: Multilingual support** &ndash; Multilingual support has been added, available to both GUI and CLI. Supported languages: English, 日本語, 简体中文, 繁體中文, 한국어, Deutsch, Français, Español, Português, Italiano, Nederlands, Русский, Türkçe. -->


## Download

Binaries for Windows, Linux, and macOS can be downloaded from [Releases page](https://github.com/ev5unleash/spirula-studio/releases/). Select the one for your platform.

v1.0 is tested by hand on Windows with an AMD GPU. The Linux and macOS packages are not tested by hand.

First launch:

- **Windows:** install or update the [Microsoft Visual C++ x64 Redistributable](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist). Unzip into a new folder so old runtime DLLs cannot override the installed version, then double-click `spirula.exe`. The program is not code signed; if SmartScreen stops it, choose *More info*, then *Run anyway*. Vulkan comes with your GPU driver.
- **macOS** (13 or newer, Apple silicon): open the `.dmg` and drag the app to Applications. It is not notarized, so the first launch is blocked; allow it under *System Settings > Privacy & Security > Open Anyway*.
- **Linux:** needs glibc 2.38 or newer (e.g. Ubuntu 24.04), the Vulkan loader, libgomp and libOpenGL. Unzip, then run `chmod +x spirula && ./spirula`.

To import video, install [FFmpeg](https://ffmpeg.org/download.html) and put it on your `PATH`: the release binaries have no built-in video decoder. HEIC photos need FFmpeg 7.0 or newer and lose their EXIF in the conversion.

Reconstruction needs more memory and time as the photo count grows. The largest run on record is the author's [12,580 images](src/sfm/README.md), which peaked at 22.7 GB of RAM; it was not repeated for v1.0. About 20,000 photos need roughly 36 GB of RAM (an estimate, not measured).

If you are training on remote/cloud GPUs, you may use the CLI &ndash; Run `spirula --help` for details. By default, `spirula train` command will serve a viewer on an HTTP port, one you can forward over ssh and view training progress in your web browser. The viewer listens on this computer only; to open it from another computer use an SSH tunnel, or pass `--viewer-host 0.0.0.0` (there is no password). Training keeps the viewer open after it finishes, until you press Ctrl-C; scripts should pass `--keep-viewer-alive 0`. On Windows, a `--finish-command` cannot run a program from the current folder by bare name.

<!-- Pre-release nightly builds generated by CI runs can be found at [GitHub Actions](https://github.com/harry7557558/spirula-studio/actions) (may require GitHub login to download). -->

## Build from source

To build from source, Spirula Studio provides two backends:

- **Vulkan (default, recommended):** The cross-platform and cross-vendor option. Most tested. Works on all major GPUs. Faster to build and produces smaller binary.

- **CUDA (legacy):** For CUDA-capable NVIDIA GPUs; select it with `-DSS_BACKEND=cuda`.

Both provide the same training and meshing functionality. CUDA backend may be faster or slower than Vulkan depending on GPU driver. Vulkan backend can be slightly more VRAM efficient in some cases.

| Backend | GPU/Vendor Support | Platform Support | Dependencies | Additional Features |
|--------|--------|--------|--------|--------|
| Vulkan (default) | NVIDIA, AMD, Intel, Apple Silicon | Windows, Linux, macOS | Vulkan/MoltenVK, CMake/Ninja | Native support for SfM, frame extraction from videos, and AI masking |
| CUDA (legacy) | Most NVIDIA GPUs | Windows, Linux | CUDA, CMake/Ninja | - |

<details>

<summary>Details for building the Vulkan backend</summary>

<br/>

Make sure you have Vulkan SDK installed. On macOS, MoltenVK is automatically fetched by CMake. Clone the repository and run the commands:

### Windows with MSVC:

```bat
cd spirula-studio\
.\build_develop.bat -DSS_BACKEND=vulkan -DSS_ENABLE_PATENTED=ON
```

If it builds successfully, you get `build_vulkan\spirula.exe`.

### Windows with GCC/Clang:

```bat
cd spirula-studio\
cmake -G Ninja -B build_vulkan -DCMAKE_BUILD_TYPE=Release -DSS_BACKEND=vulkan -DSS_ENABLE_PATENTED=ON -DCMAKE_MAKE_PROGRAM=Ninja
cmake --build build_vulkan -j
```

Pass `-DCMAKE_C_COMPILER` and `-DCMAKE_CXX_COMPILER` to the first `cmake` command if needed.

If it builds successfully, you get `build_vulkan\spirula.exe`.

### Linux:

```bash
cd spirula-studio/
bash build_develop.bash -DSS_BACKEND=vulkan -DSS_ENABLE_PATENTED=ON
```

If it builds successfully, you get `build_vulkan/spirula` binary.

### macOS:

```bash
cd spirula-studio/
bash build_develop.bash -DSS_BACKEND=vulkan -DSS_ENABLE_PATENTED=ON
cmake --build build --target macos_app
cmake --build build --target macos_dmg
```

macOS has only the one backend, so it builds into `build/` rather than into a per-backend tree. If it builds successfully, you get `build/spirula` binary similar to Linux. Additionally, it wraps that binary in a double-clickable `build/Spirula Studio.app`, as well as disk image `build/Spirula Studio.dmg`. MoltenVK is statically linked by default and will run on a Mac without dependency installed.

### Notes regarding third-party licensing

`-DSS_ENABLE_PATENTED=ON` enables decoding video on the GPU instead of shelling out to ffmpeg (about 15x faster frame extraction, and without need to install ffmpeg). However, AVC/HEVC bitstream parsers carry third-party patent exposure. If you turn this on, you are responsible for ensuring compliance with local patent laws regarding AVC/HEVC playback.

Masking with SAM 2.1 needs a checkpoint, which the GUI downloads on first use and caches; `spirula --licenses` prints its license and those of the other models Spirula can download. Some models are never downloaded: SAM 3, MoGe-2 and MoGe-3, Metric3D v2, RoMa v2, LoMa and FlexGlue read a weights file you choose on your disk, in the app or with `spirula weights set <model> <file>`. You are responsible for checking that a file's license allows your use of it. MoGe weights (MoGe-2, the default geometry model, and MoGe-3; Marigold uses MoGe-2 too) are CC BY-NC-SA 4.0: non-commercial use only. Checkpoints in PyTorch, safetensors or ONNX form are read where the model supports it, and a file that matches no published download is used with a warning.

</details>

<details>

<summary>Details for building the CUDA backend (legacy)</summary>

<br/>

Make sure you have a recent version of CUDA installed. On Windows, you also need MSVC compiler compatible with your CUDA version. Clone the repository and run the commands:

### Windows:

```bat
cd spirula-studio\
.\build_develop.bat -DSS_BACKEND=cuda
```

If it builds successfully, you get `build_cuda\spirula.exe`.

### Linux:

```bash
cd spirula-studio/
bash build_develop.bash -DSS_BACKEND=cuda
```

If it builds successfully, you get `build_cuda/spirula` binary.

</details>

If a compiler warning stops the build, pass `-DSS_WARNINGS_AS_ERRORS=OFF` to the `build_develop` command, and consider reporting the warning.

## Gallery

You can find some professional-quality splats trained by Spirula Studio from [Megascapes Library](https://library.getmegascapes.com/) and their [SuperSplat page](https://superspl.at/user/megascapes).

Collection of splats created by the users of Spirula Studio can also be found on [SuperSplat page](https://superspl.at/explore/software/spirula-studio).

Some splats created by the author of Spirula Studio can also be found on my [SuperSplat page](https://superspl.at/user?id=harry7557558).

## Trivia

Spirula Studio (formerly spirulae-splat) is named after the now-inactive project [spirulae](https://github.com/harry7557558/spirulae), which was named after the [deep-ocean cephalopod mollusk](https://en.wikipedia.org/wiki/Spirula).

This repository is a fork of [Spirula Studio](https://github.com/harry7557558/spirula-studio), which harry7557558 maintains almost entirely alone. The fork has no issue tracker; reach its owner through the [GitHub profile](https://github.com/ev5unleash). To report a security problem, see [SECURITY.md](SECURITY.md).

## License

[GNU GPL version 3](LICENSE). Copyright (C) 2024-2026 harry7557558 and contributors; changes in this fork are copyright (C) 2026 ev5unleash. Notices for bundled components are in [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).

<!-- If you want to sponsor Spirula Studio, you may use [GitHub sponsor](https://github.com/sponsors/harry7557558) for voluntary donation. For custom arrangements, please reach out to me. -->
