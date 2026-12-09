# Validação desta entrega

## Executado com sucesso

- Compilação C++17 do núcleo com STK 4.6.2 real (GCC), sem fast-math.
- Configuração CMake em modo de testes de DSP, compilação e CTest: 1/1 suite passou.
- Testes de NaN, Inf positivo/negativo e subnormal; teto de -1 dBFS; vinculação
  estéreo e recuperação do limiter; geração de áudio por violino e cello;
  polifonia e saída em 22,05 / 44,1 / 48 / 96 / 192 kHz; release e sustain.
- Conferência sintática dos arquivos de integração JUCE 8.0.6 via GCC.
- Leitura do YAML de Actions: um único job Windows, compilação VST3, testes e ZIP.

## Não executado neste ambiente

- Compilação final com MSVC / Windows SDK no Windows.
- Execução do workflow em um repositório GitHub.
- Abertura e reprodução em uma DAW Windows, teste auditivo ou validador VST3 de host.

O ZIP é um **projeto de código-fonte**, não um binário VST3 já compilado.
O workflow gera o ZIP do plugin depois de uma execução bem-sucedida.
