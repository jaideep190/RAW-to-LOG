<div align="center">
<img src="DNGViewer/assets/icon.ico" width="80" height="80" />

# RAWtoLOG

**Convert RAW stills to log color space for professional color grading.**

Windows &nbsp;·&nbsp; C++17 &nbsp;·&nbsp; MIT License

[![Download](https://img.shields.io/github/v/release/jaideep190/RAW-to-LOG?label=Download&style=flat-square)](https://github.com/jaideep190/RAW-to-LOG/releases/latest)
</div>

---

## Overview

Video cameras shoot in log. Colorists grade in log. LUTs are built for log.

When a photographer shoots alongside a video crew, their RAW stills are the only thing in the edit that isn't in log color space. Lightroom bakes a tone curve into every export. Capture One does the same. There is no tool in the photography ecosystem that gives you a true, flat, log-encoded still - the kind a colorist can actually work with.

RAWtoLOG is that tool. It decodes DNG files to linear light, applies professional logarithmic encoding, and hands you a file that slots directly into a DaVinci Resolve timeline, a LUT pipeline, or any color grading workflow - matching your video footage in the grade.

---
## Screenshots

![Main Interface](DNGViewer/screenshots/ss1.png)
![Filmstrip](DNGViewer/screenshots/ss2.png)

## What You Get

- **True linear decode** - RAW data pulled straight from the sensor, no tone curves, no camera processing
- **Cineon log encoding** - the same math used in professional film and video pipelines
- **Per-image control** - exposure adjustment (−4 to +4 stops) and log settings applied independently per image
- **Filmstrip interface** - import multiple DNGs, flip between them, preview in real time
- **Full resolution export** - PNG or TIFF at native sensor resolution, ready for grading

---

## Who It's For

Photographers. The ones who shoot RAW, care about their color, and want the same grading control over their stills that video editors have had for years. You shouldn't need a video production pipeline or a $300 software suite to apply a LUT properly to a photo.

---

## Pipeline

```
DNG  →  Linear decode (LibRaw)  →  Exposure adjust  →  log encode  →  PNG / TIFF
```

No tone curves. No auto-brightness. No camera profile baked in. Just linear light, mathematically encoded to log.

---

## Building From Source

**Requirements**
- Windows 10 or 11
- Visual Studio 2022 with C++ Desktop Development workload
- vcpkg at `C:\vcpkg`

**Setup**
```bash
vcpkg install libraw:x64-windows
vcpkg integrate install
```

**Build**
1. Open `DNGViewer.sln`
2. Set configuration to `Release | x64`
3. `Ctrl+Shift+B`

---

## Upcoming Features

- Additional log formats - LogC3, S-Log3, V-Log
- .cube LUT support for applying grades directly in the app
- White balance controls (Kelvin / Tint)
- Batch export
- Zoom and pan in viewport
- Filmstrip scrolling for large imports

---

## License

MIT - free to use, modify, and distribute.