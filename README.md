# elzo-clock-c (`eclock`)

Dashboard de relógio no terminal com widgets assíncronos, escrito do zero em **C (C99 / POSIX.1-2008)** com zero dependências externas de pacotes, 100% compatível com a especificação e ecossistema do `elzo-clock`.

![Relógio com o tema Travessia ao amanhecer, de dia, no entardecer e à noite, com painéis ESAA, Agenda Google e Conversas](docs/travessia.svg)

*O tema Travessia em quatro momentos do dia, em um terminal de 150 × 42 células, com dados de exemplo.*

## Funcionalidades

- **Relógio digital grande**: Dígitos em blocos sólidos `█` (fonte bricks, escalas 1 a 3).
- **Data opcional**: Formatada em português (`pt-BR` padrão) ou inglês (`en`).
- **Widgets assíncronos**: Execução em segundo plano (`pthread`) sem travar a interface da TUI.
- **Painel operacional ESAA**: Acompanhamento da máquina de estados, integridade (`verify`) e tarefas elegíveis, com largura proporcional dinâmica (2:1:1).
- **Compatibilidade total**: Usa o mesmo arquivo de configuração `~/.config/elzo-clock/config.toml` do ecossistema `elzo-clock`.
- O tema **Travessia** acompanha a hora local: o sol e a lua cruzam o céu, e as cores mudam aos poucos entre amanhecer, dia, entardecer e noite, com fases da lua, nuvens, estrelas e, se você quiser, o tempo real da sua cidade. Configurações antigas com `serra-lunar` ou `akita` continuam funcionando.
- **Visitas em pixel art**: 85 cenas que cruzam o céu de vez em quando, com feriados, cotidiano, memes e aniversários ([veja abaixo](#visitas)).
- **Descanso de tela**: com `f`, ou sozinho depois de alguns minutos, o céu ocupa a tela inteira, com o vale que fica escondido atrás dos painéis.
- **Segurança integrada**: Execução direta via `argv` sem shell por padrão, allowlist opcional, higienização de sequências ANSI/C0, mascaramento de segredos (tokens OAuth, PATs, JWTs, chaves PEM) e modo de privacidade.
- **Atalhos interativos**: `q` sair · `r` refresh · `s` segundos · `d` data · `+/-` tamanho · `t` painéis · `v` visita · `f` descanso de tela.

## Compilação e Instalação

### Compilar binário de release

```bash
git clone https://github.com/elzobrito/elzo-clock-c.git
cd elzo-clock-c
make
```

O executável é gerado em `bin/eclock`.

### Testes com AddressSanitizer (ASan)

```bash
make test ASAN=1
```

Executa todos os testes unitários com verificação rigorosa de integridade de memória.

### Instalar no PATH do usuário

```bash
install -Dm755 -t ~/.local/bin bin/eclock scripts/eclock-sky
```

Os painéis ESAA, Agenda Google e Conversas usam os outros arquivos `eclock-*` e `eclock_*.py` da pasta `scripts`, que precisam ficar no mesmo diretório.

Para atualizar, recompile tudo antes de instalar de novo:

```bash
git pull
make clean
make
install -Dm755 -t ~/.local/bin bin/eclock scripts/eclock-sky
```

Se o relógio estiver aberto, feche e abra de novo para ver a versão nova.

## Uso

```bash
eclock
```

### Selecionar Workspaces via CLI

```bash
eclock --path /home/elzobrito
eclock --conv-path /home/elzobrito/desenvolvimento/conversation-esaa
eclock --path /home/elzobrito/desenvolvimento/elzo-clock-c --conv-path /home/elzobrito/desenvolvimento/conversation-esaa
```

- `--path`: valida a presença de `.roadmap/` e direciona o widget `eclock-esaa` em memória para o workspace especificado.
- `--conv-path`: valida a presença de `.conversation-esaa/` (ou `topics.json`) e direciona o widget `eclock-topics` em memória para o workspace especificado.

## Atalhos de Teclado

| Tecla | Ação |
| :--- | :--- |
| `q` / `Esc` | Sair do aplicativo |
| `r` | Forçar atualização imediata de todos os widgets |
| `s` | Alternar exibição de segundos |
| `d` | Alternar exibição da linha de data |
| `p` | Configurar interativamente o caminho do workspace ESAA (`eclock-esaa`) |
| `c` | Configurar interativamente o caminho do Conversation ESAA (`eclock-topics`) ou resetar para o padrão |
| `+` / `=` | Aumentar tamanho dos dígitos (escala 1 a 3) |
| `-` | Diminuir tamanho dos dígitos |
| `t` | Alternar os painéis entre automático, claro e escuro (a escolha fica gravada) |
| `f` | Descanso de tela: só o céu, o vale e o relógio, com uma visita atrás da outra (`v` pula para a próxima; as outras teclas voltam, e `q` sai) |
| `v` | Chamar a próxima visita do céu, começando pelo foguete |

## Configuração (`config.toml`)

Na primeira execução, o `eclock` gera automaticamente o arquivo em `~/.config/elzo-clock/config.toml` com permissões seguras (`0600` para o arquivo e `0700` para o diretório).

Exemplo:

```toml
[clock]
show_date = true
show_seconds = true
size = 2
color = "travessia"     # travessia, cyan, green, magenta, yellow, blue, white
language = "pt-BR" # pt-BR ou en
panels = "auto"         # auto (segue o céu), light ou dark

[sky]
city = "São Paulo, SP"  # opcional: sol e tempo reais
weather = true          # false: usa a rede só para achar a cidade
animations = true       # false: nuvens paradas, sem chuva nem estrelas piscando
visitors = true         # false: sem as visitas que cruzam o céu
birthdays = ["31/12 Nome"]   # bolo no dia; "31/12 Nome!" faz festa surpresa
rest_after = 0          # minutos sem teclas até o descanso de tela (0: só com f)

[security]
allow_shell_command = true
# widget_allowlist = ["eclock-esaa", "eclock-gcal", "eclock-topics"]
redact_widget_output = true
privacy_mode = false

[[widgets]]
title = "ESAA"
command_argv = ["eclock-esaa"]
refresh_secs = 1
timeout_secs = 20

[[widgets]]
title = "Agenda Google"
command_argv = ["eclock-gcal"]
refresh_secs = 300
timeout_secs = 25

[[widgets]]
title = "Conversas"
command_argv = ["eclock-topics"]
refresh_secs = 10
timeout_secs = 10
```

### Céu, sol, lua e tempo

Sem `[sky] city`, nada usa a rede: o sol nasce às 6h e se põe às 18h, a fase da lua vem da data e as nuvens são simuladas.

Com a cidade, o `eclock-sky` (Python 3) consulta o [Open-Meteo](https://open-meteo.com/):

- **Coordenadas**, uma única vez. O nascer e o pôr do sol são calculados no próprio relógio, sem internet.
- **Tempo atual**, a cada meia hora: nuvens, chuva e temperatura no cabeçalho.

Sem internet, o último tempo conhecido vale por 3 horas; depois voltam as nuvens simuladas, sem chuva. O serviço recebe o nome da cidade, coordenadas aproximadas e o seu IP. Os dados ficam em `~/.cache/elzo-clock`.

A cidade pode ser `"Cidade"`, `"Cidade, UF"` ou `"Cidade, UF, País"`. O fuso continua sendo o do computador. Com chuva, o cabeçalho é redesenhado dez vezes por segundo; use `animations = false` em conexões remotas lentas.

O serviço é gratuito para uso não comercial. Dados: Open-Meteo (CC BY 4.0) e GeoNames.

## Visitas

![Bruxa cai da vassoura no vale, reclama das costas e é levada por uma ambulância, em pixel art](docs/bruxa.gif)

*Uma das visitas, no descanso de tela: nem toda vassoura passa na vistoria.*

São 87 cenas. A cada 10 a 20 minutos, alguém cruza o céu em pixel art: pássaros (um sempre atrasado), avião com faixa, urubu que pousa na hora, vaca abduzida e depois devolvida, capivara, Saci, caramelo atrás da moto e outros. Alguns dependem do momento: vaga-lumes à noite, guarda-chuva na chuva, balões em junho, Papai Noel na noite de 24 de dezembro, coruja depois da meia-noite. Quatro são raríssimos.

- **Feriados**: nacionais, móveis (Carnaval, Páscoa e Corpus Christi, calculados sem internet) e os de São Paulo, além de Namorados, Mães, Pais, 1º de abril e Dia do Programador. Os fogos começam à meia-noite do Ano-Novo.
- **Véspera de Natal**: o trenó pousa perto da casa e o Papai Noel entala na chaminé. Só depois de ir embora ele lembra do presente.
- **Dezembro**: até o Natal, um coral se junta aos poucos para cantar a outra versão de "Jingle Bells", a do papel que acabou.
- **Calor**: a partir de 30 °C na sua cidade, um ovo cai do carro e frita no asfalto.
- **Cotidiano**: carro do ovo pela manhã, furadeira no sábado às 7h, churrasco no domingo, pão de queijo às 16h, deploy na sexta e outros. Toda quarta-feira, às 16h em ponto, a semana está praticamente encerrada.
- **Faixas**: vinte e uma frases que se revezam atrás de um aviãozinho, e um lembrete sobre o mundial do Palmeiras, que o porquinho contesta.
- **Histórias**: o Saci gira até ficar tonto e a Cuca o leva embora; a bruxa cai da vassoura e é resgatada de ambulância.
- **Chapolin**: aparece para citar um velho e conhecido ditado, e se enrola em 22 deles.
- **Memes**: quem olha as nuvens e vê um animal, os dinossauros que perderam a arca (a enchente é só no cabeçalho), o convite para o baile e o pedido à estrela cadente. Os dois últimos terminam com um meteoro e um único clarão.
- **Aniversários**: um bolo no dia de cada pessoa em `birthdays`. O nome é opcional, e com `!` no fim há também uma festa surpresa.
- **Tarefa concluída no ESAA**: quando o total de concluídas do painel aumenta, um Falcon 9 decola e o propulsor volta para pousar.
- **Tarefa aberta há mais de 4 horas**: a tartaruga pode aparecer.

As visitas passam atrás dos números e exigem um cabeçalho com pelo menos 80 colunas e 17 linhas. Durante uma visita, o relógio usa 10 ou 20 quadros por segundo e depois volta a 1. Homenagens de fã, sem vínculo com a SpaceX, o Palmeiras ou os titulares do Chapolin.

## Testes Automatizados

O projeto possui suíte completa de testes:
- **Testes em C**: `make test` (48 testes de dígitos, sanitização, configuração, linha de comando, layout, sol, lua, tempo, visitas, calendário e descanso de tela).
- **Testes em Python**: `python3 -m pytest scripts` (25 testes do estado do ESAA, dos tópicos de conversa e da consulta ao tempo).

## Licença

MIT — Livre para uso, adaptação e redistribuição.
