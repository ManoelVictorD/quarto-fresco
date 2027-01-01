# Runbook do quarto-fresco: calor, umidade e noite segura

Este runbook é do sensor de temperatura e umidade no quarto de
idoso, criança, adulto ou pet. O ESP32 calcula o índice de calor,
classifica fresco, atenção, quente, perigo ou sem leitura pelo
perfil de quem dorme ali, acende LED, toca buzzer e avisa no celular
pela rede local. Limiar do idoso: atenção a 28, quente a 30 e perigo
a 32 de índice, com histerese para não oscilar na borda. O simulador
em `web/` usa o mesmo núcleo de `web/src/core.js`.

## Subida e publicação

Simulador: merge na main dispara `pages.yml`, que empacota `web/`
com `.well-known/security.txt`. Antes de subir, rode `npm test`,
`npm run coverage`, `npm run mutation` e o gate visual de
`tests/visual-regression.mjs`. Firmware: `pio test -e native` prova o
núcleo no host e `pio run -e esp32dev` compila o aparelho, dentro de
`firmware/`. Sem `secrets.h` o aparelho nasce offline, sem
credencial padrão: LED e buzzer funcionam, rede local e webhook só
com o arquivo do dono. Trocar o perfil de quem dorme no quarto é
configuração do aparelho, não edição de limiar no código.

## Saúde acompanhada

Página: `uptime.yml` de hora em hora confere o simulador publicado
e abre issue de alerta se cair. Aparelho: watchdog de 30 segundos,
avaliação a cada 5 segundos e estado sem leitura com buzzer quando o
sensor morre, nunca fingindo quarto fresco. Histórico da noite no
simulador mostra máxima, alertas e reconhecimentos; o botão de
reconhecimento silencia o buzzer por 30 minutos e registra o toque.
Umidade abaixo de 20 por cento entra como ar seco na ação sugerida,
com água ao alcance e umidificador ou pano úmido.

## Diagnóstico de sintomas do quarto

Alerta de perigo com quarto aparentemente fresco: sensor encostado
em parede que pegou sol, perto de lâmpada ou com umidade alta
pesando no índice; confira a leitura bruta e a posição do sensor
longe da cama e da janela. Silêncio em noite quente: sensor fora da
faixa vira sem leitura e precisa buzinar; se não buzina, confira
alimentação, cabo dos pinos de leitura e o motivo do reinício no
serial. Oscilação entre atenção e quente a cada minuto: histerese
de 0,7 deveria segurar a borda, leitura saltando indica sensor
solto ou fonte ruidosa. Webhook não chega no celular: token da rede
local recusado ou endereço fora da rede privada, o aviso local segue
funcionando offline. Pessoa passando mal é socorro pelo 192, o
aparelho avisa, não trata.

## Rollback do simulador e do firmware

Simulador: reverta o commit na main e o `pages.yml` republica a
versão anterior com as baselines visuais do mesmo commit. Firmware:
a sequência de versão persistida recusa imagem mais antiga; voltar é
gravar por cabo a imagem anterior aceita ou publicar correção com
sequência maior, nunca forçar downgrade. Histórico e maior
temperatura ficam na memória do aparelho entre gravações, para
julgar se o ajuste de posição do sensor melhorou a noite seguinte.
Limiar alterado sem registrar perfil e motivo reprova na revisão.

## Escalação e relato que ajuda

Responsável: Manoel Victor Duarte. Relato útil traz perfil de quem
dorme no quarto, temperatura e umidade lidas, estado mostrado,
horário do alerta, se o botão reconheceu e o que foi feito para
resfriar. Segurança do repositório pelo canal privado do
`SECURITY.md`. Emergência de saúde é pelo 192, emergência elétrica
do ar-condicionado é com eletricista, não com este projeto.
