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

### Windows 98 version (WIN98/)

`WIN98/BIBLIA98.EXE` is a native Windows 95/98/ME reader built from the same `ACF.*` files. It's about 56 KB, written in C89 against plain Win32, and builds with Open Watcom.

![Bíblia 98 - Psalm 23](screenshots/win98-salmo23.png)

- Book and chapter lists, with the text in Times New Roman on a paper-colored page and the interface in MS Sans Serif
- **Go to** a reference with Ctrl+G: `jo 3:16`, `sl 23`, `1co 13:4`, `romanos 8:28`
- **Search** the whole Bible with Ctrl+F, ignoring case and accents. `amor` matches the whole word; `amor*` also finds amores, amorosa... Click a result to open the chapter, and press Esc to go back to the results.
- Click a verse to select it. Double-click or Ctrl+C copies it with its reference, and the menu can copy the whole chapter.
- Ctrl+plus and Ctrl+minus change the text size. The last chapter, text size and window size are saved in `BIBLIA98.INI`.

| Search | About |
|---|---|
| ![Search](screenshots/win98-busca.png) | ![About](screenshots/win98-sobre.png) |

**Run:** put `BIBLIA98.EXE` in the same folder as `ACF.MET`, `ACF.IDX` and `ACF.DAT`. Run straight from the repository, it also looks in `..\`. The text is converted from CP850 to Windows-1252 when the files load, so the data files are the same ones the DOS version uses.

**Build:** `BUILDOW.BAT` (Open Watcom on Windows 98), `BUILD.BAT` (Dev-C++ / GCC), or `WATCOM=/path/to/open-watcom-v2 WIN98/build.sh` on Linux. `BIBLIA98.C` is saved in Windows-1252 so that it opens correctly in Notepad on 98. `mkicon.py` and `mktab.py` generate the icon and `TABELAS.H`.

The screenshots come from Wine.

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

### Versão Windows 98 (WIN98/)

O `WIN98/BIBLIA98.EXE` é um leitor nativo para Windows 95/98/ME que usa os mesmos arquivos `ACF.*`. Tem uns 56 KB, é escrito em C89 com Win32 puro e compila no Open Watcom.

![Bíblia 98 - João 3](screenshots/win98-joao3.png)

- Listas de livros e capítulos, com o texto em Times New Roman numa página cor de papel e a interface em MS Sans Serif
- **Ir para** uma referência com Ctrl+G: `jo 3:16`, `sl 23`, `1co 13:4`, `romanos 8:28`
- **Buscar** na Bíblia toda com Ctrl+F, sem diferenciar maiúsculas nem acentos. `amor` acha a palavra inteira; `amor*` acha também amores, amorosa... Clique num resultado para abrir o capítulo e use Esc para voltar à busca.
- Clique num versículo para marcá-lo. Duplo clique ou Ctrl+C copia o texto com a referência, e pelo menu dá para copiar o capítulo inteiro.
- Ctrl+mais e Ctrl+menos mudam o tamanho da letra. O último capítulo, o tamanho da letra e o tamanho da janela ficam guardados no `BIBLIA98.INI`.

**Rodar:** ponha o `BIBLIA98.EXE` na mesma pasta do `ACF.MET`, `ACF.IDX` e `ACF.DAT`. Rodando direto do repositório, ele também procura em `..\`. O texto é convertido de CP850 para Windows-1252 quando os arquivos carregam, então os arquivos de dados são os mesmos da versão DOS.

**Compilar:** `BUILDOW.BAT` (Open Watcom no Windows 98), `BUILD.BAT` (Dev-C++ / GCC) ou `WATCOM=/caminho/open-watcom-v2 WIN98/build.sh` no Linux. O `BIBLIA98.C` está em Windows-1252 para abrir certo no Bloco de Notas do 98. O `mkicon.py` e o `mktab.py` geram o ícone e o `TABELAS.H`.

As imagens foram feitas no Wine.

## Licença / License

O texto bíblico é a Almeida Corrigida Fiel (ACF), © Sociedade Bíblica Trinitariana do Brasil. Verifique os termos de uso da SBTB antes de redistribuir os arquivos `ACF.*`.

The Bible text is the Almeida Corrigida Fiel (ACF), © Sociedade Bíblica Trinitariana do Brasil. Check SBTB's terms of use before redistributing the `ACF.*` files.
