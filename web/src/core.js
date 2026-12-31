// Quarto Fresco - nucleo de regras (puro, testavel, sem DOM).
// Onda de calor de grande perigo e umidade perto de 15% na semana do
// Natal (INMET e Meteored, 18 a 21/12/2026): o quarto de idoso e de
// crianca esquenta em silencio a noite. O ESP32 mede temperatura e
// umidade, classifica por perfil e alerta local e no celular.
// Limiares sao valores de projeto ajustaveis, nao norma de saude.
export const PERFIS = Object.freeze({
  idoso: Object.freeze({ rotulo: "Idoso", atencao: 28, quente: 30, perigo: 32 }),
  crianca: Object.freeze({ rotulo: "Criança", atencao: 28, quente: 30, perigo: 32 }),
  adulto: Object.freeze({ rotulo: "Adulto", atencao: 29, quente: 31, perigo: 33 }),
  pet: Object.freeze({ rotulo: "Pet", atencao: 28, quente: 30, perigo: 32 }),
});
export const ESTADOS = Object.freeze({
  fresco: "Fresco", atencao: "Atenção", quente: "Quente",
  perigo: "Perigo", "sem-leitura": "Sem leitura",
});
function numero(valor) {
  const n = typeof valor === "number" ? valor : Number(valor);
  return Number.isFinite(n) ? n : null;
}
// Indice de calor simplificado: umidade alta pesa na sensacao.
export function indiceCalor(temperatura, umidade) {
  const t = numero(temperatura); const u = numero(umidade);
  if ((t === null || t === undefined) || (u === null || u === undefined)) return null;
  const ajuste = u >= 70 ? (u - 70) * 0.08 : u <= 20 ? 0.5 : 0;
  return Math.round((t + ajuste) * 10) / 10;
}
export function classificar(perfil, leitura = {}) {
  const limiares = PERFIS[perfil] ?? PERFIS.adulto;
  if (leitura.leituraOk === false) return { estado: "sem-leitura", indice: null, acao: "Sensor sem leitura: confira o aparelho, nunca presuma quarto fresco." };
  const t = numero(leitura.temperatura); const u = numero(leitura.umidade);
  if ((t === null || t === undefined) || (u === null || u === undefined) || t < -10 || t > 60 || u < 0 || u > 100) {
    return { estado: "sem-leitura", indice: null, acao: "Leitura fora da faixa do sensor: confira o aparelho." };
  }
  const indice = indiceCalor(t, u);
  const seco = u < 20;
  if (indice >= limiares.perigo) return { estado: "perigo", indice, seco, acao: "Perigo: resfrie o quarto agora, ofereça água e confira a pessoa. Sinal de mal-estar é socorro pelo 192." };
  if (indice >= limiares.quente) return { estado: "quente", indice, seco, acao: "Quente: ventilador ou ar, janela quando refrescar fora, água ao alcance e roupa leve." };
  if (indice >= limiares.atencao) return { estado: "atencao", indice, seco, acao: seco ? "Atenção e ar seco: água ao alcance, pano úmido ou umidificador e conferir de novo em meia hora." : "Atenção: ventile o quarto e confira de novo em meia hora." };
  return { estado: "fresco", indice, seco, acao: "Quarto fresco. Mantenha água ao alcance e o monitoramento ligado." };
}
export function estadoComHisterese(anterior, perfil, leitura, margem = 0.7) {
  const atual = classificar(perfil, leitura);
  const ordem = ["fresco", "atencao", "quente", "perigo"];
  if (!ordem.includes(anterior) || atual.estado === "sem-leitura") return atual;
  if (ordem.indexOf(atual.estado) >= ordem.indexOf(anterior)) return atual;
  const limiares = PERFIS[perfil] ?? PERFIS.adulto;
  const piso = { atencao: limiares.atencao, quente: limiares.quente, perigo: limiares.perigo }[anterior];
  if ((atual.indice !== null && atual.indice !== undefined) && atual.indice >= piso - margem) {
    return { ...atual, estado: anterior, acao: `Ainda em ${ESTADOS[anterior].toLowerCase()} pela histerese: ${atual.acao}` };
  }
  return atual;
}
export function resumirHistorico(leituras) {
  const validas = leituras.filter((l) => numero(l.temperatura) !== null);
  if (!validas.length) return { total: 0, maxima: null, minima: null, alertas: 0 };
  const temps = validas.map((l) => Number(l.temperatura));
  return { total: validas.length, maxima: Math.max(...temps), minima: Math.min(...temps),
    alertas: validas.filter((l) => ["quente", "perigo"].includes(l.estado)).length };
}
export function gerarCsv(leituras) {
  const escapar = (v) => `"${String(v ?? "").replaceAll('"', '""')}"`;
  const linhas = ["quando;perfil;temperatura;umidade;indice;estado"];
  for (const l of leituras) linhas.push([l.quando, l.perfil, l.temperatura, l.umidade, l.indice ?? "", escapar(l.estado)].join(";"));
  return linhas.join("\n") + "\n";
}
