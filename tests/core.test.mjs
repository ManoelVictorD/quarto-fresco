import assert from "node:assert/strict";
import test from "node:test";
import { PERFIS, classificar, estadoComHisterese, indiceCalor, resumirHistorico, gerarCsv } from "../web/src/core.js";
import { FONTE, EXEMPLOS } from "../web/src/dados.js";

test("limiares por perfil em ordem crescente", () => {
  for (const perfil of Object.values(PERFIS)) {
    assert.ok(perfil.atencao < perfil.quente && perfil.quente < perfil.perigo);
  }
});
test("fresco, atencao, quente e perigo", () => {
  assert.equal(classificar("idoso", { temperatura: 24, umidade: 55 }).estado, "fresco");
  assert.equal(classificar("idoso", { temperatura: 28.5, umidade: 15 }).estado, "atencao");
  assert.equal(classificar("crianca", { temperatura: 30.5, umidade: 40 }).estado, "quente");
  assert.equal(classificar("idoso", { temperatura: 32.5, umidade: 60 }).estado, "perigo");
});
test("sem leitura nunca vira fresco", () => {
  assert.equal(classificar("idoso", { temperatura: 24, umidade: 55, leituraOk: false }).estado, "sem-leitura");
  assert.equal(classificar("idoso", { temperatura: 99, umidade: 55 }).estado, "sem-leitura");
});
test("umidade alta pesa no indice", () => {
  assert.ok(indiceCalor(30, 90) > indiceCalor(30, 50));
});
test("histerese segura a descida", () => {
  assert.equal(estadoComHisterese("quente", "idoso", { temperatura: 29.6, umidade: 40 }).estado, "quente");
  assert.equal(estadoComHisterese("quente", "idoso", { temperatura: 27, umidade: 40 }).estado, "fresco");
});
test("historico, csv e fonte com data", () => {
  const leituras = [{ quando: "2026-12-31T22:00:00Z", perfil: "idoso", temperatura: 31, umidade: 40, indice: 31, estado: "quente" }];
  assert.equal(resumirHistorico(leituras).alertas, 1);
  assert.match(gerarCsv(leituras), /quente/);
  assert.equal(FONTE.validoAte, "2027-03-31");
  assert.equal(EXEMPLOS.length, 4);
});
test("ramos de borda da classificacao e do indice", () => {
  assert.equal(indiceCalor("quente", 50), null);
  assert.equal(indiceCalor(30, undefined), null);
  assert.equal(indiceCalor(30, 15), 30.5);
  assert.equal(indiceCalor(30, 50), 30);
  assert.equal(classificar("desconhecido", { temperatura: 24, umidade: 55 }).estado, "fresco");
  assert.equal(classificar("idoso").estado, "sem-leitura");
  assert.equal(classificar("idoso", { temperatura: -20, umidade: 55 }).estado, "sem-leitura");
  assert.equal(classificar("idoso", { temperatura: 24, umidade: 101 }).estado, "sem-leitura");
  assert.equal(classificar("idoso", { temperatura: 24, umidade: -1 }).estado, "sem-leitura");
  assert.match(classificar("idoso", { temperatura: 28.5, umidade: 15 }).acao, /ar seco/);
  assert.match(classificar("idoso", { temperatura: 28.5, umidade: 50 }).acao, /ventile/);
});
test("ramos de borda da histerese, historico e csv", () => {
  assert.equal(estadoComHisterese("sem-leitura", "idoso", { temperatura: 24, umidade: 55 }).estado, "fresco");
  assert.equal(estadoComHisterese("fresco", "idoso", { temperatura: 33, umidade: 55 }).estado, "perigo");
  assert.equal(estadoComHisterese("perigo", "desconhecido", { temperatura: 32.8, umidade: 40 }).estado, "perigo");
  assert.equal(estadoComHisterese("quente", "idoso", { temperatura: 24, umidade: 55, leituraOk: false }).estado, "sem-leitura");
  assert.deepEqual(resumirHistorico([]), { total: 0, maxima: null, minima: null, alertas: 0 });
  assert.deepEqual(resumirHistorico([{ temperatura: "x" }]), { total: 0, maxima: null, minima: null, alertas: 0 });
  assert.match(gerarCsv([{ quando: "t", perfil: "idoso", temperatura: 31, umidade: 40, estado: 'a"b' }]), /"a""b"/);
  assert.match(gerarCsv([{ quando: "t", perfil: "idoso", temperatura: 31, umidade: 40, indice: 31, estado: null }]), /31;""\n$/);
});
test("adulto tem limiar de atencao mais alto que idoso", () => {
  assert.equal(classificar("adulto", { temperatura: 28.5, umidade: 50 }).estado, "fresco");
  assert.equal(classificar("idoso", { temperatura: 28.5, umidade: 50 }).estado, "atencao");
});
