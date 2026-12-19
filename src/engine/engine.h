#pragma once
#include "dr_flac.h"
#include "dr_mp3.h"
#include "dr_wav.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <filesystem>
#include <fstream>
#include <memory>
#include <random>
#include <stdexcept>
#include <vector>
namespace drift {
using namespace std;
namespace fs = std::filesystem;
constexpr double pi = 3.141592653589793, rate = 48000;
using Frame = array<double, 2>;
using Audio = vector<Frame>;
double db(double x) { return 20 * log10(max(1e-12, x)); }
double gain(double d) { return pow(10., d / 20); }
struct Settings {
  int intensity = 1, tone = 1, loud = 0, width = 0, bass = 1, dynamics = 1;
  float custom = -12;
  double target() const {
    return loud == 3 ? custom
                     : double(-14 + (loud == 1   ? 4
                                     : loud == 2 ? 6
                                                 : 0));
  }
};
struct Meter {
  double input = 0, output = 0, tp = 0, crest = 0, limiting = 0;
  array<double, 6> eq{};
  array<double, 4> reduction{};
};
struct Job {
  atomic<int> progress{0};
  atomic<bool> stop{false};
  void check(int n) {
    if (stop)
      throw runtime_error("Cancelled");
    progress = n;
#ifdef __EMSCRIPTEN__
    driftProgress(n);
#endif
  }
};
double sinc(double x) { return abs(x) < 1e-9 ? 1 : sin(pi * x) / (pi * x); }
Audio decode(fs::path path, Job &job) {
  ifstream f(path, ios::binary | ios::ate);
  auto bytes = streamoff(f.tellg());
  if (bytes <= 0 || bytes > 1500000000)
    throw runtime_error("Missing or oversized file");
  vector<char> data(bytes);
  f.seekg(0);
  if (!f.read(data.data(), bytes))
    throw runtime_error("Read failed");
  unsigned ch = 0, sr = 0;
  drwav_uint64 n = 0;
  float *raw = nullptr;
  auto ext = path.extension().string();
  for (auto &c : ext)
    c = char(tolower((unsigned char)c));
  if (ext == ".mp3") {
    drmp3_config cfg{};
    drmp3_uint64 frames = 0;
    raw = drmp3_open_memory_and_read_pcm_frames_f32(data.data(), bytes, &cfg,
                                                    &frames, nullptr);
    ch = cfg.channels;
    sr = cfg.sampleRate;
    n = frames;
  } else if (ext == ".flac") {
    drflac_uint64 frames = 0;
    raw = drflac_open_memory_and_read_pcm_frames_f32(data.data(), bytes, &ch,
                                                     &sr, &frames, nullptr);
    n = frames;
  } else
    raw = drwav_open_memory_and_read_pcm_frames_f32(data.data(), bytes, &ch,
                                                    &sr, &n, nullptr);
  unique_ptr<float, decltype(&free)> hold(raw, free);
  if (!raw || !ch || ch > 2 || sr < 8000 || sr > 192000 || n < sr * .4)
    throw runtime_error(
        "Use mono or stereo WAV, AIFF, FLAC or MP3 (0.4 s minimum)");
  vector<char>().swap(data);
  Audio a(llround(double(n) * rate / sr));
  double cut = min(1., rate / sr);
  vector<array<double, 64>> fir(sr == 48000 ? 0 : 1024);
  if (sr != 48000)
    for (int j = 0; j < 1024; j++) {
      double sum = 0;
      for (int k = 0; k < 64; k++) {
        double x = k - 31 - j / 1024.;
        sum += fir[j][k] = cut * sinc(x * cut) * sinc(x / 32);
      }
      for (auto &v : fir[j])
        v /= sum;
    }
  for (size_t i = 0; i < a.size(); i++) {
    if (!(i % 65536))
      job.check(2 + int(9 * i / a.size()));
    if (sr == 48000)
      a[i] = {raw[i * ch], raw[i * ch + ch - 1]};
    else {
      double t = i * double(sr) / rate;
      int64_t j = int64_t(t);
      auto &w = fir[int((t - j) * 1024)];
      for (int k = 0; k < 64; k++) {
        size_t m = j + k - 31;
        if (m < n)
          for (unsigned c = 0; c < 2; c++)
            a[i][c] += w[k] * raw[m * ch + c % ch];
      }
    }
    for (double x : a[i])
      if (!isfinite(x) || abs(x) > 32)
        throw runtime_error("Invalid sample values");
  }
  return a;
}
double loudness(const Audio &a) {
  vector<double> blocks(a.size() / 4800);
  for (int c = 0; c < 2; c++) {
    double x = 0, y = 0, u = 0, v = 0, m = 0, n = 0;
    for (size_t i = 0; i < blocks.size() * 4800; i++) {
      double z = a[i][c], f = 1.53512485958697 * z - 2.69169618940638 * x +
                              1.19839281085285 * y + 1.69065929318241 * u -
                              .73248077421585 * v;
      double k = f - 2 * u + v + 1.99004745483398 * m - .99007225036621 * n;
      y = x;
      x = z;
      v = u;
      u = f;
      n = m;
      m = k;
      blocks[i / 4800] += k * k;
    }
  }
  auto avg = [&](double gate) {
    double sum = 0;
    int count = 0;
    for (size_t i = 3; i < blocks.size(); i++) {
      double p =
          (blocks[i] + blocks[i - 1] + blocks[i - 2] + blocks[i - 3]) / 19200;
      if (p >= gate) {
        sum += p;
        count++;
      }
    }
    return sum / max(1, count);
  };
  double g = pow(10., -6.9309);
  return -.691 + .5 * db(avg(max(g, .1 * avg(g))));
}
using C = complex<double>;
constexpr int N = 4096, H = N / 4, B = 48;
struct FFT {
  array<C, N / 2> rot;
  array<int, N> rev{};
  array<double, N> window;
  FFT() {
    for (int i = 0; i < N; i++) {
      rev[i] = (rev[i / 2] >> 1) | ((i & 1) * N / 2);
      window[i] = .5 - .5 * cos(2 * pi * i / N);
      if (i < N / 2)
        rot[i] = polar(1., -2 * pi * i / N);
    }
  }
  void run(vector<C> &a, bool inv) {
    for (int i = 0; i < N; i++)
      if (i < rev[i])
        swap(a[i], a[rev[i]]);
    for (int k = 1; k < N; k *= 2)
      for (int i = 0; i < N; i += 2 * k)
        for (int j = 0; j < k; j++) {
          C w = rot[j * N / (2 * k)], b = a[i + j + k] * (inv ? conj(w) : w);
          a[i + j + k] = a[i + j] - b;
          a[i + j] += b;
        }
  }
};
// Stereo packed into one complex transform. Hann overlap adds to 1.5 in power.
void spectral(const Audio &a, Audio &out, Settings s, Meter &m, Job &job) {
  auto transform = make_unique<FFT>();
  auto &fft = *transform;
  vector<C> z(N);
  array<double, N / 2 + 1> map{};
  for (int i = 0; i <= N / 2; i++)
    map[i] = clamp(4.8 * log2(max(20., i * rate / N) / 20), 0., 46.999);
  using Bands = array<double, B>;
  Bands mean{}, side{}, motion{}, curve{}, prev{}, counts{};
  array<double, 4> average{}, gr{};
  double total = 0;
  auto scan = [&](int64_t start, Bands &power, bool analyze) {
    for (int i = 0; i < N; i++) {
      size_t j = start + i;
      z[i] = j < a.size() ? C(a[j][0], a[j][1]) * fft.window[i] : C{};
    }
    fft.run(z, false);
    for (int i = 0; i <= N / 2; i++) {
      int k = int(map[i]);
      double r = map[i] - k;
      C l = z[i], h = conj(z[(N - i) % N]);
      double e = .5 * (norm(l) + norm(h));
      power[k] += e * (1 - r);
      power[k + 1] += e * r;
      if (analyze) {
        double d;
        d = .25 * norm((l + h) + C(0, 1) * (l - h));
        side[k] += d * (1 - r);
        side[k + 1] += d * r;
        counts[k] += 1 - r;
        counts[k + 1] += r;
      }
    }
  };
  int frames = 0;
  for (size_t i = 0; i < a.size(); i += N) {
    if (frames % 32 == 0)
      job.check(15 + int(i * 13 / a.size()));
    Bands p{};
    scan(i, p, true);
    frames++;
    for (int k = 0; k < B; k++) {
      mean[k] += p[k];
      total += p[k];
    }
  }
  double strength = std::array<double, 3>{.48, 1., 1.48}[s.intensity];
  int edges[] = {0, 8, 13, 21, 28, 35, 48};
  double goals[] = {-9, -8, -8, -8.4, -9.6, -11.2};
  // Emphasize articulation on darker mixes. Back off when the source already
  // has strong highs.
  double top = 0;
  for (int k = 28; k < B; k++)
    top += mean[k];
  double clarity = clamp((-4.0 - .5 * db(top / total)) / 4., 0., 1.) *
                   array<double, 3>{0., 1., 1.35}[s.intensity];
  double bias[] = {2.7 * (s.bass - 1.),
                   1.8 * (s.bass - 1.),
                   -.7 * (s.tone - 1.) - .55 * clarity,
                   0.,
                   1.2 * (s.tone - 1.) + 1.35 * clarity,
                   2.9 * (s.tone - 1.) + 1.65 * clarity};
  for (int j = 0; j < 6; j++) {
    double sum = 0;
    for (int k = edges[j]; k < edges[j + 1]; k++)
      sum += mean[k];
    double v = .5 * db(sum / total);
    m.eq[j] = clamp(strength * (bias[j] + clamp(.78 * (goals[j] - v), -3., 3.) *
                                              clamp((v + 35) / 16, 0., 1.)),
                    -5., 5.);
  }
  auto group = [](int k) { return k < 13 ? 0 : k < 24 ? 1 : k < 34 ? 2 : 3; };
  for (int k = 0; k < B; k++) {
    int j = 0;
    while (j < 5 && k >= (edges[j + 1] + edges[j + 2]) / 2.)
      j++;
    int next = min(5, j + 1);
    double center = (edges[j] + edges[j + 1]) / 2.;
    double f = clamp((k - center) /
                         max(1., (edges[next] + edges[next + 1]) / 2. - center),
                     0., 1.);
    curve[k] = m.eq[j] * (1 - f) + m.eq[next] * f;
    average[group(k)] += mean[k] / frames;
  }
  out.assign(a.size(), Frame{});
  double ratio = strength * array<double, 3>{.10, .26, .23}[s.dynamics] *
                 clamp((m.crest - 6) / 8, .15, 1.);
  for (int64_t start = H - N; start < int64_t(a.size()); start += H) {
    if (start % (32 * H) == 0)
      job.check(28 + int(max<int64_t>(0, start) * 34 / a.size()));
    Bands p{}, mid{}, st{};
    scan(start, p, false);
    array<double, 4> energy{};
    for (int k = 0; k < B; k++)
      energy[group(k)] += p[k];
    for (int j = 0; j < 4; j++) {
      double over = .5 * db(energy[j] / (average[j] + 1e-15)) - 1.5;
      double need = clamp(over * ratio, 0., 4.);
      gr[j] += (need - gr[j]) * (need > gr[j] ? (s.dynamics == 2 ? .29 : .64)
                                              : .11 + .10 / (1 + gr[j]));
      m.reduction[j] = max(m.reduction[j], gr[j]);
    }
    for (int k = 0; k < B; k++) {
      double neighbors = 0, base = 0;
      for (int h = max(0, k - 3); h <= min(B - 1, k + 3); h++) {
        neighbors += p[h];
        base += mean[h];
      }
      double excess = .5 * db((p[k] + 1e-16) / (neighbors + 1e-15) * base /
                              (mean[k] + total * 1e-8));
      double need = clamp((excess - 4) * .46, 0., 3.5) * strength *
                    clamp(p[k] * frames / (mean[k] + total * 1e-6), 0., 1.);
      motion[k] += (need - motion[k]) * (need > motion[k] ? .68 : .16);
      double onset = clamp(
          .5 * db(p[k] / (prev[k] + total / frames * .0002)) / 12, 0., 1.);
      prev[k] = p[k];
      double punch = onset * strength *
                     (s.dynamics == 2   ? 2.6
                      : s.dynamics == 0 ? .1
                                        : 1.25);
      double freq = 20 * exp2(k / 4.8), width = side[k] / (mean[k] + 1e-15);
      double spatial = freq < 125
                           ? -clamp((width - .08) * 14., 0., 6.) * strength
                           : array<double, 3>{0., 1.6, 3.}[s.width] *
                                 clamp((.55 - width) * 3., 0., 1.);
      mid[k] = gain(curve[k] - motion[k] - gr[group(k)] + punch -
                    clamp((28 - freq) * .4, 0., 6.) * strength);
      st[k] = mid[k] * gain(spatial);
    }
    for (int i = 0; i <= N / 2; i++) {
      int j = (N - i) % N, k = int(map[i]);
      double r = map[i] - k;
      double g = mid[k] * (1 - r) + mid[k + 1] * r,
             w = st[k] * (1 - r) + st[k + 1] * r;
      C cross(0, (g - w) * .5), l = z[i], h = z[j];
      z[i] = l * ((g + w) * .5) + cross * conj(h);
      z[j] = h * ((g + w) * .5) + cross * conj(l);
    }
    fft.run(z, true);
    for (int i = 0; i < N; i++) {
      size_t j = start + i;
      if (j < a.size()) {
        double w = fft.window[i] / (N * 1.5);
        out[j][0] += z[i].real() * w;
        out[j][1] += z[i].imag() * w;
      }
    }
  }
}
struct FIR {
  double w[4][24]{};
  FIR() {
    for (int p = 0; p < 4; p++) {
      double sum = 0;
      for (int k = 0; k < 24; k++) {
        double x = k - 11 - p * .25;
        sum += w[p][k] = sinc(x) * sinc(x / 12);
      }
      for (double &x : w[p])
        x /= sum;
    }
  }
  double up(const vector<double> &a, size_t i, int p) const {
    if (!p)
      return a[i + 11];
    double sum = 0;
    for (int k = 0; k < 24; k++)
      sum += a[i + k] * w[p][k];
    return sum;
  }
};
void colour(Audio &a, Settings s, double boost, Job &job) {
  FIR fir;
  vector<double> in(a.size() + 24), out(in.size());
  double amount = array<double, 3>{.5, 1., 1.45}[s.intensity];
  double drive = amount * gain(-13 - s.target()) * 2.1;
  for (int c = 0; c < 2; c++) {
    fill(out.begin(), out.end(), 0.);
    for (size_t i = 0; i < a.size(); i++)
      in[i + 11] = a[i][c] * boost;
    double low = 0;
    for (size_t i = 0; i < a.size(); i++) {
      if (!(i % 32768))
        job.check(62 + c * 8 + int(i * 8 / a.size()));
      for (int p = 0; p < 4; p++) {
        double x = fir.up(in, i, p);
        low += .004 * (x - low);
        double warm = tanh(drive * x) / drive;
        double bass = tanh(3 * drive * low) / (3 * drive);
        double y = x + .29 * amount * (warm - x) + .19 * amount * (bass - low);
        if (abs(y) > .74)
          y = copysign(.74 + .26 * tanh((abs(y) - .74) / .26), y);
        for (int k = 0; k < 24; k++)
          out[i + k] += y * .25 * fir.w[p][k];
      }
    }
    for (size_t i = 0; i < a.size(); i++)
      a[i][c] = out[i + 11];
  }
}
vector<double> peaks(const Audio &a) {
  FIR fir;
  vector<double> b((a.size() + 239) / 240), in(a.size() + 24);
  for (int c = 0; c < 2; c++) {
    for (size_t i = 0; i < a.size(); i++)
      in[i + 11] = a[i][c];
    for (size_t i = 0; i < a.size(); i++) {
      double x = abs(in[i + 11]);
      for (int p = 1; p < 4; p++)
        x = max(x, abs(fir.up(in, i, p)));
      b[i / 240] = max(b[i / 240], x);
    }
  }
  return b;
}
void master(const Audio &a, Audio &out, Settings s, Meter &m, Job &job) {
  job.check(12);
  m.input = loudness(a);
  if (m.input < -70)
    throw runtime_error("Below loudness gate");
  double e = 0, pk = 0;
  for (auto &f : a)
    for (double x : f) {
      pk = max(pk, abs(x));
      e += x * x;
    }
  m.crest = db(pk / sqrt(e / (2 * a.size())));
  spectral(a, out, s, m, job);
  colour(out, s, gain(clamp(s.target() - loudness(out), -50., 42.)), job);
  const double cap = gain(-1.5);
  for (int pass = 0; pass < 3; pass++) {
    job.check(79 + 5 * pass);
    double boost = gain(clamp(s.target() - loudness(out), -30., 6.));
    auto b = peaks(out);
    for (auto &x : b)
      x = min(1., cap / (1e-18 + x * boost));
    double g = b[0];
    for (size_t j = 0; j < b.size(); j++) {
      double end =
          min({b[j], j + 1 < b.size() ? b[j + 1] : 1., g + .08 * (1 - g)});
      m.limiting = max(m.limiting, -db(end));
      for (size_t k = 0; k < 240 && j * 240 + k < out.size(); k++)
        for (auto &x : out[j * 240 + k])
          x *= boost * (g + (end - g) * k / 240.);
      g = end;
    }
    if (abs(loudness(out) - s.target()) < .12)
      break;
  }
  job.check(95);
  auto b = peaks(out);
  double high = *max_element(b.begin(), b.end());
  if (high > cap) {
    for (auto &f : out)
      for (double &x : f)
        x *= cap / high;
    high = cap;
  }
  m.tp = db(high);
  m.output = loudness(out);
  if (!isfinite(m.output) || m.output < -70)
    throw runtime_error("Invalid render");
  job.check(100);
}
void writeWav(const fs::path &p, const Audio &a) {
  if (a.size() > 715000000)
    throw runtime_error("WAV exceeds 4 GB");
  ofstream f(p, ios::binary);
  if (!f)
    throw runtime_error("Cannot write output");
  auto le = [&](uint32_t x, int n = 4) { f.write((char *)&x, n); };
  f.write("RIFF", 4);
  le(36 + a.size() * 6);
  f.write("WAVEfmt ", 8);
  le(16);
  le(1, 2);
  le(2, 2);
  le(48000);
  le(288000);
  le(6, 2);
  le(24, 2);
  f.write("data", 4);
  le(a.size() * 6);
  mt19937 gen(49);
  uniform_real_distribution<double> noise(0., 1.);
  for (auto &v : a)
    for (double x : v)
      le(uint32_t(int32_t(llround(clamp(x, -.999999, .999999) * 8388608 +
                                  noise(gen) - noise(gen)))),
         3);
  f.close();
  if (!f)
    throw runtime_error("Write failed, check free space");
}
} // namespace drift
