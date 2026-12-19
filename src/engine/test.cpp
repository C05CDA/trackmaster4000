#include "engine.h"
#include <iostream>
using namespace drift;
int main(int argc, char **argv) {
  if(argc<3 || fs::exists(argv[2]))return 2; Job job;
  Meter m;
  Settings s;
  if (argc > 3)
    s.loud = clamp(atoi(argv[3]),0,2);
  if (argc > 4)
    s.intensity = clamp(atoi(argv[4]),0,2);
  auto a = decode(argv[1], job);
  Audio o;
  master(a, o, s, m, job);
  writeWav(argv[2], o);
  std::cout << m.input << " -> " << m.output << " TP " << m.tp << " eq ";
  for (auto x : m.eq)
    std::cout << x << " ";
  std::cout << std::endl;
}
