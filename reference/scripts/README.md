# Dataset Preparation Scripts

Scripts I use to prepare datasets for Spirula Studio as well as other nerfstudio methods.

Mostly tested on Ubuntu 20.04 and 22.04.


## Image extraction from video

Extract frames from a video, pick ones with minimum motion blur. Run `python3 extract_frames.py --help` for details.

After extracting frames, you can use `run_colmap.bash` to process datasets into nerfstudio format. You may edit the bash script to customize it for your needs.

### Generating segmentation masks

For captures with a moving object or background, use Spirula Studio's mask
editor on the extracted frames. `extract_frames.py` does not generate masks.


## Coloring GLOMAP reconstructions

GLOMAP outperforms COLMAP in many datasets, but by default, the generated point clouds don't have color, which can be a minor issue for some Gaussian splatting methods. Use `glomap_color.py` to color the point cloud after running reconstruction.


