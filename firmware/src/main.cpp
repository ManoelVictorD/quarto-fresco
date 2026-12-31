// Quarto Fresco - firmware ESP32.
// Sensor de temperatura e umidade no quarto de idoso e crianca,
// classificado pelo perfil de quem dorme ali: LED por estado, buzzer
// em quente, perigo e sem leitura, botao reconhece e silencia, pagina
// na rede local com token e aviso no celular. Sem secrets.h: modo
// offline, sem credencial padrao. OTA desligado (docs/FIRMWARE.md).
// Watchdog ligado.
#include <Arduino.h>
#include "esp09_guard.h"
#include "esp09_ota.h"
#include <Preferences.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

#include "quarto.h"

#if __has_include("secrets.h")
#include "secrets.h"
#define QUARTO_TEM_REDE 1
#include <HTTPClient.h>
#include <WebServer.h>
#include <WiFi.h>
#else
#define QUARTO_TEM_REDE 0
#endif

#ifndef QUARTO_PERFIL
#define QUARTO_PERFIL 0  // 0 = idoso, 1 = crianca, 2 = adulto, 3 = pet
#endif

namespace {

constexpr int kPinoTemperaturaAdc = 34;  // sensor de temperatura (somente entrada)
constexpr int kPinoUmidadeAdc = 35;    // sensor de umidade (somente entrada)
constexpr int kPinoBotao = 26;       // botao de reconhecimento, INPUT_PULLUP
constexpr int kPinoLedVerde = 25;
constexpr int kPinoLedAmarelo = 33;
constexpr int kPinoLedVermelho = 32;
constexpr int kPinoBuzzer = 14;
constexpr uint32_t kBaldeMs = 5000;  // avalia a cada 5 s
constexpr uint32_t kSilencioMs = 30UL * 60UL * 1000UL;
constexpr uint32_t kFalhaSustentadaMs = 2000;

Preferences prefs;
quarto::Persistido persistido;
quarto::Estado estadoAtual = quarto::Estado::SemLeitura;
quarto::Perfil perfil = static_cast<quarto::Perfil>(QUARTO_PERFIL);
float temperaturaAtual = 0;
float umidadeAtual = 0;
uint32_t ultimoBaldeMs = 0;
uint32_t ultimoBipMs = 0;
uint32_t silencioAteMs = 0;
uint32_t falhaDesdeMs = 0;
bool emFalha = true;
bool botaoAnterior = true;
uint32_t botaoDesdeMs = 0;

#if QUARTO_TEM_REDE
WebServer servidor(80);
bool redeNoAr = false;
#endif

void salvar() {
  prefs.putFloat("maior", persistido.maiorTemperatura);
  prefs.putUInt("alertas", persistido.alertas);
  prefs.putUInt("reconh", persistido.reconhecimentos);
  prefs.putUInt("estado", persistido.ultimoEstado);
}

void reconhecer(uint32_t agora) {
  persistido.reconhecimentos++;
  silencioAteMs = agora + kSilencioMs;
  salvar();
  Serial.println("alerta reconhecido: buzzer silenciado por 30 min");
}

void aplicarSaidas(uint32_t agora) {
  const uint8_t sev = quarto::severidade(estadoAtual);
  digitalWrite(kPinoLedVerde, sev == 0 ? HIGH : LOW);
  digitalWrite(kPinoLedAmarelo, sev == 1 ? HIGH : LOW);
  digitalWrite(kPinoLedVermelho, sev >= 2 ? HIGH : LOW);
  const bool silenciado = silencioAteMs != 0 &&
      static_cast<int32_t>(silencioAteMs - agora) > 0;
  if (sev >= 2 && !silenciado &&
      quarto::decorridoMs(ultimoBipMs, agora) >= 5000) {
    ultimoBipMs = agora;
    const int frequencia = estadoAtual == quarto::Estado::Perigo
        ? 2200
        : (estadoAtual == quarto::Estado::SemLeitura ? 1200 : 1600);
    tone(kPinoBuzzer, frequencia, 180);
  }
}

#if QUARTO_TEM_REDE
bool autorizado() {
  const String token = servidor.header("X-Quarto-Token");
  return quarto::tokenConfere(QUARTO_TOKEN, token.c_str());
}

String jsonStatus(uint32_t agora) {
  String json = "{";
  json += "\"estado\":\""; json += quarto::nomeEstado(estadoAtual); json += "\",";
  json += "\"temperatura\":"; json += String(temperaturaAtual, 1); json += ",";
  json += "\"umidade\":"; json += String(umidadeAtual, 0); json += ",";
    json += "\"maior_temperatura\":"; json += String(persistido.maiorTemperatura, 1); json += ",";
    json += "\"alertas\":"; json += String(persistido.alertas); json += ",";
  json += "\"reconhecimentos\":"; json += String(persistido.reconhecimentos);
  json += ",\"uptime_ms\":"; json += String(agora);
  json += "}";
  return json;
}

void enviarWebhookSeConfigurado() {
#ifdef QUARTO_WEBHOOK_URL
  if (!quarto::urlLocalSegura(QUARTO_WEBHOOK_URL)) {
    Serial.println("webhook recusado: endereco nao e privado/local");
    return;
  }
  HTTPClient http;
  http.setTimeout(3000);
  if (http.begin(QUARTO_WEBHOOK_URL)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-Quarto-Token", QUARTO_TOKEN);
    http.POST(jsonStatus(millis()));
    http.end();
  }
#endif
}

void iniciarRede() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(QUARTO_WIFI_SSID, QUARTO_WIFI_SENHA);
  const uint32_t limite = millis() + 20000;
  while (WiFi.status() != WL_CONNECTED &&
         static_cast<int32_t>(limite - millis()) > 0) {
    delay(250);
    esp_task_wdt_reset();
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("sem Wi-Fi: seguindo offline (LED, buzzer, botao)");
    return;
  }
  redeNoAr = true;
  const char* cabecalhos[] = {"X-Quarto-Token"};
  servidor.collectHeaders(cabecalhos, 1);
  servidor.on("/status", HTTP_GET, []() {
    servidor.send(200, "application/json", jsonStatus(millis()));
  });
  servidor.on("/", HTTP_GET, []() {
    String html = "<!doctype html><html lang=\"pt-BR\"><meta charset=\"utf-8\">"
                  "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
                  "<title>Quarto Fresco</title><h1>Quarto Fresco</h1><p>Estado: ";
    html += quarto::nomeEstado(estadoAtual);
    html += "</p><p>Temperatura: ";
    html += String(temperaturaAtual, 1);
    html += " graus. Umidade: ";
    html += String(umidadeAtual, 0);
    html += "%. Maior temperatura: ";
    html += String(persistido.maiorTemperatura, 1);
    html += " graus.</p><p>Para reconhecer ou silenciar, use POST com o cabecalho X-Quarto-Token.</p></html>";
    servidor.send(200, "text/html; charset=utf-8", html);
  });
  servidor.on("/reconhecer", HTTP_POST, []() {
    if (!autorizado()) { servidor.send(401, "application/json", "{\"erro\":\"token\"}"); return; }
    reconhecer(millis());
    servidor.send(200, "application/json", jsonStatus(millis()));
  });
  servidor.on("/silenciar", HTTP_POST, []() {
    if (!autorizado()) { servidor.send(401, "application/json", "{\"erro\":\"token\"}"); return; }
    silencioAteMs = millis() + kSilencioMs;
    servidor.send(200, "application/json", "{\"silenciado_minutos\":30}");
  });
  servidor.onNotFound([]() { servidor.send(404, "application/json", "{\"erro\":\"nao-encontrado\"}"); });
  servidor.begin();
  Serial.print("rede local no ar: http://");
  Serial.println(WiFi.localIP());
}
#endif  // QUARTO_TEM_REDE

// Le temperatura e umidade dos sensores analogicos calibrados:
// temperatura de 0 a 50 graus e umidade de 0 a 100% na faixa do ADC.
// Leitura colada nos extremos e cabo rompido ou curto: falha
// sustentada vira sem leitura, nunca quarto fresco.
void amostrarSensores(uint32_t agora) {
  const int brutoTemp = analogRead(kPinoTemperaturaAdc);
  const int brutoUmidade = analogRead(kPinoUmidadeAdc);
  const bool extremo = brutoTemp <= 5 || brutoTemp >= 4090 ||
                       brutoUmidade <= 5 || brutoUmidade >= 4090;
  if (extremo) {
    if (!emFalha) { emFalha = true; falhaDesdeMs = agora; }
    return;
  }
  emFalha = false;
  temperaturaAtual = (brutoTemp / 4095.0f) * 50.0f;
  umidadeAtual = (brutoUmidade / 4095.0f) * 100.0f;
}

void avaliar(uint32_t agora) {
  const bool leituraOk =
      !(emFalha && quarto::decorridoMs(falhaDesdeMs, agora) >= kFalhaSustentadaMs);
  if (leituraOk && temperaturaAtual > persistido.maiorTemperatura) {
    persistido.maiorTemperatura = temperaturaAtual;
    salvar();
  }
  const quarto::Leitura leitura{temperaturaAtual, umidadeAtual, leituraOk};
  const quarto::Estado novo =
      quarto::estadoComHisterese(estadoAtual, perfil, leitura);
  if (novo != estadoAtual) {
    estadoAtual = novo;
    persistido.ultimoEstado = static_cast<uint32_t>(novo);
    if (quarto::severidade(novo) >= 2) persistido.alertas++;
    salvar();
    Serial.print("estado: ");
    Serial.print(quarto::nomeEstado(novo));
    Serial.print(" temperatura=");
    Serial.print(temperaturaAtual, 1);
    Serial.print(" umidade=");
    Serial.println(umidadeAtual, 0);
#if QUARTO_TEM_REDE
    if (redeNoAr && quarto::severidade(novo) >= 2) enviarWebhookSeConfigurado();
#endif
  }
  aplicarSaidas(agora);
}

}  // namespace

// ESP-09 (2026-12-21): sequencia monotonica de versao persistida em
// NVS (anti-rollback). Downgrade detectado na partida fica registrado
// e sinalizado; a recusa na instalacao exige OTA assinado A/B e
// secure boot em hardware, aberto nomeado em docs/ESPECIALISTAS.md.
// O alerta local nunca e desligado por isto: aparelho de seguranca
// mudo e pior que aparelho em versao antiga sinalizada.
static constexpr uint32_t kFirmwareSeqEsp09 = 2;
static bool g_downgrade_detectado_esp09 = false;
static void VerificarAntiRollbackEsp09() {
  Preferences prefs_esp09;
  prefs_esp09.begin("esp09", false);
  const uint32_t persistida = prefs_esp09.getUInt("fw_seq", 0);
  if (quarto::DecidirVersao(kFirmwareSeqEsp09, persistida) ==
      quarto::DecisaoVersao::kDowngradeRecusado) {
    g_downgrade_detectado_esp09 = true;
    Serial.println("ESP-09: downgrade recusado, sequencia persistida maior");
  }
  // A sequencia persistida so avanca na confirmacao de saude da
  // imagem (Esp09OtaSaudeTick no loop): imagem nova que nao
  // confirma retorna a anterior sem virar downgrade.
  prefs_esp09.end();
  Serial.printf("ESP-09: sequencia %u, downgrade detectado: %s\n",
                static_cast<unsigned>(kFirmwareSeqEsp09),
                g_downgrade_detectado_esp09 ? "sim" : "nao");
}

void setup() {
  VerificarAntiRollbackEsp09();
  Serial.begin(115200);
  // Motivo do ultimo reinicio (ESP-09): brownout, watchdog e panico
  // ficam visiveis no serial, nunca reinicio silencioso sem causa.
  Serial.print("motivo do reinicio (esp_reset_reason): ");
  Serial.println(static_cast<int>(esp_reset_reason()));
  pinMode(kPinoBotao, INPUT_PULLUP);
  pinMode(kPinoLedVerde, OUTPUT);
  pinMode(kPinoLedAmarelo, OUTPUT);
  pinMode(kPinoLedVermelho, OUTPUT);
  pinMode(kPinoBuzzer, OUTPUT);
  analogReadResolution(12);

  prefs.begin("quarto", false);
  persistido.maiorTemperatura = prefs.getFloat("maior", 0);
  persistido.alertas = prefs.getUInt("alertas", 0);
  persistido.reconhecimentos = prefs.getUInt("reconh", 0);
  persistido.ultimoEstado = prefs.getUInt("estado", 4);
  Serial.print("maior temperatura gravada: ");
  Serial.println(persistido.maiorTemperatura, 1);

  esp_task_wdt_config_t wdt = {};
  wdt.timeout_ms = 30000;
  wdt.trigger_panic = true;
  esp_task_wdt_init(&wdt);
  esp_task_wdt_add(nullptr);

#if QUARTO_TEM_REDE
  iniciarRede();
#else
  Serial.println("modo offline (sem secrets.h): LED, buzzer e botao");
#endif
  ultimoBaldeMs = millis();
  falhaDesdeMs = millis();
}

void loop() {
  quarto::ota_aparelho::Esp09OtaSaudeTick(kFirmwareSeqEsp09);
  esp_task_wdt_reset();
  const uint32_t agora = millis();
  amostrarSensores(agora);
  if (quarto::decorridoMs(ultimoBaldeMs, agora) >= kBaldeMs) {
    ultimoBaldeMs = agora;
    avaliar(agora);
  }
  const bool botao = digitalRead(kPinoBotao) == LOW;
  if (botao && !botaoAnterior) botaoDesdeMs = agora;
  if (!botao && botaoAnterior && quarto::decorridoMs(botaoDesdeMs, agora) >= 800) {
    reconhecer(agora);  // segurar 0,8 s: evita toque acidental
  }
  botaoAnterior = botao;
#if QUARTO_TEM_REDE
  if (redeNoAr) servidor.handleClient();
#endif
  delay(2);
}
