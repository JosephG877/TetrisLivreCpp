# Tetris

Jogo de Tetris escrito em C++ para **Windows** e **Linux**, com dois backends de renderização:

| Arquivo | Plataforma | Dependências |
|---------|-----------|--------------|
| `tetris.cpp` | **Windows** (nativo) | Nenhuma — só Win32 API |
| `tetris_sdl.cpp` | **Linux + Windows** | SDL2, SDL2_mixer, SDL2_ttf |

---

## Funcionalidades

- **5 níveis de dificuldade** — Fica Frio → Aquecimento → Tostando → Fritando → TETRIS!
- **4 paletas de cores** — Clássico / Terra / Neon / Gelo
- **Animação** de eliminação de linha (flash colorido)
- **Sons** ao encaixar peça e eliminar linha (`.wav` configuráveis)
- **Pontuação salva** automaticamente por dificuldade
- **Rotação** horária e anti-horária (toggle na HUD)
- **Grade de fundo** ligável/desligável
- Controles no menu e na HUD clicáveis com o mouse

---

## Controles

| Tecla | Ação |
|-------|------|
| `←` `→` | Mover peça |
| `↑` | Girar (direção configurada na HUD) |
| `Z` | Girar na direção oposta |
| `Space` | Drop instantâneo |
| `P` | Pausar |
| `R` | Reiniciar |
| `Esc` | Voltar ao menu |
| `1`–`5` | Selecionar dificuldade no menu |

---

## Build — Windows (nativo, sem dependências)

Requer **MinGW** (`g++` no PATH):

```bat
build_mingw.bat
```

Ou manualmente:

```bat
g++ -O2 -std=c++17 -mwindows -o tetris.exe tetris.cpp -lgdi32 -luser32 -lkernel32 -lwinmm
```

---

## Build — Linux

### 1. Instalar dependências

**Ubuntu / Debian:**
```bash
sudo apt install build-essential libsdl2-dev libsdl2-mixer-dev libsdl2-ttf-dev
```

**Fedora:**
```bash
sudo dnf install gcc-c++ SDL2-devel SDL2_mixer-devel SDL2_ttf-devel
```

**Arch Linux:**
```bash
sudo pacman -S gcc sdl2 sdl2_mixer sdl2_ttf
```

### 2. Compilar e executar

```bash
make
./tetris
```

---

## Build — Windows com SDL2 (versão cross-platform)

Siga as instruções em `build_windows_sdl.bat`.

---

## Sons

Coloque os arquivos abaixo **na mesma pasta do executável**:

| Arquivo | Evento |
|---------|--------|
| `bloco_cai.wav` | Peça encosta no monte |
| `mata_linha.wav` | Linha(s) eliminadas |

O jogo continua funcionando normalmente se os arquivos não forem encontrados (áudio silenciado automaticamente).

---

## Pontuação salva

- **Windows**: `tetris_scores.txt` na mesma pasta do `.exe`
- **Linux**: `~/.tetris_scores.txt` na pasta home do usuário

---

## Licença

[MIT](LICENSE) — software livre, use, modifique e distribua à vontade.
