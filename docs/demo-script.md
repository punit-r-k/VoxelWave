# VoxelWave demo script

**Length:** 90 seconds. **Build:** CPU preview, Raylib plus OpenMP. Use `OMP_NUM_THREADS=4 ./build/gui/voxelwave_app`, with `--scene minecraft_house` or `--scene double_slit` for prepared scenes.

| Time | Show | Say |
|---|---|---|
| 0–10 s | Start paused on the default pulse. Point to the signed color scale and physical time. | “VoxelWave is a C++17 sandbox for two-dimensional scalar waves. The editor shows values from the same solver I use in my headless tests.” |
| 10–25 s | Paint a short wall. Erase a block. Press N, Space and R. | “Each block compiles to a region of numerical samples. The wall samples stay at zero. Editing resets the field so geometry and buffers remain consistent.” |
| 25–40 s | Run the house and compare the near and far probes. Show the slit scene and its spreading field past the opening. | “A driven source adds a small increment after the stencil, then the probe samples the rotated field. The right panel shows normalized amplitude over simulated time.” |
| 40–55 s | Press B in an OpenMP build. Run a few batches and point to update throughput and FPS. | “The same stencil runs across independent row chunks, with a barrier before the fields rotate. Backend changes reset the fields. Separate Tesla T4 tests verified CUDA correctness and measured throughput.” |
| 55–75 s | Show the throughput and scaling figures, then the standing-mode accuracy table. | “The standing-mode error dropped about fourfold on each refinement. Four-thread OpenMP reached 3.66× at 512² across five repeats. At 2048², column traversal took 12.59× as long as row traversal.” |
| 75–90 s | End on the house and identify the tests, report and raw data. | “This is an idealized scalar model. The report and CSVs show how the workload, numerical error and timing boundaries were controlled, and the measured results on the Tesla T4.” |

For the CUDA segment, show the [Serial](../results/c7/kaggle-editor-serial.png) and [CUDA](../results/c7/kaggle-editor-cuda.png) captures of the same house scene. The CUDA capture shows step 8. The headless 1024² benchmark measured 5.303 s serial, 2.140 s with four-thread OpenMP, and 0.0674 s with CUDA for 1000 steps on that Kaggle host. The existing video documents the earlier CPU preview.

[Captioned 90-second CPU-preview recording](../results/c7/voxelwave-cpu-preview.mp4) · [1024² OpenMP editor capture](../results/c7/house-1024.png) · [House screenshot and traces](../spec/checkpoints/C3.md) · [Measured figures](../results/figures) · [Technical report](technical-report.md)
