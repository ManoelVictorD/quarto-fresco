import assert from "node:assert/strict";
import test from "node:test";
import { classificar, indiceCalor } from "../web/src/core.js";
function rng(seed) { let s = seed >>> 0; return () => { s = (s * 1664525 + 1013904223) >>> 0; return s / 4294967296; }; }
test("fuzz: classificar nunca quebra e estado e fechado", () => {
  const rand = rng(20261231);
  const estados = new Set(["fresco", "atencao", "quente", "perigo", "sem-leitura"]);
  const perfis = ["idoso", "crianca", "adulto", "pet", "lixo"];
  for (let i = 0; i < 10000; i += 1) {
    const c = classificar(perfis[Math.floor(rand() * perfis.length)], {
      temperatura: (rand() - 0.1) * 70, umidade: (rand() - 0.1) * 130, leituraOk: rand() > 0.1,
    });
    assert.ok(estados.has(c.estado));
    assert.ok(c.indice === null || Number.isFinite(c.indice));
  }
  let anterior = -1;
  const ordem = ["fresco", "atencao", "quente", "perigo"];
  for (let t = 20; t <= 36; t += 1) {
    const c = classificar("idoso", { temperatura: t, umidade: 50 });
    assert.ok(ordem.indexOf(c.estado) >= anterior);
    anterior = ordem.indexOf(c.estado);
  }
  assert.ok(indiceCalor(30, 90) > indiceCalor(30, 50));
});
