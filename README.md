# RSQRT

A tool to visualize the behavior of the `Q_rsqrt` algorithm and perform speed benchmarking.

### Sample Calls


| Command | Iterations | Mode |
| :--- | :--- | :--- |
| `RSQRT 10000 color` | 10,000 | **Color** |
| `RSQRT 10000` | 10,000 | **Grayscale** |

> [!TIP]
> Depending on your CPU, you may need to **increase the iteration count** to get a meaningful result from the benchmarks.

---

### Compilation
To compile using [Open Watcom 2.0](https://github.com/open-watcom/open-watcom-v2?tab=readme-ov-file):

```bash
wcl386 -l=dos4g -fpi rsqrt.c
```

---
### Fast Inverse Square Root Visualizer
You can run the [Visualizer](https://bitsundbolts.github.io/RSQRT/RSQRT.html) right here on github.
