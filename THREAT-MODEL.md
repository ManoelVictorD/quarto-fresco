# Modelo de ameaças: Quarto Fresco

## Ativos
A confiança do alerta, o token da rede local e o histórico de temperatura do quarto.

## Ameaças e controles
- **Sensor morto fingindo quarto fresco:** leitura fora da faixa e falha sustentada viram sem leitura, com buzzer.
- **Rede local:** token em tempo constante, webhook só para endereço privado, sem credencial padrão, modo offline sem secrets.h.
- **OTA:** guardas ESP-09 herdadas, anti-rollback e assinatura; OTA desligado por padrão.
- **Falsa garantia de saúde:** limiar declarado como valor de projeto; mal-estar é socorro pelo 192.
- **Baseline A57 a A64:** entrada validada, saída codificada, segredo fora do código, dependência auditada, log sem dado pessoal, erro sem vazamento, limite de tamanho e taxa, recuperação documentada.
- **Canário:** URL abaixo nunca acessada pelo projeto.

- **Canary token (A49) plantado em 31/12/2026:** https://vo2vgosyrum9vbpy2frsfrkq9.canarytokens.com/
- **Matriz A65:** camadas de teste em `docs/MATRIZ-TESTES.md`, com limiares por perfil, histerese e sem leitura provados em unidade, mutação e gate visual.
