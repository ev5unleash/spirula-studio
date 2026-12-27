# Changelog

## 1.0.0

Changes since v2026.11.27. Version 1.0 is tested by hand on Windows with an AMD
GPU. The Linux and macOS packages are not tested by hand.

### Behavior changes

- Building without `-DSS_BACKEND` now builds the Vulkan backend. CUDA is legacy:
  select it with `-DSS_BACKEND=cuda`.
- Release binaries have no built-in video decoder or encoder. Video and HEIC
  import need FFmpeg, and so does exporting an MP4 or WebM video; without it,
  export images or a GIF instead. `spirula encode` is not included, and
  `spirula sam video` stops with a message.
- The web viewer listens on this computer only. From another computer, use an
  SSH tunnel or `--viewer-host 0.0.0.0`, which has no password. Presets, resumed
  runs and saved settings cannot change the address.
- The viewer refuses requests from other sites, and pauses training by POST only.
- On Windows, helper programs are not taken from the current folder or from
  relative `PATH` entries. A finish command can no longer run a program from the
  current folder by bare name.
- A dataset folder or a preset from someone else can no longer run commands, name
  programs or models, or point outside the dataset. Spirula ignores those
  settings unless the preset is in your own preset folder, and logs each one.
  Reopening an older project also drops custom model paths, telemetry files and
  temporary folders; save them as a preset to keep them.
- Combined masks are written to `masks_combined/`; your own masks are never
  changed.
- Feature extraction removes only Spirula's own feature files from the output
  folder, and refuses an output folder that contains the input images. A run that
  is refused leaves earlier results in place.
- Clear deletes only folders Spirula made, and keeps one that may hold the only
  copy of a photo or mask. Re-do moves such a folder to `.spirula-before-redo/`
  in the project. Files you add by hand to a folder Spirula made are deleted with
  it, so keep your own files elsewhere.
- `extract_frames.py --mask 1` is removed; use `spirula sam`.

### Added

- Redesigned desktop interface.
- `spirula render`: render a camera project from the command line.
- Partitioning across several GPUs by measured device speed (experimental), and
  multiple geometry workers per GPU.
- Periodic validation during training, with early stopping.
- A global CPU thread limit.
- More 360 camera formats (GoPro 360, Xtra 360), dual fisheye stitching,
  equirectangular SLAM, per-lens camera models.
- DJI SRT telemetry and XMP GPS as reconstruction priors.
- Compressed model export, SOG v3, linear opacity PLY and per-splat refinement
  scores.
- Viewer backgrounds and skyboxes; spherical Voronoi skybox training.
- macOS 13 and 14.

### Changed

- Faster reconstruction, masking, evaluation and geometry estimation, and lower
  memory use in training.
- Some model weights are no longer downloaded for you: you choose a weights file
  on your disk. `spirula --licenses` prints the model licenses.
- Windows requires the Microsoft Visual C++ x64 Redistributable. Install it
  separately and unpack the zip into a new folder.
- Release packages include `NOTICE`, `LICENSE` and the third-party notices.
  `spirula --licenses` prints the program copyright, GPLv3 and component
  notices. Releases publish `SHA256SUMS`.
- A second run on a viewer port that is in use now fails on Windows.

### Fixed

- Clearing or redoing a project no longer deletes photos moved into it.
- **Save a Copy** in the mesh editor no longer overwrites another output from
  the same run. If a mesh save fails, Spirula restores the previous textures
  and glTF buffers it replaced.
- Saving an edited point cloud keeps its other columns and double precision.
  Overwrite refuses a PLY layout it cannot keep, and suggests saving a copy.
- Damaged PLY files are rejected with a clear error.
- Crashes on exit and on teardown, on Wayland pointer removal, and with empty
  views in 3DGUT and 2DGS.
- Metashape project names ending in `s`, `p` or `x`; RoMa cache cleanup on
  Windows; a ring around negative mask prompts.
- File locking on exFAT.

### Known limitations

- Masks left half-flipped by a cancelled run of an older version cannot be
  detected or repaired.
- Project folders made by older versions carry no marker, so Clear keeps them.
- About 20,000 photos need roughly 36 GB of RAM to reconstruct (an estimate, not
  measured).
- The macOS app is not notarized, and the Windows program is not code signed.
