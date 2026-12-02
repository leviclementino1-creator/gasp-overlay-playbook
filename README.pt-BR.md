# 🗡️ GASP Overlay Playbook — em português

**Armas, posturas e combate por cima do Game Animation Sample da Epic, sem mexer em nenhum grafo do GASP.**

Guia, plugin pronto e scripts, tirados da construção de um RPG de ação co-op em terceira pessoa na **Unreal Engine 5.8**
com motion matching, doze classes de arma, criaturas e muita medição. A documentação completa está em inglês
([README](README.md)); aqui vai o resumo.

## A ideia em uma frase

Uma locomoção só (a do GASP), e a arma como **overlay**: um AnimBlueprint de **pós-processamento**, montado **por
código C++**, que segura a pose da arma por cima do movimento do GASP, devolve uma parte do balanço do corpo para não
ficar duro, troca os dedos pela empunhadura e solta quando um golpe traz os próprios braços.

## O que tem aqui

- **`Plugins/GaspOverlayKit`** — plugin para colocar no seu projeto:
  - `UOverlayAnimInstance`: a classe-pai do overlay, que decide quanto da pose da arma aparece (`CarryOff`, com espera,
    subida e descida suaves);
  - `UGaspOverlayLibrary`: `ApplyOverlay` do jeito certo (sem reiniciar o motion matching), `NudgeMotionMatching`;
  - `UOverlayKitEditorLibrary`: monta o AnimBlueprint do overlay por código, lê e escreve o que o Python não alcança
    (choosers, bancos de pose search, Niagara), lista os nomes reais das variáveis de um Blueprint;
  - comandos `Playbook.Film` e `Playbook.Move`: filmar o jogo fora da tela, em passo fixo, com os números de cada quadro.
- **`python/`** e **`tools/`** — rodar scripts de editor sem abrir o editor, filmar, comparar lado a lado.
- **`docs/`** — dez guias: arquitetura, a receita do overlay, armadilhas do GASP, scripts de editor, grafos por C++,
  testes filmados, retarget, combate, build, e como trabalhar com um agente de IA.

## Começo rápido

```powershell
# 1. copie Plugins/GaspOverlayKit para o seu projeto e compile
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" MeuJogoEditor Win64 Development -Project="C:\MeuJogo\MeuJogo.uproject" -WaitMutex

# 2. monte um overlay por script
& tools\run_python.ps1 -Project C:\MeuJogo\MeuJogo.uproject -Script python\example_build_overlay.py

# 3. filme, fora da tela, com números por quadro
& tools\film.ps1 -Project C:\MeuJogo\MeuJogo.uproject -Map /Game/Maps/Arena -Commands "Playbook.Move 1 0 3, Playbook.Film 4 andar" -Name andar
```

## A regra que fez funcionar

Nunca julgar uma pose por um print. Filmar em passo fixo, anotar os ossos a cada quadro, pôr o original do pacote ao
lado e comparar números. Cada guia diz qual número achou qual bug.

Licença MIT. Feito por [Levi Clementino](https://github.com/leviclementino1-creator) com o Claude Code.
