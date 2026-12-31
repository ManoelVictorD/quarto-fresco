export const FONTE = Object.freeze({
  nome: "INMET e Meteored, onda de calor e umidade baixa",
  data: "18 a 21/12/2026",
  atualizadoEm: "2026-12-31",
  validoAte: "2027-03-31",
  resumo: "Calor de grande perigo e umidade perto de 15% na semana do Natal: o quarto de idoso e de criança é risco silencioso à noite.",
});
export const EXEMPLOS = Object.freeze([
  { nome: "Noite fresca", perfil: "idoso", temperatura: 24, umidade: 55 },
  { nome: "Quarto esquentando", perfil: "crianca", temperatura: 29.5, umidade: 35 },
  { nome: "Ar seco da tarde", perfil: "idoso", temperatura: 28.5, umidade: 15 },
  { nome: "Perigo silencioso", perfil: "idoso", temperatura: 32.5, umidade: 60 },
]);
