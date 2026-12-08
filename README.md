# Resonanz Violin

Instrumento VST3 de cordas friccionadas por **physical modeling** (guia de onda digital + modelo de fricção do arco + ressonâncias de corpo), para Windows.

## Combinações
- 1 Violino
- 1 Cello
- 1 Violino + 1 Cello (opção de cello uma oitava abaixo)
- Vários Violinos (2 a 8), com **atraso em ms** entre os músicos, desafinação aleatória em cents e abertura estéreo

## Controles
Pressão e posição do arco, brilho, vibrato (velocidade/profundidade), ataque, release, volume, teto do limiter e soft clipper.
Teclado na tela + entrada MIDI de qualquer teclado controlador.

## Proteção de saída
`ScopedNoDenormals` no processBlock, sanitização de NaN/Inf e denormais por amostra, limiter de pico (ataque instantâneo), soft clipper (tanh) e teto rígido. Cada corda se reinicia sozinha se gerar valor inválido.

## Compilar no GitHub (somente Windows)
1. Crie um repositório e envie estes arquivos.
2. A Action **Build Windows VST3** roda automaticamente (ou em Actions → Run workflow).
3. Baixe o artefato `ResonanzViolin-VST3-Windows` e copie `Resonanz Violin.vst3` para `C:\Program Files\Common Files\VST3`.

## Compilar localmente (Windows, com MSVC e Ninja)
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
O JUCE 8 é baixado automaticamente pelo CMake.


## Atualização do modelo de violino

- O violino agora usa uma excitação de arco não linear com comportamento stick-slip, para produzir harmônicos e ataque mais característicos de cordas friccionadas.
- Foram ajustadas as ressonâncias do corpo do violino e a resposta de contato do arco.
- As alterações também se aplicam ao modo de vários violinos e à combinação Violino + Cello.
- O algoritmo de geração sonora do Cello foi preservado; seus coeficientes de ressonância e sua rotina de processamento não foram modificados.


## Atualização de timbre e reverb
- O violino foi refinado com vibrato mais perceptível e maior presença das ressonâncias do corpo, tomando como referência auditiva o áudio SWAM Violin fornecido.
- Foi adicionado reverb estéreo com controles `Reverb Mix` e `Reverb Room`. `Reverb Mix = 0` mantém o sinal seco e o efeito desligado.
- O modelo de Cello e seus parâmetros físicos não foram alterados; o reverb é opcional e fica totalmente seco por padrão.
