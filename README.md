# elzo-clock-c (`eclock`)

Dashboard de relógio no terminal com widgets assíncronos, escrito do zero em **C (C99 / POSIX.1-2008)** com zero dependências externas de pacotes, 100% compatível com a especificação e ecossistema do `elzo-clock`.

![Relógio Serra Lunar com montanhas em pixel art e painéis ESAA, Agenda Google e Conversas](docs/serra-lunar.svg)

*Serra Lunar em um terminal de 204 × 56 células, com dados de exemplo.*

## Funcionalidades

- **Relógio digital grande**: Dígitos em blocos sólidos `█` (fonte bricks, escalas 1 a 3).
- **Data opcional**: Formatada em português (`pt-BR` padrão) ou inglês (`en`).
- **Widgets assíncronos**: Execução em segundo plano (`pthread`) sem travar a interface da TUI.
- **Painel operacional ESAA**: Acompanhamento da máquina de estados, integridade (`verify`) e tarefas elegíveis, com largura proporcional dinâmica (2:1:1).
- **Compatibilidade total**: Usa o mesmo arquivo de configuração `~/.config/elzo-clock/config.toml` do ecossistema `elzo-clock`.
- O tema **Serra Lunar** combina uma paisagem noturna com horas em verde-menta e segundos em âmbar. Configurações antigas com `akita` continuam funcionando.
- **Segurança integrada**: Execução direta via `argv` sem shell por padrão, allowlist opcional, higienização de sequências ANSI/C0, mascaramento de segredos (tokens OAuth, PATs, JWTs, chaves PEM) e modo de privacidade.
- **Atalhos interativos**: `q` sair · `r` refresh · `s` segundos · `d` data · `+/-` tamanho.

## Compilação e Instalação

### Compilar binário de release

```bash
cd /home/elzobrito/desenvolvimento/elzo-clock-c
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
cp bin/eclock ~/.local/bin/
```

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

## Configuração (`config.toml`)

Na primeira execução, o `eclock` gera automaticamente o arquivo em `~/.config/elzo-clock/config.toml` com permissões seguras (`0600` para o arquivo e `0700` para o diretório).

Exemplo:

```toml
[clock]
show_date = true
show_seconds = true
size = 2
color = "serra-lunar"   # serra-lunar, cyan, green, magenta, yellow, blue, white
language = "pt-BR" # pt-BR ou en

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

## Testes Automatizados

O projeto possui suíte completa de testes:
- **Testes em C**: `make test` (12 testes unitários cobrindo fontes de dígitos, sanitização, permissões de arquivo, layout responsivo e parsing de argumentos de linha de comando).
- **Testes em Python**: `pytest scripts/` (9 testes cobrindo transições de estados ESAA e resolução de tópicos de conversa).

## Licença

MIT — Livre para uso, adaptação e redistribuição.
