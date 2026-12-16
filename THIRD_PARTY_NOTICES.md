# Third-party notices

The LiberoScroller source code is released under the MIT License (see `LICENSE`). The files below come from other projects and keep their own terms.

## models/face_detection_yunet_2023mar.onnx

YuNet face detector by Shiqi Yu and contributors, from the [OpenCV model zoo](https://github.com/opencv/opencv_zoo/tree/main/models/face_detection_yunet), under the MIT License:

> MIT License
>
> Copyright (c) 2020 Shiqi Yu <shiqi.yu@gmail.com>
>
> Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
>
> The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
>
> THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## models/lbfmodel.yaml

Pre-trained LBF facial landmark model from [kurnianggoro/GSOC2017](https://github.com/kurnianggoro/GSOC2017), the OpenCV Google Summer of Code 2017 facemark project. That repository does not state a license. Its README says the model was trained on the HELEN dataset, whose 68-point annotations are published by the [300-W benchmark](https://ibug.doc.ic.ac.uk/resources/300-W/) for research use only, with commercial use not allowed. Treat this model as non-commercial and replace it before any commercial use of LiberoScroller.

## OpenCV and its dependencies

Release builds include OpenCV (Apache License 2.0) and the libraries it depends on, such as zlib, libpng, libjpeg-turbo, libwebp, libtiff, Protocol Buffers and Abseil. Their license texts are in the `licenses` folder of each release. On Linux the app uses the system's GTK, which the download does not include.
