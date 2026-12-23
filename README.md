# Bíblia ACF para DOS

## English

### Downloads

| System | Version | File |
| --- | --- | --- |
| MS-DOS, FreeDOS | Bíblia DOS 2.0 | [BibliaDOS-2.0.zip](https://github.com/eliel9012/BibliaDOS/releases/download/dos-v2.0/BibliaDOS-2.0.zip) |
| Windows 95, 98, ME | Bíblia 98 2.0.1 | [Biblia98-2.0.1.zip](https://github.com/eliel9012/BibliaDOS/releases/download/v2.0.1/Biblia98-2.0.1.zip) |
| Windows NT 4.0 PowerPC | Bíblia 98 2.0.1 | [Biblia98-2.0.1-NT4-PowerPC.zip](https://github.com/eliel9012/BibliaDOS/releases/download/v2.0.1/Biblia98-2.0.1-NT4-PowerPC.zip) |

ACF Bible reader for MS-DOS and FreeDOS, written in Turbo Pascal 5.5. Version 2.0.

| Color | Black and white |
| --- | --- |
| ![Start screen](screenshots/dos-inicio.png) | ![Start screen, black and white](screenshots/dos-pb-inicio.png) |
| ![Psalm 23](screenshots/dos-leitura.png) | ![Psalm 23, black and white](screenshots/dos-pb-leitura.png) |
| ![Search results](screenshots/dos-resultados.png) | ![Search results, black and white](screenshots/dos-pb-resultados.png) |

MDA and Hercules cards are detected automatically. On a color card with a black and white monitor, run `BIBLIA /M`, as in the pictures on the right.

### Features

- text-mode reader, 80x25, with menus, status bar and help (`F1`)
- search by one or more words, ignoring case and accents, with word suggestions while typing
- up to 100 bookmarks, and the program reopens at the last verse read
- jump to any reference: `jo 3 16`, `1co 13:4`, `genesis 1`
- correct Portuguese accents on EGA and VGA without `CHCP` or `KEYB`; on CGA, MDA and Hercules, letters missing from the card are shown without the accent
- runs from any folder and from read-only disks (there, bookmarks last until you quit)
- clear messages when a data file is missing, truncated or does not match the others

| Color | Black and white |
| --- | --- |
| ![Books](screenshots/dos-livros.png) | ![Books, black and white](screenshots/dos-pb-livros.png) |
| ![Chapters](screenshots/dos-capitulos.png) | ![Chapters, black and white](screenshots/dos-pb-capitulos.png) |
| ![Search](screenshots/dos-buscar.png) | ![Search, black and white](screenshots/dos-pb-buscar.png) |
| ![Bookmarks](screenshots/dos-marcadores.png) | ![Bookmarks, black and white](screenshots/dos-pb-marcadores.png) |
| ![Help](screenshots/dos-ajuda.png) | ![Help, black and white](screenshots/dos-pb-ajuda.png) |

### Requirements

The executable uses only 8086 instructions and text mode: CGA, MDA, Hercules, EGA or VGA. The files need about 5 MB on disk. Tested in QEMU (486, VGA, FreeDOS 1.4) and DOSBox-X (8086 with CGA, EGA, MDA and Hercules); not yet tested on real hardware.

### Main Files

- `BIBLIA.PAS`: source, in code page 850 (`.gitattributes` converts it, so GitHub shows it correctly)
- `BIBLIA.EXE`: compiled DOS executable
- `ACF.DAT`, `ACF.IDX`, `ACF.MET`: text and positions, shared with Bíblia 98
- `ACF.BUS`: word index for the search; without it, everything else still works
- `BIBLIA.CFG`: bookmarks and last position, created by the program
- `make_dos_data.py`: generates the `ACF.*` files
- `START.BAT`: launcher
- `TP55/`: Turbo Pascal 5.5

### Run

```dos
BIBLIA
BIBLIA jo 3 16
```

Options: `/437` similar letters instead of the program's own accents, `/850` the screen already uses code page 850, `/M` no colors, `/T` checks every file and exits, `/?` help.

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
- `ACF.BUS`

`acf_clean.json` is not included in this repository. It must be a UTF-8 JSON list of books, each with `name`, `abbrev` and `chapters` (a list of chapters, each a list of verse strings). The script warns about characters that have no CP850 equivalent (they become `?` in DOS).

### Main Keys

- anywhere: `F1` help, `F2` books, `F3` search, `F4` bookmarks, `Esc` back, `Alt-X` quit (asks first)
- reading: `Up/Down` verse, `Left/Right` chapter, `PgUp/PgDn` page, `Home/End`, `M` or `F5` bookmark, `G` or `F6` go to
- books: arrows and `Enter`, or type a reference; `job` = Jó, `jo` = João
- search: the last word may be incomplete; use `*` for the others (`bem* paz`)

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

### Downloads

| Sistema | Versão | Arquivo |
| --- | --- | --- |
| MS-DOS, FreeDOS | Bíblia DOS 2.0 | [BibliaDOS-2.0.zip](https://github.com/eliel9012/BibliaDOS/releases/download/dos-v2.0/BibliaDOS-2.0.zip) |
| Windows 95, 98, ME | Bíblia 98 2.0.1 | [Biblia98-2.0.1.zip](https://github.com/eliel9012/BibliaDOS/releases/download/v2.0.1/Biblia98-2.0.1.zip) |
| Windows NT 4.0 PowerPC | Bíblia 98 2.0.1 | [Biblia98-2.0.1-NT4-PowerPC.zip](https://github.com/eliel9012/BibliaDOS/releases/download/v2.0.1/Biblia98-2.0.1-NT4-PowerPC.zip) |

Leitor da Bíblia ACF para MS-DOS e FreeDOS, feito em Turbo Pascal 5.5. Versão 2.0.

| Em cores | Em preto e branco |
| --- | --- |
| ![Tela inicial](screenshots/dos-inicio.png) | ![Tela inicial, em preto e branco](screenshots/dos-pb-inicio.png) |
| ![Salmo 23](screenshots/dos-leitura.png) | ![Salmo 23, em preto e branco](screenshots/dos-pb-leitura.png) |
| ![Resultados da busca](screenshots/dos-resultados.png) | ![Resultados da busca, em preto e branco](screenshots/dos-pb-resultados.png) |

MDA e Hercules são reconhecidas sozinhas. Numa placa colorida com monitor preto e branco, use `BIBLIA /M`; foi assim que os prints da direita foram feitos.

### Funcionalidades

- leitor em modo texto, 80x25, com menus, barra de teclas e ajuda (`F1`)
- busca por uma ou mais palavras, sem diferenciar maiúsculas nem acentos, com sugestões enquanto se digita
- até 100 marcadores, e o programa reabre no último versículo lido
- vai direto a uma referência: `jo 3 16`, `1co 13:4`, `genesis 1`
- acentos certos em EGA e VGA sem `CHCP` nem `KEYB`; em CGA, MDA e Hercules, as letras que a placa não tem aparecem sem acento
- roda de qualquer pasta e de disco só de leitura (nele, os marcadores valem até sair)
- mensagens claras quando um arquivo falta, está cortado ou não combina com os outros

| Em cores | Em preto e branco |
| --- | --- |
| ![Livros](screenshots/dos-livros.png) | ![Livros, em preto e branco](screenshots/dos-pb-livros.png) |
| ![Capítulos](screenshots/dos-capitulos.png) | ![Capítulos, em preto e branco](screenshots/dos-pb-capitulos.png) |
| ![Busca](screenshots/dos-buscar.png) | ![Busca, em preto e branco](screenshots/dos-pb-buscar.png) |
| ![Marcadores](screenshots/dos-marcadores.png) | ![Marcadores, em preto e branco](screenshots/dos-pb-marcadores.png) |
| ![Ajuda](screenshots/dos-ajuda.png) | ![Ajuda, em preto e branco](screenshots/dos-pb-ajuda.png) |

### Requisitos

O executável usa só instruções do 8086 e modo texto: CGA, MDA, Hercules, EGA ou VGA. Os arquivos ocupam cerca de 5 MB. Testado no QEMU (486, VGA, FreeDOS 1.4) e no DOSBox-X (8086 com CGA, EGA, MDA e Hercules); ainda não testado em máquina real.

### Arquivos Principais

- `BIBLIA.PAS`: fonte, na página de código 850 (o `.gitattributes` converte, e o GitHub mostra certo)
- `BIBLIA.EXE`: executável DOS compilado
- `ACF.DAT`, `ACF.IDX`, `ACF.MET`: texto e posições, os mesmos da Bíblia 98
- `ACF.BUS`: índice de palavras da busca; sem ele, o resto funciona
- `BIBLIA.CFG`: marcadores e última posição, criado pelo programa
- `make_dos_data.py`: gera os arquivos `ACF.*`
- `START.BAT`: inicialização
- `TP55/`: Turbo Pascal 5.5

### Rodar

```dos
BIBLIA
BIBLIA jo 3 16
```

Opções: `/437` letras parecidas em vez dos acentos do programa, `/850` a tela já usa a página 850, `/M` sem cores, `/T` confere todos os arquivos e sai, `/?` ajuda.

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
- `ACF.BUS`

O `acf_clean.json` não está neste repositório. Ele deve ser uma lista JSON (UTF-8) de livros, cada um com `name`, `abbrev` e `chapters` (lista de capítulos, cada um uma lista de versos). O script avisa sobre caracteres sem equivalente em CP850 (que virariam `?` no DOS).

### Teclas Principais

- em qualquer tela: `F1` ajuda, `F2` livros, `F3` busca, `F4` marcadores, `Esc` volta, `Alt-X` sai (pergunta antes)
- leitura: `Cima/Baixo` versículo, `Esquerda/Direita` capítulo, `PgUp/PgDn` página, `Home/End`, `M` ou `F5` marca, `G` ou `F6` vai para
- livros: setas e `Enter`, ou digite uma referência; `job` = Jó, `jo` = João
- busca: a última palavra pode ficar pela metade; nas outras, use `*` (`bem* paz`)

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
