# Starbow

[![GitHub Sponsors](https://img.shields.io/github/sponsors/makarov-mm?style=flat&logo=github)](https://github.com/sponsors/makarov-mm)
[![License](https://img.shields.io/badge/license-MIT-blue)](LICENSE)
![C++](https://img.shields.io/badge/C%2B%2B-00599C)
![Qt](https://img.shields.io/badge/Qt-41CD52?logo=qt&logoColor=white)
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-informational)
[![LinkedIn](https://img.shields.io/badge/LinkedIn-0A66C2?logo=linkedin&logoColor=white)](https://www.linkedin.com/in/makarov-mm/)
[![Threads](https://img.shields.io/badge/Threads-000000?logo=threads&logoColor=white)](https://www.threads.net/@m.m.makarov)
[![Instagram](https://img.shields.io/badge/Instagram-E4405F?logo=instagram&logoColor=white)](https://www.instagram.com/m.m.makarov/)

Flight through a starfield at relativistic speed: aberration, Doppler shift,
headlight beaming and the Terrell-Penrose distortion — all four textbook
effects of special relativity, live, with a beta slider up to 0.995.

![preview](preview.png)

## Physics (c = 1)

- **Aberration.** A star at angle θ from the direction of motion appears at
  `cos θ' = (cos θ + β) / (1 + β cos θ)`. As β grows the whole sky collapses
  into a shrinking forward cone.
- **Doppler.** For the observed direction, `D = 1 / (γ(1 − β cos θ'))`.
  A blackbody stays a blackbody under Doppler shift with `T' = D·T`, so star
  colors are exact: temperature is shifted, then mapped to RGB via a
  Planckian-locus fit. Stars ahead turn blue-white, stars behind turn ember-red.
- **Beaming.** Point-source photon flux scales as `D³` — the forward sky
  doesn't just crowd together, it blazes.
- **Terrell-Penrose.** A lattice of rings at rest in the star frame is rendered
  at *retarded positions*: for each vertex the emission event is found such
  that its light arrives exactly now (a quadratic in the emission time, since
  the velocity is constant). Nothing else is needed — the famous "rotation
  instead of contraction" appearance falls out of light-travel time alone.

Verified numerically: at β = 0.9 the center/edge brightness ratio of the
rendered sky rises ~10× versus β = 0 and the blue/red ratio of forward stars
crosses 1.

## Controls

LMB drag — look around (the motion stays along the original axis, so look
sideways and backward to see the redshifted, dimmed rear sky). Wheel — FOV.
Toggles for Doppler, beaming and the ring lattice let you isolate each effect.
`beta` slider 0–0.995 (γ up to ~10).

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Requires Qt6. C++17, Qt6 Widgets only.

`DUMP_FRAMES=N` renders N frames headlessly and saves `dump.png`;
`RELA_BETA=x` sets the initial speed (used for automated tests).

## License

MIT License

Copyright (c) 2026 Mykhailo Makarov

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## Support

If you found this project interesting or useful, you can support my work:

[![GitHub Sponsors](https://img.shields.io/github/sponsors/makarov-mm?style=flat&logo=github)](https://github.com/sponsors/makarov-mm)
