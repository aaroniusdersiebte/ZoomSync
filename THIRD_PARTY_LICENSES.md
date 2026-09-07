# Third-party licenses — ZoomSync

ZoomSync itself is licensed under the GNU General Public License v2.0 or later
(see `LICENSE`). It links against and/or bundles the following third-party
components. The premium build bundles all of them; the free build bundles only
OBS Studio's headers at build time and ships no OpenCV components.

| Component | Used in | License | Full text |
|-----------|---------|---------|-----------|
| OBS Studio / libobs | premium + free | GPL v2.0 or later | https://github.com/obsproject/obs-studio/blob/master/COPYING |
| OpenCV 4 (`opencv_core`, `opencv_imgproc`, `opencv_dnn`, `opencv_objdetect`) | premium only | Apache License 2.0 | `licenses/Apache-2.0.txt` — https://github.com/opencv/opencv/blob/4.x/LICENSE |
| Protocol Buffers (`libprotobuf.dll`) — OpenCV dnn dependency | premium only | BSD 3-Clause | https://github.com/protocolbuffers/protobuf/blob/main/LICENSE |
| Abseil (`abseil_dll.dll`) — protobuf dependency | premium only | Apache License 2.0 | `licenses/Apache-2.0.txt` — https://github.com/abseil/abseil-cpp/blob/master/LICENSE |
| zlib (`z.dll`) | premium only | zlib License | https://github.com/madler/zlib/blob/master/LICENSE |
| YuNet face detection model (`face_detection_yunet.onnx`) | premium only | MIT | `licenses/YuNet-MIT.txt` |

OpenCV additionally incorporates third-party code (libjpeg-turbo, libpng, libwebp,
libtiff, OpenJPEG, IlmImf, protobuf, and others). Their notices are collected in
OpenCV's distribution under `opencv/3rdparty/*/LICENSE*` and summarised at
https://github.com/opencv/opencv/tree/4.x/3rdparty — consult that list if you
redistribute the OpenCV DLLs outside this installer.

## Combined-work license

The free build contains only ZoomSync's own code and is distributed under GPL v2.0
or later. The premium build links Apache-2.0 components (OpenCV, Abseil); because
ZoomSync is "GPL v2.0 **or later**", the combined premium binary as a whole is
distributed under the GNU General Public License **version 3**.

## Source code

Per the GPL, complete corresponding source for ZoomSync — including the exact
revision of every released build (git tag `vX.Y.Z`) and the full build scripts
(`CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json`) — is available at
https://github.com/aaroniusdersiebte/ZoomSync

If you bought ZoomSync and cannot access the repository, email
herrzockbot@gmail.com and you will receive the complete corresponding source on a
physical medium or via a download link, at no charge beyond shipping cost, for at
least three years from your purchase.
