# Sketcher videos for the portfolio

Place the **robot build** recording beside the live renderer on `/projects/sketcher/demo/` on wide screens. Stack it below the renderer on narrow screens. Copy the MP4, JPEG and VTT into `public/media/sketcher/` and serve them from the portfolio. Use the JPEG as the poster, add the VTT as an English caption track, and load the video on demand using `preload="none"`.

| Recording | Files | What happens |
| --- | --- | --- |
| Build a robot in Sketcher | [MP4](sketcher-robot-build.mp4) · [JPEG](sketcher-robot-build.jpg) · [VTT](sketcher-robot-build.vtt) | Turn on Robot guide, draw the body and head, apply Union, extrude by 50 units, orbit, inspect the triangle edges, save Robot.obj, and reopen it. |
| Draw and extrude a spanner | [MP4](sketcher-spanner.mp4) · [JPEG](sketcher-spanner.jpg) · [VTT](sketcher-spanner.vtt) | Launch the desktop app, draw a blank and a cutter, subtract the jaw, extrude, and save and reopen the OBJ. This is the existing spanner take. |

The robot MP4 is a continuous 40.58-second capture of the C++/Qt WebAssembly app using the default Qt palette. It shows only the app window and pointer. It is silent H.264 at 1280 × 738 and 24 fps. The exported and reopened OBJ contains 44 vertices and 84 triangles. The spanner clip is 48.54 seconds at 1680 × 1000. Both clips have optional timed captions.

Robot runtime source is Sketcher commit [ea0d53a](https://github.com/HarshilShukla05/Sketcher/tree/ea0d53ad8b195745a3f52cc665d5160c0ae93da9). The spanner recording is from [14e9d83](https://sketcher-demo-handoff.skyshoot-1454.chatgpt.site/sketcher-demo.bundle).
