// Shared by the patchwork-plusplus harnesses: map raw bytes to a point cloud exactly like the
// upstream examples' read_bin() (cpp/patchworkpp/examples/demo_*.cpp) does for a KITTI .bin
// scan: consecutive float32 records of x, y, z, intensity. NaN/Inf are kept on purpose (real
// sensors emit them). The row cap only bounds exec time; it never filters content.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <streambuf>

#include <Eigen/Dense>

static constexpr size_t kMaxRows = 20000;

static inline Eigen::MatrixXf CloudFromBytes(const uint8_t *data, size_t size) {
  size_t rows = size / 16;
  if (rows > kMaxRows) rows = kMaxRows;
  Eigen::MatrixXf cloud(rows, 4);
  for (size_t i = 0; i < rows; i++) {
    float f[4];
    memcpy(f, data + 16 * i, sizeof(f));
    for (int j = 0; j < 4; j++) cloud(i, j) = f[j];
  }
  return cloud;
}

// The PatchWorkpp constructor unconditionally prints "INITIALIZATION COMPLETE" to std::cout;
// silence std::cout once for the whole process (a constant, input-independent setting).
struct NullBuf : std::streambuf {
  int overflow(int c) override { return c; }
};
static inline void SilenceCout() {
  static NullBuf nb;
  std::cout.rdbuf(&nb);
}
