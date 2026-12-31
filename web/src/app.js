import { PERFIS, ESTADOS, classificar, resumirHistorico, gerarCsv } from "./core.js";
import { EXEMPLOS } from "./dados.js";
const $ = (id) => document.getElementById(id);
const historico = [];
function el(tag, texto, classe) {
  const node = document.createElement(tag);
  if ((texto !== null && texto !== undefined)) node.textContent = texto;
  if (classe) node.className = classe;
  return node;
}
function sincronizar() {
  $("temperatura-saida").textContent = Number($("temperatura").value).toLocaleString("pt-BR");
  $("umidade-saida").textContent = $("umidade").value;
}
function registrar(perfil, temperatura, umidade, leituraOk) {
  const r = classificar(perfil, { temperatura, umidade, leituraOk });
  const item = { quando: new Date().toISOString(), perfil, temperatura, umidade, indice: r.indice, estado: r.estado };
  historico.push(item);
  const caixa = $("resultado"); caixa.replaceChildren();
  caixa.append(el("h3", `${ESTADOS[r.estado]}${(r.indice !== null && r.indice !== undefined) ? ` · índice de calor ${r.indice.toLocaleString("pt-BR")} °C` : ""}`, `estado-${r.estado}`));
  caixa.append(el("p", `${PERFIS[perfil].rotulo} · ${temperatura} °C · umidade de ${umidade}%.`));
  caixa.append(el("p", r.acao));
  const lista = $("historico"); lista.replaceChildren();
  for (const h of [...historico].reverse()) {
    lista.append(el("li", `${h.quando.slice(11, 19)} · ${PERFIS[h.perfil].rotulo} · ${h.temperatura} °C · ${h.umidade}% · ${ESTADOS[h.estado]}`));
  }
  const s = resumirHistorico(historico);
  const resumo = $("resumo"); resumo.replaceChildren();
  resumo.append(el("p", `${s.total} leitura(s), máxima de ${s.maxima} °C, mínima de ${s.minima} °C, ${s.alertas} alerta(s) de quarto quente ou perigo.`));
  $("estado-form").textContent = "Leitura registrada.";
}
$("temperatura").addEventListener("input", sincronizar);
$("umidade").addEventListener("input", sincronizar);
$("form-leitura").addEventListener("submit", (ev) => {
  ev.preventDefault();
  registrar($("perfil").value, Number($("temperatura").value), Number($("umidade").value), !$("sem-leitura").checked);
});
for (const ex of EXEMPLOS) {
  const b = el("button", ex.nome); b.type = "button";
  b.addEventListener("click", () => {
    $("perfil").value = ex.perfil; $("temperatura").value = ex.temperatura; $("umidade").value = ex.umidade;
    $("sem-leitura").checked = false; sincronizar();
const carimbo = $("carimbo");
carimbo.dataset.estado = "pronto";
carimbo.setAttribute("aria-busy", "false");
carimbo.textContent = "Simulador pronto: ajuste e classifique.";
    registrar(ex.perfil, ex.temperatura, ex.umidade, true);
  });
  $("exemplos").append(b);
}
$("exportar-csv").addEventListener("click", () => {
  const blob = new Blob([gerarCsv(historico)], { type: "text/csv;charset=utf-8" });
  const a = document.createElement("a"); a.href = URL.createObjectURL(blob);
  a.download = "quarto-fresco-historico.csv"; a.click(); URL.revokeObjectURL(a.href);
});
$("limpar").addEventListener("click", () => {
  historico.length = 0; $("historico").replaceChildren();
  $("resumo").replaceChildren(el("p", "Histórico limpo.", "vazio"));
});
sincronizar();
const carimbo = $("carimbo");
carimbo.dataset.estado = "pronto";
carimbo.setAttribute("aria-busy", "false");
carimbo.textContent = "Simulador pronto: ajuste e classifique.";
