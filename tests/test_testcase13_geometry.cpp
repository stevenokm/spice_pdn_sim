#include "util.hpp"
#include <cassert>
#include <sstream>
#include <iostream>

static int count(const std::string& s, const std::string& needle) {
  int result = 0;
  std::string::size_type p = 0;
  while ((p = s.find(needle, p)) != std::string::npos) {
    ++result;
    p += needle.size();
  }
  return result;
}

static std::string row_case(const char* pattern) {
  PDN m6(1, pdn_model::vertical), rail(0, pdn_model::horizontal);
  m6.insert(450, 400, 550, 600, "Ground");
  m6.insert(450, 1100, 550, 1300, "Ground");
  m6.insert(650, 0, 750, 1000, "Power");
  std::list<std::string> vias;
  vias.push_back("VIA1");
  vias.push_back("VIA2");
  std::stringstream in, out, meas;
  in << ".row_block 0.000 0.000 1.000 1.000\n.pg_pattern " << pattern << "\n";
  gen_row_block_via(in, m6, vias, out, meas, rail);
  return out.str();
}

static std::string crossing(int x, int y0, int y1,
                            const std::string& net, bool split) {
  PDN v(1, pdn_model::vertical), h(2, pdn_model::horizontal);
  v.insert(x-10, y0, x+10, y1, "Power");
  if (split) v.insert(x-10, y1, x+10, y1+100, "Power");
  h.insert(0, 490, 1000, 510, net);
  std::list<std::string> vias(1, "VIA6");
  std::stringstream out, meas;
  gen_two_layer_via(v, h, vias, out, meas);
  return out.str();
}

int main() {
  const std::string pgp = row_case("PGP");
  assert(count(pgp, ".via 0.500 0.500 VIA1\n") == 1);
  assert(count(pgp, ".via 0.500 0.500 VIA2\n") == 1);
  assert(count(pgp, ".via 0.700 0.000 VIA2\n") == 1);
  assert(count(pgp, ".via 0.700 1.000 VIA2\n") == 1);
  assert(count(pgp, ".via 0.700 0.500 VIA2\n") == 0);
  const std::string gpg = row_case("GPG");
  assert(count(gpg, ".via 0.700 0.500 VIA2\n") == 1);
  assert(count(gpg, ".via 0.500 0.500 VIA2\n") == 0);
  assert(count(crossing(500, 0, 1000, "Power", false), " VIA6 ") == 1);
  assert(count(crossing(500, 600, 1000, "Power", false), " VIA6 ") == 0);
  assert(count(crossing(1500, 0, 1000, "Power", false), " VIA6 ") == 0);
  assert(count(crossing(500, 0, 1000, "Ground", false), " VIA6 ") == 0);
  assert(count(crossing(500, 0, 500, "Power", true), " VIA6 ") == 1);
  std::cout << "geometry tests passed\n";
}
