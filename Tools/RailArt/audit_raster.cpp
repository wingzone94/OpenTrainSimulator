// CPU orthographic preview. Each triangle contains three (x, y, z, r, g, b)
// vertices. Screen y grows down, larger z wins, RGB values are in [0, 255].
// The caller supplies the background in a packed H x W x 3 byte buffer.
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

extern "C" void draw(int w, int h, int n, float *tris, unsigned char *rgb) {
  if (w <= 0 || h <= 0 || n <= 0 || !tris || !rgb)
    return;
  std::vector<float> depth(size_t(w) * h,
                           -std::numeric_limits<float>::infinity());
  for (int i = 0; i < n; ++i, tris += 18) {
    const float *a = tris, *b = a + 6, *c = b + 6;
    const float bx = b[0] - a[0], by = b[1] - a[1];
    const float cx = c[0] - a[0], cy = c[1] - a[1];
    const float det = bx * cy - by * cx;
    if (!std::isfinite(det) || std::abs(det) < 1e-9f)
      continue;
    const float inv = 1.f / det;
    const int left =
        int(std::min(float(w), std::max(0.f, std::min({a[0], b[0], c[0]}))));
    const int top =
        int(std::min(float(h), std::max(0.f, std::min({a[1], b[1], c[1]}))));
    const float right = std::min(float(w), std::max({a[0], b[0], c[0]}));
    const float bottom = std::min(float(h), std::max({a[1], b[1], c[1]}));
    for (int y = top; y < bottom; ++y) {
      const float dy = y + .5f - a[1];
      for (int x = left; x < right; ++x) {
        const float dx = x + .5f - a[0];
        const float u = (dx * cy - dy * cx) * inv;
        const float v = (dy * bx - dx * by) * inv;
        const float t = 1.f - u - v;
        if (u < -1e-6f || v < -1e-6f || t < -1e-6f)
          continue;
        const size_t p = size_t(y) * w + x;
        const float z = t * a[2] + u * b[2] + v * c[2];
        if (!(z > depth[p]))
          continue;
        depth[p] = z;
        for (int k = 3; k < 6; ++k) {
          const float value = t * a[k] + u * b[k] + v * c[k];
          rgb[3 * p + k - 3] = static_cast<unsigned char>(
              std::min(255.f, std::max(0.f, value + .5f)));
        }
      }
    }
  }
}
