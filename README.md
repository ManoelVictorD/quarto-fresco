# Quarto Fresco

ESP32 com sensor de temperatura e umidade no quarto de idoso e criança: limiar por perfil, alerta local e no celular, histórico e simulador sem hardware.

## A dor

Calor de grande perigo e umidade perto de 15% na semana do Natal (INMET e Meteored, 18 a 21/12/2026): o quarto esquenta em silêncio à noite e quem cuida só descobre quando a pessoa já passou mal.

## O que faz

- Mede temperatura e umidade, calcula índice de calor e classifica fresco, atenção, quente, perigo ou sem leitura.
- Limiar por perfil: idoso, criança, adulto e pet, com histerese para não oscilar.
- LED, buzzer, botão de reconhecimento, página na rede local com token e webhook local para o celular.
- Simulador web com exemplos, histórico da noite e exportação CSV, sem hardware.

Demo: https://manoelvictord.github.io/quarto-fresco/

## Como rodar

```bash
npm test
# firmware: ver docs/FIRMWARE.md
```

- **Canary token (A49) plantado em 31/12/2026:** https://vo2vgosyrum9vbpy2frsfrkq9.canarytokens.com/

Licença MIT. Autor: Manoel Victor Duarte.

## Matriz A65 de camadas de teste

A matriz de camadas de teste do quarto está em
`docs/MATRIZ-TESTES.md`: unidade do núcleo de temperatura e umidade,
Unity no host, cobertura com threshold, mutação com break, axe e
regressão visual nos três tamanhos, console silencioso, firmware
compilado e HIL nomeado como não aplicável sem bancada, nunca por
improbabilidade.
