#include <unity.h>
#include "quarto.h"
using namespace quarto;
void test_fresco_e_perigo() {
  TEST_ASSERT_EQUAL(Estado::Fresco, classificar(Perfil::Idoso, {24, 55, true}));
  TEST_ASSERT_EQUAL(Estado::Perigo, classificar(Perfil::Idoso, {32.5f, 60, true}));
}
void test_sem_leitura_nunca_fresco() {
  TEST_ASSERT_EQUAL(Estado::SemLeitura, classificar(Perfil::Idoso, {24, 55, false}));
  TEST_ASSERT_EQUAL(Estado::SemLeitura, classificar(Perfil::Idoso, {99, 55, true}));
}
void test_histerese() {
  TEST_ASSERT_EQUAL(Estado::Quente,
    estadoComHisterese(Estado::Quente, Perfil::Idoso, {29.6f, 40, true}));
}
int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_fresco_e_perigo);
  RUN_TEST(test_sem_leitura_nunca_fresco);
  RUN_TEST(test_histerese);
  return UNITY_END();
}
