#pragma once
#include <cstdint>
#include <cstddef>

// Nucleo puro do Quarto Fresco (sem Arduino): testavel no host.
// Temperatura e umidade do quarto classificadas por perfil de quem
// dorme ali. Limiares sao valores de projeto ajustaveis, nao norma
// de saude. Sem leitura nunca vira quarto fresco.
namespace quarto {

enum class Estado : uint8_t {
  Fresco = 0, Atencao = 1, Quente = 2, Perigo = 3, SemLeitura = 4,
};
enum class Perfil : uint8_t { Idoso = 0, Crianca = 1, Adulto = 2, Pet = 3 };

struct Limiares { float atencao; float quente; float perigo; };
Limiares limiaresDe(Perfil perfil);

struct Leitura {
  float temperatura;  // graus Celsius
  float umidade;      // 0 a 100
  bool leituraOk;
};

float indiceCalor(float temperatura, float umidade);
Estado classificar(Perfil perfil, const Leitura& leitura);
const char* nomeEstado(Estado estado);
uint8_t severidade(Estado estado);
Estado estadoComHisterese(Estado anterior, Perfil perfil,
                          const Leitura& leitura, float margem = 0.7f);

uint32_t decorridoMs(uint32_t inicioMs, uint32_t agoraMs);
bool entradaTokenValida(const char* recebido);
bool tokenConfere(const char* esperado, const char* recebido);
bool ipv4Privado(uint8_t a, uint8_t b, uint8_t c, uint8_t d);
bool urlLocalSegura(const char* url);

struct Persistido {
  float maiorTemperatura = 0;
  uint32_t alertas = 0;
  uint32_t reconhecimentos = 0;
  uint32_t ultimoEstado = 4;
};

}  // namespace quarto
