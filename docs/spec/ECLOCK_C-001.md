# Especificação Técnica: elzo-clock-c (`eclock`)

## 1. Objetivo

Reimplementação completa em linguagem C (padrão C99 / POSIX.1-2008) do dashboard de relógio de terminal **elzo-clock** (`eclock`), mantendo 100% de paridade funcional, estética, operacional e de segurança com a versão original em Rust.

## 2. Requisitos Funcionais

1. **Relógio Digital**:
   - Dígitos em formato "bricks" usando o glifo UTF-8 de bloco sólido `█` (`U+2588`).
   - Escalas de 1 a 3 (altura de 5 a 15 linhas de dígitos).
   - Alternância de segundos (`s`) e data (`d`).
   - Ajuste dinâmico de tamanho com `+` / `-`.
   - Data formatada em português (`pt-BR`) como padrão ou inglês (`en`), com dias da semana e meses em extenso.

2. **Widgets Assíncronos**:
   - Execução concorrente de até 3 widgets simultâneos via threads (`pthread`).
   - Comunicação não-bloqueante por pipes unidirecionais.
   - Timeout individual configurável por widget (padrão: 15s).
   - Refresh periódico individual ou forçado pelo usuário via tecla `r`.
   - Proporção adaptativa de colunas: quando 3 widgets estão ativos e um deles for `ESAA` (case-insensitive), o widget ESAA recebe 50% da largura útil (`2/4`) e os outros dois recebem `1/4` cada.

3. **Colorização e Temas**:
   - Tema padrão `akita` (estilo tclock): dígitos sage (`#A8B89A`), títulos laranja/âmbar (`#E89C4A`), acentos violeta/azul (`#8296E6` / `#B48CDC`), verde para status ok (`#8EC896`) e vermelho (`#EB5050`) para destaque da data de hoje em widgets de calendário.
   - Suporte a temas simples (`cyan`, `green`, `yellow`, `magenta`, `blue`, `white`).
   - Saída truecolor RGB 24-bit direta via sequências de escape ANSI.

4. **Configuração e Compatibilidade**:
   - Leitura de `~/.config/elzo-clock/config.toml` (compartilhada e 100% compatível com a versão Rust).
   - Geração automática com permissões restritas (`0600` para arquivo, `0700` para diretório).
   - CLI flags: `--path <workspace-esaa>` (sobrescreve o caminho do widget ESAA em memória para a execução atual) e `-h` / `--help`.

5. **Segurança e Higienização**:
   - Execução direta com `argv` sem shell (`allow_shell_command = false` por padrão ou controle rigoroso).
   - Allowlist de binários autorizados quando configurada (`widget_allowlist`).
   - Higienização e remoção de sequências ANSI e caracteres de controle C0 perigosos.
   - Redaction de segredos: tokens OAuth Google (`ya29`), tokens GitHub (`ghp_`, `github_pat_`), chaves de API, senhas, Bearer tokens, JWTs e blocos de chave privada PEM.
   - `privacy_mode`: ocultamento dos títulos de eventos de agenda (`HH:MM •••`).

6. **Terminal & Sinais**:
   - Modo raw e alternate screen do terminal restaurados de forma infalível via tratadores de sinais (`SIGINT`, `SIGTERM`, `SIGWINCH`) e `atexit`.
