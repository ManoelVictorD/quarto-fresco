// Mutacao dirigida do nucleo: cada mutante precisa ser morto pelos
// testes. Restaura o arquivo original sempre, mesmo em falha.
import { execFileSync } from "node:child_process";
import { readFileSync, writeFileSync } from "node:fs";

const caminho = new URL("../web/src/core.js", import.meta.url);
const original = readFileSync(caminho, "utf8");
const mutantes = [
  ["perigo do idoso 32 vira 34", "idoso: Object.freeze({ rotulo: \"Idoso\", atencao: 28, quente: 30, perigo: 32 })", "idoso: Object.freeze({ rotulo: \"Idoso\", atencao: 28, quente: 30, perigo: 34 })"],
  ["atencao do adulto 29 vira 27", "adulto: Object.freeze({ rotulo: \"Adulto\", atencao: 29, quente: 31, perigo: 33 })", "adulto: Object.freeze({ rotulo: \"Adulto\", atencao: 27, quente: 31, perigo: 33 })"],
  ["sem leitura vira fresco", 'estado: "sem-leitura", indice: null, acao: "Sensor sem leitura', 'estado: "fresco", indice: null, acao: "Sensor sem leitura'],
  ["umidade alta deixa de pesar", "const ajuste = u >= 70 ? (u - 70) * 0.08 : u <= 20 ? 0.5 : 0;", "const ajuste = 0;"],
  ["histerese some", "if ((atual.indice !== null && atual.indice !== undefined) && atual.indice >= piso - margem)", "if (false)"],
  ["faixa do sensor some", "if ((t === null || t === undefined) || (u === null || u === undefined) || t < -10 || t > 60 || u < 0 || u > 100)", "if ((t === null || t === undefined) || (u === null || u === undefined))"],
];

let mortos = 0;
try {
  for (const [nome, de, para] of mutantes) {
    if (!original.includes(de)) {
      console.error(`mutante nao aplicavel (trecho sumiu): ${nome}`);
      process.exitCode = 1;
      continue;
    }
    writeFileSync(caminho, original.replace(de, para));
    try {
      execFileSync(process.execPath, ["--test", "tests/core.test.mjs"], { stdio: "pipe" });
      console.error(`MUTANTE SOBREVIVEU: ${nome}`);
      process.exitCode = 1;
    } catch {
      mortos += 1;
      console.log(`mutante morto: ${nome}`);
    } finally {
      writeFileSync(caminho, original);
    }
  }
} finally {
  writeFileSync(caminho, original);
}
console.log(`mutacao: ${mortos}/${mutantes.length} mortos (break: 100%)`);
if (mortos !== mutantes.length) process.exit(1);
