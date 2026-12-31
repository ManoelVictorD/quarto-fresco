#include "quarto.h"
#include <cmath>
#include <cstring>

namespace quarto {

Limiares limiaresDe(Perfil perfil) {
  if (perfil == Perfil::Adulto) return {29.0f, 31.0f, 33.0f};
  return {28.0f, 30.0f, 32.0f};
}

float indiceCalor(float temperatura, float umidade) {
  float ajuste = 0.0f;
  if (umidade >= 70.0f) ajuste = (umidade - 70.0f) * 0.08f;
  else if (umidade <= 20.0f) ajuste = 0.5f;
  return temperatura + ajuste;
}

Estado classificar(Perfil perfil, const Leitura& leitura) {
  if (!leitura.leituraOk) return Estado::SemLeitura;
  if (std::isnan(leitura.temperatura) || std::isnan(leitura.umidade)) return Estado::SemLeitura;
  if (leitura.temperatura < -10.0f || leitura.temperatura > 60.0f) return Estado::SemLeitura;
  if (leitura.umidade < 0.0f || leitura.umidade > 100.0f) return Estado::SemLeitura;
  const Limiares limiares = limiaresDe(perfil);
  const float indice = indiceCalor(leitura.temperatura, leitura.umidade);
  if (indice >= limiares.perigo) return Estado::Perigo;
  if (indice >= limiares.quente) return Estado::Quente;
  if (indice >= limiares.atencao) return Estado::Atencao;
  return Estado::Fresco;
}

const char* nomeEstado(Estado estado) {
  switch (estado) {
    case Estado::Fresco: return "fresco";
    case Estado::Atencao: return "atencao";
    case Estado::Quente: return "quente";
    case Estado::Perigo: return "perigo";
    default: return "sem-leitura";
  }
}

uint8_t severidade(Estado estado) {
  return estado == Estado::SemLeitura ? 2 : static_cast<uint8_t>(estado);
}

Estado estadoComHisterese(Estado anterior, Perfil perfil,
                          const Leitura& leitura, float margem) {
  const Estado atual = classificar(perfil, leitura);
  if (anterior == Estado::SemLeitura || atual == Estado::SemLeitura) return atual;
  if (static_cast<uint8_t>(atual) >= static_cast<uint8_t>(anterior)) return atual;
  const Limiares limiares = limiaresDe(perfil);
  float piso = limiares.atencao;
  if (anterior == Estado::Quente) piso = limiares.quente;
  if (anterior == Estado::Perigo) piso = limiares.perigo;
  const float indice = indiceCalor(leitura.temperatura, leitura.umidade);
  if (indice >= piso - margem) return anterior;
  return atual;
}

uint32_t decorridoMs(uint32_t inicioMs, uint32_t agoraMs) {
  // Aritmetica modular: correta mesmo com a volta dos 32 bits.
  return agoraMs - inicioMs;
}

bool entradaTokenValida(const char* recebido) {
  if (recebido == nullptr) return false;
  size_t tamanho = 0;
  for (const char* p = recebido; *p != '\0'; p++) {
    const unsigned char c = static_cast<unsigned char>(*p);
    if (c < 33 || c > 126) return false;
    tamanho++;
    if (tamanho > 128) return false;
  }
  return tamanho >= 16;
}

bool tokenConfere(const char* esperado, const char* recebido) {
  if (esperado == nullptr || !entradaTokenValida(recebido)) return false;
  const size_t tamEsperado = std::strlen(esperado);
  const size_t tamRecebido = std::strlen(recebido);
  if (tamEsperado == 0 || tamEsperado < 16) return false;
  uint8_t diferenca = (tamEsperado == tamRecebido) ? 0 : 1;
  const size_t maior = tamEsperado > tamRecebido ? tamEsperado : tamRecebido;
  for (size_t i = 0; i < maior; i++) {
    const char a = i < tamEsperado ? esperado[i] : '\0';
    const char b = i < tamRecebido ? recebido[i] : '\0';
    diferenca |= static_cast<uint8_t>(a ^ b);
  }
  return diferenca == 0;
}

bool ipv4Privado(uint8_t a, uint8_t b, uint8_t /*c*/, uint8_t /*d*/) {
  if (a == 10) return true;
  if (a == 172 && b >= 16 && b <= 31) return true;
  if (a == 192 && b == 168) return true;
  if (a == 127) return true;
  return false;
}

bool urlLocalSegura(const char* url) {
  if (url == nullptr) return false;
  const char* prefixo = "http://";
  if (std::strncmp(url, prefixo, 7) != 0) return false;
  const char* host = url + 7;
  unsigned octetos[4] = {0, 0, 0, 0};
  int parte = 0;
  int digitos = 0;
  for (const char* p = host;; p++) {
    if (*p >= '0' && *p <= '9') {
      octetos[parte] = octetos[parte] * 10 + static_cast<unsigned>(*p - '0');
      if (octetos[parte] > 255) return false;
      digitos++;
    } else if (*p == '.' && digitos > 0 && parte < 3) {
      parte++;
      digitos = 0;
    } else if ((*p == ':' || *p == '/' || *p == '\0') && parte == 3 && digitos > 0) {
      break;
    } else {
      return false;
    }
  }
  return ipv4Privado(static_cast<uint8_t>(octetos[0]), static_cast<uint8_t>(octetos[1]),
                     static_cast<uint8_t>(octetos[2]), static_cast<uint8_t>(octetos[3]));
}

}  // namespace quarto
