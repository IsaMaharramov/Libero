# Third-party notices

The LiberoScroller source code is released under the MIT License (see `LICENSE`). The files below come from other projects and keep their own terms.

## models/haarcascade_frontalface_default.xml

Frontal face detector by Rainer Lienhart, distributed with OpenCV under the Intel License Agreement for Open Source Computer Vision Library. The full license text is in the header of the file.

## models/lbfmodel.yaml

Pre-trained LBF facial landmark model from [kurnianggoro/GSOC2017](https://github.com/kurnianggoro/GSOC2017), the OpenCV Google Summer of Code 2017 facemark project. That repository does not state a license. Its README says the model was trained on the HELEN dataset, whose 68-point annotations are published by the [300-W benchmark](https://ibug.doc.ic.ac.uk/resources/300-W/) for research use only, with commercial use not allowed. Treat this model as non-commercial and replace it before any commercial use of LiberoScroller.

## OpenCV and its dependencies

Release builds include OpenCV (Apache License 2.0) and the libraries it depends on, such as zlib, libpng, libjpeg-turbo, libwebp, libtiff, Protocol Buffers and Abseil. Their license texts are in the `licenses` folder of each release.
