#define main legacy_high_level_main
#include "../high_level_PDN/high_level_PDN.cpp"
#undef main
#include <cassert>

int main() {
  std::set<std::pair<std::string, std::string> > ties;
  std::ostringstream output;
  std::streambuf* old = std::cout.rdbuf(output.rdbuf());
  emit_unique_zero_ties(
      "Rm7_1 A B 'Rs_M7*0.000u/1.000u'\n"
      "Rm7_2 b a 'Rs_M7*0.000u/2.000u'\n"
      "Rm7_3 B C 'Rs_M7*0.000u/1.000u'\n"
      "Rm7_4 A B 'Rs_M7*0.001u/1.000u'\n"
      "Rm6_1 D D 'Rs_M6*0.000u/1.000u'\n"
      "Rm6_2 D E 'Rs_M6*0.000u/0.000u'\n",
      ties);
  std::cout.rdbuf(old);
  const std::string text = output.str();
  assert(text.find("Rm7_1 ") != std::string::npos);
  assert(text.find("Rm7_2 ") == std::string::npos);
  assert(text.find("Rm7_3 ") != std::string::npos);
  assert(text.find("Rm7_4 ") != std::string::npos);
  assert(text.find("Rm6_1 ") == std::string::npos);
  assert(text.find("Rm6_2 ") != std::string::npos);
}
