# Bíblia ACF para DOS

## English

ACF Bible reader for DOS, written in Turbo Pascal and designed for text-mode environments such as DOSBox-X and FreeDOS.

![Books screen](screenshots/tela-livros.png)

### Features

- text-mode Bible reader for DOS
- binary content files optimized for old environments
- direct navigation by book, chapter, and verse
- support for CP850 Portuguese text

### Main Files

- `BIBLIA.PAS`: main Turbo Pascal source
- `BIBLIA.EXE`: compiled DOS executable
- `make_dos_data.py`: generates `ACF.DAT`, `ACF.IDX`, and `ACF.MET`
- `ACF.DAT`, `ACF.IDX`, `ACF.MET`: Bible data files
- `START.BAT`: codepage/keyboard setup and launcher
- `TP55/`: Turbo Pascal 5.5

### Run in DOSBox-X

Inside DOS:

```dos
START.BAT
```

Quick file-read test:

```dos
BIBLIA.EXE /T
```

### Build the EXE

Inside DOSBox-X:

```dos
TPC.EXE /B BIBLIA.PAS
```

From the host:

```bash
dosbox-x -fastlaunch -exit \
  -c "mount c /path/to/BibliaDOS" \
  -c "c:" \
  -c "cd \\" \
  -c "TP55\\TPC.EXE /B BIBLIA.PAS"
```

### Generate Bible Data

```bash
python3 make_dos_data.py --json /path/to/acf_clean.json
```

Expected output:

- `ACF.DAT`
- `ACF.IDX`
- `ACF.MET`

`acf_clean.json` is not included in this repository. It must be a UTF-8 JSON list of books, each with `name`, `abbrev` and `chapters` (a list of chapters, each a list of verse strings). The script warns about characters that have no CP850 equivalent (they become `?` in DOS).

### Main Keys

- `Enter`: select
- `ESC` or `b`: go back (on the books view it asks before quitting)
- `q`: quit
- `F1`: help
- arrow keys, `PgUp`, `PgDn`: navigate
- books view: `Left/Right` switches OT/NT columns
- books view: type `ap 22 1` and press `Enter` to jump directly; abbreviations (`gn`, `hb`, `1co`...) or the start of the book name work, with or without accents (`genesis 1 1`, `exodo 3 14`); `job` = Jó (`jo` = João)
- reading view: `Left/Right` changes chapter
- reading view: `g` jumps to verse

### Encoding

The data uses `CP850` for Portuguese text. If accents look wrong, switch to codepage 850.

`START.BAT` already applies:

- `CHCP 850`
- `KEYB BR 850`

### Windows version: Bíblia 98 (WIN98/)

`WIN98/BIBLIA98.EXE` is a native reader for Windows 95, 98 and ME, built from the same `ACF.*` files. It's about 65 KB of C89 against plain Win32 and the Windows common controls. `WIN98/NTPPC/BIBLIA98.EXE` is the same program for Windows NT 4.0 on **PowerPC**.

![Bíblia 98 - Psalm 23](screenshots/win98-salmo23.png)

![Bíblia 98 - 1 Peter 2:5, with the corrected text](screenshots/win98-1pedro2.png)

Version 2.0.1 corrects typing errors in more than 160 verses of the ACF text (wrong letters, stray digits, missing spaces). The DOS version uses the same files.

| Search | Bookmarks |
|---|---|
| ![Search](screenshots/win98-busca.png) | ![Bookmarks](screenshots/win98-marcadores.png) |

| Windows NT 4.0 PowerPC | About |
|---|---|
| ![Windows NT 4.0 PowerPC](screenshots/win98-nt4-powerpc.png) | ![About](screenshots/win98-sobre.png) |

- **Books**: book and chapter lists, and a **go to** box (Ctrl+G) that understands `jo 3:16`, `sl 23`, `1co 13:4-7` and `romanos 8:28`.
- **Search** (Ctrl+F): ignores case and accents. Several words must all be in the verse, `"no princípio"` finds the exact phrase, and `amor*` also finds amores and amorosa. Search the whole Bible, one Testament or the open book. The results stay beside the text, the words found are highlighted, and F3 goes to the next result.
- **Bookmarks** (Ctrl+D): a red ribbon marks the verse in the margin, and the Marcadores tab lists them.
- **Copy** (Ctrl+C or double-click): copies the selected verses with their reference. Shift+click selects several; the menu copies the whole chapter.
- **Back and forward** through the chapters you visited, adjustable text size (Ctrl+plus and Ctrl+minus) and a movable divider.
- The last verse, bookmarks, text size and window position are saved in `BIBLIA98.INI`. It fits a 640x480 screen with 256 colors.

**Run:** put `BIBLIA98.EXE` in the same folder as `ACF.MET`, `ACF.IDX` and `ACF.DAT`. The x86 version also looks in `..\`, so it runs straight from the repository. The text is converted from CP850 to Windows-1252 when the files load, so the data files are the same ones the DOS version uses.

**Build:** `BUILDOW.BAT` (Open Watcom on Windows 98), `BUILD.BAT` (Dev-C++ / GCC), or `WATCOM=/path/to/open-watcom-v2 WIN98/build.sh` on Linux or macOS. The PowerPC version uses `WIN98/NTPPC/build.sh`, which needs Docker (devkitPPC's GCC), Python 3 and Open Watcom's Windows headers. `BIBLIA98.C` is saved in Windows-1252 so that it opens correctly in Notepad on 98. `mkart.py` draws the icon and the toolbar pictures, and `mktab.py` generates `TABELAS.H`.

**Tested** in emulators: Windows 95 OSR 2.1 (800x600, and 640x480 with 256 colors) and Windows NT 4.0 PowerPC. Version 2.0 has not been tried yet on Windows 98/ME, on NT for Intel or on real hardware, and the two `.BAT` builds were not run.

## Português

Leitor da Bíblia ACF para DOS, feito em Turbo Pascal e pensado para ambientes texto como DOSBox-X e FreeDOS.

![Tela de livros](screenshots/tela-livros.png)

### Funcionalidades

- leitor bíblico em modo texto para DOS
- arquivos binários de conteúdo otimizados para ambientes antigos
- navegação direta por livro, capítulo e verso
- suporte a texto em português com CP850

### Arquivos Principais

- `BIBLIA.PAS`: fonte principal em Turbo Pascal
- `BIBLIA.EXE`: executável DOS compilado
- `make_dos_data.py`: gera `ACF.DAT`, `ACF.IDX` e `ACF.MET`
- `ACF.DAT`, `ACF.IDX`, `ACF.MET`: arquivos de dados da Bíblia
- `START.BAT`: configuração de codepage/teclado e inicialização
- `TP55/`: Turbo Pascal 5.5

### Rodar no DOSBox-X

Dentro do DOS:

```dos
START.BAT
```

Teste rápido de leitura:

```dos
BIBLIA.EXE /T
```

### Compilar o EXE

Dentro do DOSBox-X:

```dos
TPC.EXE /B BIBLIA.PAS
```

No host:

```bash
dosbox-x -fastlaunch -exit \
  -c "mount c /caminho/para/BibliaDOS" \
  -c "c:" \
  -c "cd \\" \
  -c "TP55\\TPC.EXE /B BIBLIA.PAS"
```

### Gerar os Dados Bíblicos

```bash
python3 make_dos_data.py --json /caminho/para/acf_clean.json
```

Saída esperada:

- `ACF.DAT`
- `ACF.IDX`
- `ACF.MET`

O `acf_clean.json` não está neste repositório. Ele deve ser uma lista JSON (UTF-8) de livros, cada um com `name`, `abbrev` e `chapters` (lista de capítulos, cada um uma lista de versos). O script avisa sobre caracteres sem equivalente em CP850 (que virariam `?` no DOS).

### Teclas Principais

- `Enter`: selecionar
- `ESC` ou `b`: voltar (na tela de livros, pergunta antes de sair)
- `q`: sair
- `F1`: ajuda
- setas, `PgUp`, `PgDn`: navegar
- tela de livros: `Left/Right` alterna entre colunas VT/NT
- tela de livros: digite `ap 22 1` e pressione `Enter` para ir direto; vale abreviação (`gn`, `hb`, `1co`...) ou o começo do nome, com ou sem acento (`genesis 1 1`, `exodo 3 14`); `job` = Jó (`jo` = João)
- tela de leitura: `Left/Right` muda de capítulo
- tela de leitura: `g` vai para o verso

### Codificação

Os dados usam `CP850` para texto em português. Se os acentos aparecerem errados, mude para a codepage 850.

O `START.BAT` já aplica:

- `CHCP 850`
- `KEYB BR 850`

### Versão Windows: Bíblia 98 (WIN98/)

O `WIN98/BIBLIA98.EXE` é um leitor nativo para Windows 95, 98 e ME que usa os mesmos arquivos `ACF.*`. São uns 65 KB em C89, só com Win32 e os controles comuns do Windows. O `WIN98/NTPPC/BIBLIA98.EXE` é o mesmo programa para Windows NT 4.0 em **PowerPC**.

![Bíblia 98 - Salmo 23](screenshots/win98-salmo23.png)

![Bíblia 98 - 1 Pedro 2:5, com o texto corrigido](screenshots/win98-1pedro2.png)

A versão 2.0.1 corrige erros de digitação em mais de 160 versículos do texto da ACF (letras trocadas, algarismos soltos, espaços que faltavam). A versão DOS usa os mesmos arquivos.

| Busca | Marcadores |
|---|---|
| ![Busca](screenshots/win98-busca.png) | ![Marcadores](screenshots/win98-marcadores.png) |

| Windows NT 4.0 PowerPC | Sobre |
|---|---|
| ![Windows NT 4.0 PowerPC](screenshots/win98-nt4-powerpc.png) | ![Sobre](screenshots/win98-sobre.png) |

- **Livros**: listas de livros e capítulos, e um campo **ir para** (Ctrl+G) que entende `jo 3:16`, `sl 23`, `1co 13:4-7` e `romanos 8:28`.
- **Busca** (Ctrl+F): não diferencia maiúsculas nem acentos. Com várias palavras, todas têm de estar no versículo; `"no princípio"` acha a frase exata; `amor*` acha também amores e amorosa. Dá para buscar na Bíblia toda, num Testamento ou no livro aberto. Os resultados ficam ao lado do texto, as palavras achadas ficam destacadas e o F3 vai para o próximo.
- **Marcadores** (Ctrl+D): uma fita vermelha marca o versículo na margem, e a aba Marcadores mostra a lista.
- **Copiar** (Ctrl+C ou duplo clique): copia os versículos selecionados com a referência. Shift+clique seleciona vários; o menu copia o capítulo inteiro.
- **Voltar e avançar** pelos capítulos visitados, tamanho da letra ajustável (Ctrl+mais e Ctrl+menos) e divisória móvel.
- O último versículo, os marcadores, o tamanho da letra e a posição da janela ficam no `BIBLIA98.INI`. Cabe numa tela de 640x480 com 256 cores.

**Rodar:** ponha o `BIBLIA98.EXE` na mesma pasta do `ACF.MET`, `ACF.IDX` e `ACF.DAT`. A versão x86 também procura em `..\`, então roda direto do repositório. O texto é convertido de CP850 para Windows-1252 quando os arquivos carregam, então os arquivos de dados são os mesmos da versão DOS.

**Compilar:** `BUILDOW.BAT` (Open Watcom no Windows 98), `BUILD.BAT` (Dev-C++ / GCC) ou `WATCOM=/caminho/open-watcom-v2 WIN98/build.sh` no Linux ou no macOS. A versão PowerPC usa o `WIN98/NTPPC/build.sh`, que precisa de Docker (o GCC do devkitPPC), Python 3 e os cabeçalhos do Windows que vêm no Open Watcom. O `BIBLIA98.C` está em Windows-1252 para abrir certo no Bloco de Notas do 98. O `mkart.py` desenha o ícone e as figuras da barra de ferramentas, e o `mktab.py` gera o `TABELAS.H`.

**Testado** em emuladores: Windows 95 OSR 2.1 (800x600, e 640x480 com 256 cores) e Windows NT 4.0 PowerPC. A versão 2.0 ainda não rodou no Windows 98/ME, no NT para Intel nem em máquina de verdade, e as duas compilações por `.BAT` não foram executadas.

## Licença / License

O texto bíblico é a Almeida Corrigida Fiel (ACF), © Sociedade Bíblica Trinitariana do Brasil. Verifique os termos de uso da SBTB antes de redistribuir os arquivos `ACF.*`.

The Bible text is the Almeida Corrigida Fiel (ACF), © Sociedade Bíblica Trinitariana do Brasil. Check SBTB's terms of use before redistributing the `ACF.*` files.
