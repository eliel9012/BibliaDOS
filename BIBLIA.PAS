program Biblia;

{ Leitor da Biblia ACF para MS-DOS. Turbo Pascal 5.5, processador 8086, tela de texto 80x25.

  Este arquivo usa a pagina de codigo 850 e fim de linha CR LF (o .gitattributes cuida disso).

  Arquivos, procurados na pasta do programa:
    ACF.MET, ACF.IDX, ACF.DAT   nomes, posicoes e texto (make_dos_data.py)
    ACF.BUS                     indice de palavras; sem ele, so a busca fica desligada
    BIBLIA.CFG                  marcadores e ultima posicao de leitura (criado pelo programa) }

{$I-,R-,S+,V-,B-}
{$M 16384, 0, 655360}

uses
  Dos;

const
  VERSION    = '2.0';
  MAX_BOOKS  = 66;
  MAX_CHAPS  = 1300;
  MAX_VERSES = 180;               { versiculos num capitulo }
  MAX_LINES  = 500;               { linhas de um capitulo na tela }
  TEXT_SIZE  = 16384;             { texto de um capitulo }
  BITS_SIZE  = 4000;              { um bit por versiculo da Biblia }
  MAX_MARKS  = 100;

  { teclas: letra ou 256 + codigo de varredura }
  K_ESC = 27;  K_ENTER = 13;  K_BACK = 8;
  K_F1 = 315;  K_F2 = 316;  K_F3 = 317;  K_F4 = 318;  K_F5 = 319;  K_F6 = 320;  K_F10 = 324;
  K_HOME = 327;  K_UP = 328;  K_PGUP = 329;  K_LEFT = 331;  K_RIGHT = 333;
  K_END = 335;  K_DOWN = 336;  K_PGDN = 337;  K_DEL = 339;  K_ALTX = 301;

  { molduras }
  SGL: String[6] = '┌─┐│└┘';
  DBL: String[6] = '╔═╗║╚╝';

type
  TState  = (stHome, stBooks, stRead, stSearch, stResults, stMarks, stQuit);
  Str8    = String[8];
  Str24   = String[24];
  TCells  = array[0..1999] of Word;
  TText   = array[0..TEXT_SIZE - 1] of Char;
  TBits   = array[0..BITS_SIZE - 1] of Byte;
  TBlock  = array[0..511] of Byte;
  PCells  = ^TCells;
  PText   = ^TText;
  PBits   = ^TBits;

var
  { tela }
  VidSeg: Word;
  Scr: TCells;
  Shown: TCells;                  { o que ja esta na placa }
  Snow: Boolean;                  { CGA }
  Under: PCells;                  { o que estava embaixo da janela de mensagem }
  Mono, Ega: Boolean;
  Plain: Boolean;                 { sem letras da pagina 850: usa a mais parecida }
  SwPlain, Sw850, SwMono, SwTest, SwHelp: Boolean;
  VideoOn: Boolean;
  OldMode: Byte;
  OldExit: Pointer;
  aText, aNum, aFrame, aTitle, aSel, aSelNum, aHit, aSelHit, aMark,
  aBar, aBarKey, aBox, aBoxTitle, aBoxSel, aInput, aDim, aShadow: Byte;

  { dados }
  Dir: String[80];
  TotalBooks: Byte;
  TotalChaps: Word;
  TotalVerses: LongInt;
  BookName: array[1..MAX_BOOKS] of Str24;
  BookAbbr: array[1..MAX_BOOKS] of Str8;
  BookChaps: array[1..MAX_BOOKS] of Byte;
  BookBase: array[1..MAX_BOOKS] of Word;          { primeiro capitulo do livro, a partir de 1 }
  ChapCount: array[1..MAX_CHAPS] of Byte;
  ChapStart: array[1..MAX_CHAPS + 1] of Word;     { primeiro versiculo, a partir de 0 }
  FIdx, FDat, FBus: File;
  HasSearch: Boolean;
  BusBlocks: Word;

  { capitulo aberto }
  Txt: PText;
  VPos, VLen: array[1..MAX_VERSES] of Word;
  LineOfs: array[1..MAX_LINES] of Word;
  LineLen, LineVerse: array[1..MAX_LINES] of Byte;
  Lines: Integer;

  { posicao e telas }
  State, ReadBack: TState;
  Book: Byte;
  Chap, Verse, Top: Integer;
  HomeSel: Integer;

  { busca }
  Query: String[50];
  Words: array[1..8] of Str24;
  WordPrefix: array[1..8] of Boolean;
  NWords: Integer;
  Hits, Work: PBits;
  HitCount, HitSel, HitTop: LongInt;

  { BIBLIA.CFG }
  LastPos: LongInt;               { versiculo da Biblia, ou -1 }
  NMarks: Integer;
  Marks: array[1..MAX_MARKS] of LongInt;
  MarkSel, MarkTop: LongInt;
  SaveWarned: Boolean;

{ ---- textos ---- }

function Num(L: LongInt): Str24;
var
  s: Str24;
begin
  Str(L, s);
  Num := s;
end;

function Pad(S: String; N: Integer): String;
begin
  while Length(S) < N do S := S + ' ';
  Pad := Copy(S, 1, N);
end;

{ maiuscula sem acento (pagina 850) }
function FoldCh(C: Char): Char;
begin
  case C of
    'a'..'z': FoldCh := UpCase(C);
    'á', 'à', 'â', 'ã', 'ä', 'Á', 'À', 'Â', 'Ã', 'Ä': FoldCh := 'A';
    'é', 'è', 'ê', 'ë', 'É', 'È', 'Ê', 'Ë': FoldCh := 'E';
    'í', 'ì', 'î', 'ï', 'Í', 'Ì', 'Î', 'Ï': FoldCh := 'I';
    'ó', 'ò', 'ô', 'õ', 'ö', 'Ó', 'Ò', 'Ô', 'Õ', 'Ö': FoldCh := 'O';
    'ú', 'ù', 'û', 'ü', 'Ú', 'Ù', 'Û', 'Ü': FoldCh := 'U';
    'ç', 'Ç': FoldCh := 'C';
    'ñ', 'Ñ': FoldCh := 'N';
  else
    FoldCh := C;
  end;
end;

{ tira o acento so das maiusculas acentuadas }
function FoldUp(C: Char): Char;
begin
  if C < #128 then FoldUp := C else FoldUp := FoldCh(C);
end;

function Fold(S: String): String;
var
  i: Integer;
begin
  for i := 1 to Length(S) do S[i] := FoldCh(S[i]);
  Fold := S;
end;

function Min(A, B: LongInt): LongInt;
begin
  if A < B then Min := A else Min := B;
end;

{ ---- tela ---- }

{ letra parecida para telas que so tem a pagina 437 }
function PlainCh(C: Char): Char;
begin
  case C of
    'ã': PlainCh := 'a';  'õ': PlainCh := 'o';
    'Á', 'À', 'Â', 'Ã': PlainCh := 'A';
    'È', 'Ê', 'Ë': PlainCh := 'E';
    'Í', 'Ì', 'Î', 'Ï': PlainCh := 'I';
    'Ó', 'Ò', 'Ô', 'Õ': PlainCh := 'O';
    'Ú', 'Ù', 'Û': PlainCh := 'U';
    '©': PlainCh := 'c';
  else
    PlainCh := C;
  end;
end;

procedure Put(X, Y: Integer; A: Byte; S: String);
var
  i, p: Integer;
begin
  p := (Y - 1) * 80 + X - 2;
  for i := 1 to Length(S) do
    if (X + i <= 81) and (X + i > 1) then
    begin
      if Plain then S[i] := PlainCh(S[i]);
      Scr[p + i] := Ord(S[i]) + A shl 8;
    end;
end;

procedure Fill(X, Y, W, H: Integer; A: Byte; C: Char);
var
  i, j: Integer;
begin
  for j := Y to Y + H - 1 do
    for i := X to X + W - 1 do Scr[(j - 1) * 80 + i - 1] := Ord(C) + A shl 8;
end;

{ Copia para a placa so os pedacos que mudaram. Na CGA, um pedaco em cada retraco vertical:
  fora dele, a placa original da IBM enche a tela de chuvisco. }
procedure Show;
const
  PART = 250;                     { palavras }
var
  i, n, wait: Word;
  k: Integer;
begin
  for k := 0 to 7 do
  begin
    i := k * PART;
    n := i + PART;
    while (i < n) and (Scr[i] = Shown[i]) do Inc(i);
    if i < n then
    begin
      i := k * PART;
      if Snow then
      begin
        { com limite, para nunca travar numa placa que nao avisa o retraco }
        wait := 0;
        while (Port[$3DA] and 8 <> 0) and (wait < 5000) do Inc(wait);
        while (Port[$3DA] and 8 = 0) and (wait < 5000) do Inc(wait);
      end;
      Move(Scr[i], Mem[VidSeg:i * 2], PART * 2);
      Move(Scr[i], Shown[i], PART * 2);
    end;
  end;
end;

{ cursor na posicao dada, ou escondido se Y = 0 }
procedure Cursor(X, Y: Integer);
var
  r: Registers;
begin
  if Y = 0 then Y := 26;
  r.AH := 2;
  r.BH := 0;
  r.DH := Y - 1;
  r.DL := X - 1;
  Intr($10, r);
end;

procedure Frame(X, Y, W, H: Integer; A: Byte; B, Title: String);
var
  i: Integer;
begin
  Fill(X, Y, W, H, A, ' ');
  for i := X + 1 to X + W - 2 do
  begin
    Put(i, Y, A, B[2]);
    Put(i, Y + H - 1, A, B[2]);
  end;
  for i := Y + 1 to Y + H - 2 do
  begin
    Put(X, i, A, B[4]);
    Put(X + W - 1, i, A, B[4]);
  end;
  Put(X, Y, A, B[1]);
  Put(X + W - 1, Y, A, B[3]);
  Put(X, Y + H - 1, A, B[5]);
  Put(X + W - 1, Y + H - 1, A, B[6]);
  if Title <> '' then
    Put(X + (W - Length(Title) - 2) div 2, Y, aTitle, ' ' + Title + ' ');
end;

{ caixa cinza com sombra }
procedure Box(X, Y, W, H: Integer; Title: String);
var
  i, p: Integer;
begin
  for i := Y + 1 to Y + H do
  begin
    p := (i - 1) * 80 + X + W - 1;
    Scr[p] := Scr[p] and $FF + aShadow shl 8;
    Scr[p + 1] := Scr[p + 1] and $FF + aShadow shl 8;
  end;
  for i := X + 2 to X + W + 1 do
  begin
    p := (Y + H - 1) * 80 + i - 1;
    Scr[p] := Scr[p] and $FF + aShadow shl 8;
  end;
  Frame(X, Y, W, H, aBox, SGL, '');
  if Title <> '' then
    Put(X + (W - Length(Title) - 2) div 2, Y, aBoxTitle, ' ' + Title + ' ');
end;

{ linha de cima: nome do programa e, a direita, o que a tela mostra }
procedure TopBar(Right: String);
begin
  Fill(1, 1, 80, 1, aBar, ' ');
  Put(2, 1, aBar, 'Bíblia Sagrada');
  Put(80 - Length(Right), 1, aBar, Right);
end;

{ linha de baixo: "~F1~ Ajuda  ~Esc~ Volta", com as teclas entre ~ }
procedure Keys(S: String);
var
  i, x: Integer;
  a: Byte;
begin
  Fill(1, 25, 80, 1, aBar, ' ');
  a := aBar;
  x := 2;
  for i := 1 to Length(S) do
    if S[i] = '~' then a := aBar + aBarKey - a
    else
    begin
      Put(x, 25, a, S[i]);
      Inc(x);
    end;
end;

{ marca de posicao na borda direita }
procedure Thumb(X, Y, H: Integer; Pos, Total, Page: LongInt);
var
  i: Integer;
begin
  if Total <= Page then Exit;
  for i := 0 to H - 1 do Put(X, Y + i, aFrame, '░');
  if Pos > Total - Page then Pos := Total - Page;
  Put(X, Y + (Pos * (H - 1) + (Total - Page) div 2) div (Total - Page), aFrame, '█');
end;

function KeyWaiting: Boolean;
var
  r: Registers;
begin
  r.AH := 1;
  Intr($16, r);
  KeyWaiting := r.Flags and FZero = 0;
end;

function GetKey: Integer;
var
  r: Registers;
begin
  r.AH := 0;
  Intr($16, r);
  if r.AL = 0 then GetKey := 256 + r.AH
  else GetKey := r.AL;
end;

{ ---- letras da pagina 850 em placas EGA e VGA ---- }

type
  TGlyph = array[0..15] of Byte;

procedure LoadGlyphs;
const
  { duas linhas de cada acento: agudo, grave, circunflexo, til }
  ACCENT: array[1..4, 0..1] of Byte = (($0C, $18), ($30, $18), ($38, $6C), ($76, $DC));
  COPYR: array[0..9] of Byte = ($3C, $42, $99, $A5, $A1, $A1, $A5, $99, $42, $3C);
var
  r: Registers;
  h: Integer;
  fontS, fontO: Word;
  g: TGlyph;

  function Row(C: Char; I: Integer): Byte;
  begin
    Row := Mem[fontS:fontO + Ord(C) * h + I];
  end;

  function First(C: Char): Integer;
  var
    i: Integer;
  begin
    i := 0;
    while (i < h) and (Row(C, i) = 0) do Inc(i);
    First := i;
  end;

  procedure Load(C: Char);
  begin
    r.AX := $1100;
    r.BH := h;
    r.BL := 0;
    r.CX := 1;
    r.DX := Ord(C);
    r.ES := Seg(g);
    r.BP := Ofs(g);
    Intr($10, r);
  end;

  { minuscula com o til do n }
  procedure Small(C, Base: Char);
  var
    i: Integer;
  begin
    for i := 0 to h - 1 do g[i] := Row(Base, i);
    for i := 0 to First('n') - 1 do g[i] := Row('ñ', i);
    Load(C);
  end;

  { maiuscula uma linha mais baixa, com o acento em cima }
  procedure Capital(C, Base: Char; A: Integer);
  var
    i, f, l: Integer;
  begin
    f := First(Base);
    if f < 2 then Exit;
    l := h - 1;
    while Row(Base, l) = 0 do Dec(l);
    FillChar(g, SizeOf(g), 0);
    for i := f to l - 2 do g[i + 1] := Row(Base, i);
    g[l] := Row(Base, l);
    g[f - 2] := ACCENT[A, 0];
    g[f - 1] := ACCENT[A, 1];
    Load(C);
  end;

begin
  h := Mem[$40:$85];
  if (h <> 16) and (h <> 14) then
  begin
    Plain := True;
    Exit;
  end;
  r.AX := $1130;
  if h = 16 then r.BH := 6 else r.BH := 2;
  Intr($10, r);
  fontS := r.ES;
  fontO := r.BP;
  Small('ã', 'a');  Small('õ', 'o');
  Capital('Á', 'A', 1);  Capital('À', 'A', 2);  Capital('Â', 'A', 3);  Capital('Ã', 'A', 4);
  Capital('Ê', 'E', 3);  Capital('Í', 'I', 1);
  Capital('Ó', 'O', 1);  Capital('Ô', 'O', 3);  Capital('Õ', 'O', 4);
  Capital('Ú', 'U', 1);
  FillChar(g, SizeOf(g), 0);
  Move(COPYR, g[(h - 10) div 2], 10);
  Load('©');
end;

procedure SetMode(M: Byte);
var
  r: Registers;
begin
  r.AH := 0;
  r.AL := M;
  Intr($10, r);
end;

procedure Colors(Text, Num, Frame, Title, Sel, SelNum, Hit, SelHit, Mark, Bar, BarKey,
                 Box, BoxTitle, BoxSel, Input, Dim, Shadow: Byte);
begin
  aText := Text;  aNum := Num;  aFrame := Frame;  aTitle := Title;  aSel := Sel;  aSelNum := SelNum;
  aHit := Hit;  aSelHit := SelHit;  aMark := Mark;  aBar := Bar;  aBarKey := BarKey;
  aBox := Box;  aBoxTitle := BoxTitle;  aBoxSel := BoxSel;  aInput := Input;  aDim := Dim;  aShadow := Shadow;
end;

procedure StartVideo;
var
  r: Registers;
  m: Byte;
begin
  r.AH := $0F;
  Intr($10, r);
  m := r.AL;
  { placa MDA ou Hercules: pela palavra de equipamento, porque nem toda BIOS responde modo 7 }
  if Mem[$40:$10] and $30 = $30 then m := 7;
  OldMode := m;
  if m = 7 then
  begin
    VidSeg := $B000;
    Mono := True;
  end
  else
  begin
    VidSeg := $B800;
    Mono := SwMono or (m = 2) or (m = 0);
    if Mono then m := 2 else m := 3;
  end;
  SetMode(m);
  VideoOn := True;
  r.AH := $12;
  r.BX := $10;
  Intr($10, r);
  Ega := r.BL <> $10;
  Snow := not Ega and (VidSeg = $B800);
  FillChar(Shown, SizeOf(Shown), 0);
  Plain := SwPlain;
  if not Sw850 and not Plain then
    if Ega then LoadGlyphs else Plain := True;
  if Mono then
    Colors($07, $0F, $07, $0F, $70, $70, $0F, $70, $0F, $70, $70, $07, $0F, $70, $70, $07, $07)
  else
    Colors($17, $1E, $1B, $1F, $30, $3F, $1E, $3E, $1C, $70, $74, $70, $70, $1F, $0F, $13, $08);
end;

{$F+}
procedure Finish;
begin
  ExitProc := OldExit;
  if VideoOn then
  begin
    if (OldMode <> 2) and (OldMode <> 7) then OldMode := 3;
    SetMode(OldMode);
    VideoOn := False;
  end;
end;
{$F-}

{ para mensagens fora da tela do programa, onde nao se sabe a pagina de codigo }
function NoAccents(S: String): String;
var
  i: Integer;
begin
  for i := 1 to Length(S) do
    if S[i] in ['á', 'à', 'â', 'ã', 'é', 'ê', 'í', 'ó', 'ô', 'õ', 'ú', 'ü', 'ç'] then
      S[i] := Chr(Ord(FoldCh(S[i])) + 32)
    else S[i] := FoldUp(S[i]);
  NoAccents := S;
end;

{ antes de abrir a tela: mensagem comum do DOS, sem esperar tecla }
procedure Fatal(S: String);
begin
  Finish;
  WriteLn('BIBLIA: ', NoAccents(S));
  Halt(1);
end;

{ ---- janelas ---- }

{ guarda e devolve a tela em volta de uma janela }
procedure PushScreen;
begin
  Under^ := Scr;
end;

procedure PopScreen;
begin
  Scr := Under^;
  Cursor(1, 0);
  Show;
end;

{ mensagem de ate tres linhas; devolve a tecla }
function Ask(Title, L1, L2, L3: String): Integer;
var
  w, h, x: Integer;
begin
  PushScreen;
  w := Length(L1);
  if Length(L2) > w then w := Length(L2);
  if Length(L3) > w then w := Length(L3);
  w := w + 6;
  h := 5;
  if L2 <> '' then Inc(h);
  if L3 <> '' then Inc(h);
  x := (80 - w) div 2;
  Box(x, 9, w, h, Title);
  Put(x + 3, 11, aBox, L1);
  Put(x + 3, 12, aBox, L2);
  Put(x + 3, 13, aBox, L3);
  Cursor(1, 0);
  Show;
  Ask := GetKey;
  PopScreen;
end;

procedure Tell(Title, L1, L2, L3: String);
var
  k: Integer;
begin
  k := Ask(Title, L1, L2, L3);
end;

function ConfirmQuit: Boolean;
var
  k: Integer;
begin
  k := Ask('Sair', 'Sair da Bíblia?', '', 'S = sim    N = não');
  ConfirmQuit := (k = Ord('s')) or (k = Ord('S')) or (k = K_ENTER);
end;

{ edita S com uma tecla ja lida; devolve False se a tecla nao serve aqui }
function EditKey(K: Integer; var S: String; Max: Integer): Boolean;
begin
  EditKey := True;
  if K = K_BACK then
  begin
    if S <> '' then Dec(S[0]);
  end
  else if (K >= 32) and (K < 256) then
  begin
    if Length(S) < Max then S := S + Chr(K);
  end
  else EditKey := False;
end;

procedure Help;
const
  T: array[1..19] of String[80] = (
    'Na leitura',
    '~  Cima, Baixo           ~versículo anterior ou seguinte',
    '~  PgUp, PgDn, Espaço    ~página; no fim, passa ao outro capítulo',
    '~  Esquerda, Direita     ~capítulo anterior ou seguinte',
    '~  Home, End             ~começo ou fim do capítulo',
    '~  M ou F5               ~marca ou desmarca o versículo',
    '~  G ou F6               ~ir para: ~23~ (versículo), ~3 16~, ~jo 3 16~',
    '~  Esc ou B              ~volta       ~Q ou Alt-X~  sai',
    '',
    'Em qualquer tela',
    '~  F2~ Livros    ~F3~ Buscar    ~F4~ Marcadores    ~F1~ esta ajuda',
    '',
    'Busca',
    '  O versículo precisa ter todas as palavras. Acentos não importam.',
    '  A última palavra pode ficar pela metade; use ~*~ nas outras: ~bem* paz',
    '',
    'Linha de comando',
    '~  BIBLIA jo 3 16~       abre direto      ~BIBLIA /?~  outras opções',
    'Almeida Corrigida Fiel (ACF)              Versão 2.0  © Eliel 2026');
var
  i, j, x: Integer;
  a: Byte;
begin
  PushScreen;
  Box(4, 2, 72, 22, 'Ajuda');
  for i := 1 to 19 do
  begin
    a := aBox;
    if (i = 1) or (i = 10) or (i = 13) or (i = 17) then a := aBoxTitle;
    x := 6;
    for j := 1 to Length(T[i]) do
      if T[i][j] = '~' then
      begin
        if a = aBox then a := aBarKey else a := aBox;
        if Mono then if a <> aBox then a := $0F;
      end
      else
      begin
        Put(x, i + 2 + Ord(i > 18), a, T[i][j]);
        Inc(x);
      end;
  end;
  Cursor(1, 0);
  Show;
  i := GetKey;
  PopScreen;
end;

{ ---- arquivos ---- }

function OpenRead(var F: File; Name: Str24): Boolean;
begin
  FileMode := 0;                  { so leitura: funciona em CD e disquete protegido }
  Assign(F, Dir + Name);
  Reset(F, 1);
  OpenRead := IOResult = 0;
end;

function ReadAt(var F: File; Pos: LongInt; var Buf; N: Word): Boolean;
var
  got: Word;
begin
  ReadAt := False;
  Seek(F, Pos);
  if IOResult <> 0 then Exit;
  BlockRead(F, Buf, N, got);
  ReadAt := (IOResult = 0) and (got = N);
end;

procedure LoadMeta;
var
  f: File;
  p, n, i, c: Word;
  at: LongInt;
  size: LongInt;

  procedure Bad;
  begin
    Fatal('ACF.MET está estragado. Copie de novo os arquivos ACF.*.');
  end;

  function B: Byte;
  begin
    if p >= n then Bad;
    B := Ord(Txt^[p]);
    Inc(p);
  end;

  function W: Word;
  var
    lo: Word;
  begin
    lo := B;
    W := lo + B shl 8;
  end;

  function S(Max: Integer): String;
  var
    r: String;
    l, k: Integer;
    ch: Char;
  begin
    r := '';
    l := B;
    for k := 1 to l do
    begin
      ch := Chr(B);
      if k <= Max then r := r + ch;
    end;
    S := r;
  end;

begin
  if not OpenRead(f, 'ACF.MET') then
    Fatal('não achei ACF.MET em ' + Dir + '. Ele deve ficar na pasta do programa.');
  size := FileSize(f);
  if size > TEXT_SIZE then Bad;
  n := size;
  if not ReadAt(f, 0, Txt^, n) then Bad;
  Close(f);
  p := 0;
  for i := 1 to 6 do
    if Chr(B) <> Copy('ACFMET', i, 1) then Bad;
  if B <> 2 then Bad;
  TotalBooks := B;
  TotalChaps := W;
  TotalVerses := W;
  TotalVerses := TotalVerses + LongInt(W) shl 16;
  if (TotalBooks < 1) or (TotalBooks > MAX_BOOKS) or (TotalChaps > MAX_CHAPS) or
     (TotalVerses < 1) or (TotalVerses > LongInt(BITS_SIZE) * 8) then Bad;
  c := 1;
  for i := 1 to TotalBooks do
  begin
    BookName[i] := S(24);
    BookAbbr[i] := S(8);
    BookChaps[i] := B;
    BookBase[i] := c;
    Inc(c, BookChaps[i]);
    if BookChaps[i] = 0 then Bad;
  end;
  if c <> TotalChaps + 1 then Bad;
  at := 0;
  for i := 1 to TotalChaps do
  begin
    ChapStart[i] := at;
    c := W;
    if (c < 1) or (c > MAX_VERSES) then Bad;
    ChapCount[i] := c;
    at := at + c;
    if at > TotalVerses then Bad;
  end;
  ChapStart[TotalChaps + 1] := at;
  if at <> TotalVerses then Bad;
end;

procedure OpenData;
var
  b: TBlock;
  n: LongInt;
begin
  if not OpenRead(FIdx, 'ACF.IDX') then Fatal('não achei ACF.IDX em ' + Dir + '.');
  if not OpenRead(FDat, 'ACF.DAT') then Fatal('não achei ACF.DAT em ' + Dir + '.');
  if FileSize(FIdx) <> TotalVerses * 4 then
    Fatal('ACF.IDX não combina com ACF.MET. Copie de novo os arquivos ACF.*.');
  HasSearch := False;
  if OpenRead(FBus, 'ACF.BUS') then
    if ReadAt(FBus, 0, b, 512) then
    begin
      Move(b[8], n, 4);
      Move(b[12], BusBlocks, 2);
      HasSearch := (b[0] = Ord('A')) and (b[5] = Ord('S')) and (b[6] = 1) and (n = TotalVerses) and
                   (BusBlocks > 0) and (FileSize(FBus) > LongInt(BusBlocks) * 512);
    end;
end;

{ Le N versiculos seguidos para Txt, a partir do versiculo V da Biblia (0..TotalVerses - 1).
  Confere a posicao e o tamanho de cada um, para nao mostrar lixo se um arquivo estiver estragado. }
function ReadVerses(V: LongInt; N: Integer): Boolean;
var
  at: array[0..MAX_VERSES] of LongInt;
  a, b: LongInt;
  i: Integer;
  p, size, l: Word;
begin
  ReadVerses := False;
  if V + N >= TotalVerses then
  begin
    if not ReadAt(FIdx, V * 4, at, N * 4) then Exit;
    at[N] := FileSize(FDat);
  end
  else if not ReadAt(FIdx, V * 4, at, (N + 1) * 4) then Exit;
  a := at[0];
  b := at[N];
  if (a < 0) or (b <= a) or (b - a > TEXT_SIZE) then Exit;
  size := b - a;
  if not ReadAt(FDat, a, Txt^, size) then Exit;
  p := 0;
  for i := 1 to N do
  begin
    if (p + 2 > size) or (at[i - 1] <> a + p) then Exit;
    l := Ord(Txt^[p]) + Ord(Txt^[p + 1]) shl 8;
    if (l > size) or (p + 2 + l > size) then Exit;
    VPos[i] := p + 2;
    VLen[i] := l;
    p := p + 2 + l;
  end;
  ReadVerses := True;
end;

{ ---- referencias ---- }

procedure FromVerse(V: LongInt; var B: Byte; var C, N: Integer);
var
  lo, hi, m: Integer;
begin
  lo := 1;
  hi := TotalChaps;
  while lo < hi do
  begin
    m := (lo + hi + 1) div 2;
    if ChapStart[m] <= V then lo := m else hi := m - 1;
  end;
  N := V - ChapStart[lo] + 1;
  B := TotalBooks;
  while BookBase[B] > lo do Dec(B);
  C := lo - BookBase[B] + 1;
end;

function ToVerse(B: Byte; C, N: Integer): LongInt;
begin
  ToVerse := LongInt(ChapStart[BookBase[B] + C - 1]) + N - 1;
end;

function RefName(V: LongInt): String;
var
  b: Byte;
  c, n: Integer;
  s: String;
begin
  FromVerse(V, b, c, n);
  s := BookName[b];
  if Length(s) > 17 then s := Copy(s, 1, Pos(' ', s) - 1);    { Lamentacoes de Jeremias }
  RefName := s + ' ' + Num(c) + ':' + Num(n);
end;

{ "Lamentacoes de Jeremias" nao cabe na lista }
function ShortName(B: Integer): String;
begin
  if Length(BookName[B]) > 18 then ShortName := Copy(BookName[B], 1, Pos(' ', BookName[B]) - 1)
  else ShortName := BookName[B];
end;

function NoSpaces(S: String): String;
var
  i: Integer;
  r: String;
begin
  r := '';
  for i := 1 to Length(S) do
    if S[i] <> ' ' then r := r + S[i];
  NoSpaces := r;
end;

function FindBook(S: String): Integer;
var
  i: Integer;
  f, raw: String;
begin
  FindBook := 0;
  raw := NoSpaces(S);
  f := Fold(raw);
  if f = '' then Exit;
  { "jo" e Joao; Jo e "job" ou com acento }
  if (f = 'JOB') or ((f = 'JO') and (raw[2] <> 'o') and (raw[2] <> 'O')) then f := 'JÓ';
  for i := 1 to TotalBooks do
    if (f = Fold(BookAbbr[i])) and (f <> 'JÓ') and not ((f = 'JO') and (BookAbbr[i][2] <> 'o')) then
    begin
      FindBook := i;
      Exit;
    end;
  for i := 1 to TotalBooks do
    if ((f = 'JÓ') and (Fold(BookName[i]) = 'JO')) or (Copy(Fold(NoSpaces(BookName[i])), 1, Length(f)) = f) then
    begin
      FindBook := i;
      Exit;
    end;
end;

{ Entende "jo 3 16", "1co 13:4", "genesis 1", "salmos". So numeros: "16" ou "3 16" no livro aberto.
  Devolve '' ou o que esta errado. }
function ParseRef(S: String; var B: Byte; var C, N: Integer; OnlyVerse: Boolean): String;
var
  i, k, cnt, code: Integer;
  name: String;
  v: array[1..3] of Integer;
  t: String;
begin
  ParseRef := '';
  while (S <> '') and (S[1] = ' ') do Delete(S, 1, 1);
  while (S <> '') and (S[Length(S)] = ' ') do Dec(S[0]);
  { o nome vai ate o primeiro numero depois de uma letra }
  k := 0;
  for i := 1 to Length(S) do
    if (FoldCh(S[i]) >= 'A') and (FoldCh(S[i]) <= 'Z') then k := i;
  name := Copy(S, 1, k);
  t := Copy(S, k + 1, 255) + ' ';
  cnt := 0;
  i := 1;
  while i <= Length(t) do
  begin
    k := i;
    while t[k] in ['0'..'9'] do Inc(k);
    if k > i then
    begin
      Inc(cnt);
      if (cnt > 3) or (k - i > 3) then cnt := 9
      else Val(Copy(t, i, k - i), v[cnt], code);
      if cnt = 9 then i := 255;
    end;
    if i < 255 then i := k + 1;
  end;
  if (cnt = 9) or ((name = '') and (cnt = 0)) then
  begin
    ParseRef := 'Não entendi. Exemplo: jo 3 16';
    Exit;
  end;
  if name <> '' then
  begin
    i := FindBook(name);
    if i = 0 then
    begin
      ParseRef := 'Não há livro com esse nome.';
      Exit;
    end;
    B := i;
    C := 1;
    N := 1;
    if cnt >= 1 then C := v[1];
    if cnt >= 2 then N := v[2];
  end
  else if (cnt = 1) and OnlyVerse then N := v[1]
  else
  begin
    C := v[1];
    N := 1;
    if cnt >= 2 then N := v[2];
  end;
  if (C < 1) or (C > BookChaps[B]) then
    ParseRef := BookName[B] + ' tem ' + Num(BookChaps[B]) + ' capítulo(s).'
  else if (N < 1) or (N > ChapCount[BookBase[B] + C - 1]) then
    ParseRef := ShortName(B) + ' ' + Num(C) + ' tem ' + Num(ChapCount[BookBase[B] + C - 1]) + ' versículos.';
end;

{ ---- BIBLIA.CFG: "BIB2", ultima posicao, total e marcadores ---- }

procedure LoadState;
var
  f: File;
  b: array[0..8 + MAX_MARKS * 4] of Byte;
  n: Integer;
  size, v: LongInt;
begin
  LastPos := -1;
  NMarks := 0;
  if not OpenRead(f, 'BIBLIA.CFG') then Exit;
  size := FileSize(f);
  if (size >= 9) and (size <= SizeOf(b)) then
    if ReadAt(f, 0, b, size) then
      if (b[0] = Ord('B')) and (b[1] = Ord('I')) and (b[2] = Ord('B')) and (b[3] = 2) and
         (size = 9 + LongInt(b[8]) * 4) then
      begin
        Move(b[4], v, 4);
        if (v >= 0) and (v < TotalVerses) then LastPos := v;
        for n := 1 to b[8] do
        begin
          Move(b[5 + n * 4], v, 4);
          if (v >= 0) and (v < TotalVerses) then
          begin
            Inc(NMarks);
            Marks[NMarks] := v;
          end;
        end;
      end;
  Close(f);
end;

{ grava num arquivo novo e so depois troca, para nao perder os marcadores se faltar energia ou espaco }
function SaveState: Boolean;
var
  f, old: File;
  b: array[0..8 + MAX_MARKS * 4] of Byte;
  n, got: Word;
  ok: Boolean;
begin
  SaveState := False;
  b[0] := Ord('B');  b[1] := Ord('I');  b[2] := Ord('B');  b[3] := 2;
  Move(LastPos, b[4], 4);
  b[8] := NMarks;
  Move(Marks, b[9], NMarks * 4);
  n := 9 + NMarks * 4;
  FileMode := 2;
  Assign(f, Dir + 'BIBLIA.$$$');
  Rewrite(f, 1);
  if IOResult <> 0 then Exit;
  BlockWrite(f, b, n, got);
  ok := (IOResult = 0) and (got = n);
  Close(f);
  if (IOResult <> 0) or not ok then
  begin
    Erase(f);
    if IOResult <> 0 then ;
    Exit;
  end;
  Assign(old, Dir + 'BIBLIA.CFG');
  Erase(old);
  if IOResult <> 0 then ;        { ainda nao existia }
  Rename(f, Dir + 'BIBLIA.CFG');
  if IOResult = 0 then SaveState := True
  else
  begin
    Erase(f);
    if IOResult <> 0 then ;
  end;
end;

function MarkIndex(V: LongInt): Integer;
var
  i: Integer;
begin
  MarkIndex := 0;
  for i := 1 to NMarks do
    if Marks[i] = V then MarkIndex := i;
end;

procedure RemoveMark(I: Integer);
begin
  Move(Marks[I + 1], Marks[I], (NMarks - I) * 4);
  Dec(NMarks);
end;

procedure SaveMarks;
begin
  if not SaveState and not SaveWarned then
  begin
    SaveWarned := True;
    Tell('Aviso', 'Não consegui gravar BIBLIA.CFG.', 'O disco pode estar cheio ou protegido.',
         'Os marcadores valem só até você sair.');
  end;
end;

procedure ToggleMark(V: LongInt);
var
  i: Integer;
begin
  i := MarkIndex(V);
  if i > 0 then RemoveMark(i)
  else if NMarks = MAX_MARKS then
  begin
    Tell('Marcadores', 'Já há ' + Num(MAX_MARKS) + ' marcadores.', 'Apague algum antes (F4, depois Del).', '');
    Exit;
  end
  else
  begin
    { em ordem de livro }
    i := NMarks;
    while (i > 0) and (Marks[i] > V) do
    begin
      Marks[i + 1] := Marks[i];
      Dec(i);
    end;
    Marks[i + 1] := V;
    Inc(NMarks);
  end;
  SaveMarks;
end;

{ ---- busca ---- }

function WordChar(C: Char): Boolean;
begin
  C := FoldCh(C);
  WordChar := (C >= 'A') and (C <= 'Z') or (C >= '0') and (C <= '9');
end;

procedure SplitQuery;
var
  i, j: Integer;
begin
  NWords := 0;
  i := 1;
  while i <= Length(Query) do
    if WordChar(Query[i]) then
    begin
      j := i;
      while (j <= Length(Query)) and WordChar(Query[j]) do Inc(j);
      if NWords < 8 then
      begin
        Inc(NWords);
        Words[NWords] := Fold(Copy(Query, i, j - i));
        WordPrefix[NWords] := (j <= Length(Query)) and (Query[j] = '*');
      end;
      i := j;
    end
    else Inc(i);
end;

{ leitura das palavras do indice, uma a uma }
var
  Blk: TBlock;
  BlkNo, BlkPos: Integer;
  EntWord: String;
  EntCount: Word;
  EntList: LongInt;

function NextEntry: Boolean;
begin
  NextEntry := False;
  if (BlkPos > 504) or (Blk[BlkPos] = 0) then
  begin
    if BlkNo >= BusBlocks then Exit;
    Inc(BlkNo);
    if not ReadAt(FBus, LongInt(BlkNo) * 512, Blk, 512) then Exit;
    BlkPos := 0;
    if Blk[0] = 0 then Exit;
  end;
  if BlkPos + 1 + Blk[BlkPos] + 6 > 512 then Exit;
  Move(Blk[BlkPos], EntWord, Blk[BlkPos] + 1);
  Inc(BlkPos, Length(EntWord) + 1);
  Move(Blk[BlkPos], EntCount, 2);
  Move(Blk[BlkPos + 2], EntList, 4);
  Inc(BlkPos, 6);
  NextEntry := True;
end;

{ posiciona na primeira palavra >= W }
function FindEntry(W: Str24): Boolean;
var
  lo, hi, m: Integer;
  ok: Boolean;
begin
  FindEntry := False;
  lo := 1;
  hi := BusBlocks;
  while lo < hi do
  begin
    m := (lo + hi + 1) div 2;
    BlkNo := m - 1;
    BlkPos := 511;
    if not NextEntry then Exit;
    if EntWord <= W then lo := m else hi := m - 1;
  end;
  BlkNo := lo - 1;
  BlkPos := 511;
  repeat
    ok := NextEntry;
  until not ok or (EntWord >= W);
  FindEntry := ok;
end;

{ pedaco de ACF.BUS com listas; as de palavras vizinhas ficam juntas, entao serve para varias }
var
  ListBuf: array[0..2047] of Byte;
  ListAt: LongInt;
  ListLen: Word;                  { 0 = vazio }

{ liga em Work os versiculos da palavra atual }
function AddList: Boolean;
var
  p, n, d: Word;
  v: LongInt;
  bad: Boolean;

  { traz para ListBuf o que comeca em Pos }
  procedure Load(Pos: LongInt);
  begin
    ListAt := Pos;
    ListLen := 0;
    Seek(FBus, Pos);
    if IOResult = 0 then BlockRead(FBus, ListBuf, SizeOf(ListBuf), ListLen);
    if (IOResult <> 0) or (ListLen = 0) then
    begin
      ListLen := 0;
      bad := True;
    end;
    p := 0;
  end;

begin
  AddList := False;
  bad := False;
  if (ListLen > 0) and (EntList >= ListAt) and (EntList < ListAt + ListLen) then p := EntList - ListAt
  else Load(EntList);
  v := -1;
  for n := 1 to EntCount do
  begin
    if p >= ListLen then Load(ListAt + ListLen);
    if bad then Exit;
    d := ListBuf[p];
    Inc(p);
    if d >= 128 then
    begin
      if p >= ListLen then Load(ListAt + ListLen);
      if bad then Exit;
      d := (d and 127) shl 8 + ListBuf[p];
      Inc(p);
    end;
    v := v + d + 1;
    if v >= TotalVerses then Exit;
    Work^[v shr 3] := Work^[v shr 3] or (1 shl (v and 7));
  end;
  AddList := True;
end;

function BitCount(B: Byte): Integer;
var
  n: Integer;
begin
  n := 0;
  while B <> 0 do
  begin
    B := B and (B - 1);
    Inc(n);
  end;
  BitCount := n;
end;

var
  Pop: array[Byte] of Byte;

{ False = erro de leitura }
function RunSearch: Boolean;
var
  i, k: Integer;
  exact, ok: Boolean;
begin
  RunSearch := False;
  ListLen := 0;
  FillChar(Hits^, BITS_SIZE, $FF);
  for i := 1 to NWords do
  begin
    FillChar(Work^, BITS_SIZE, 0);
    ok := FindEntry(Words[i]);
    exact := ok and (EntWord = Words[i]);
    { a ultima palavra, se nao existe inteira, vale como comeco }
    if (i = NWords) and not exact then WordPrefix[i] := True;
    if exact and not WordPrefix[i] then
    begin
      if not AddList then Exit;
    end
    else if WordPrefix[i] then
      while ok and (Copy(EntWord, 1, Length(Words[i])) = Words[i]) do
      begin
        if not AddList then Exit;
        ok := NextEntry;
      end;
    for k := 0 to BITS_SIZE - 1 do Hits^[k] := Hits^[k] and Work^[k];
  end;
  HitCount := 0;
  for k := 0 to BITS_SIZE - 1 do HitCount := HitCount + Pop[Hits^[k]];
  HitSel := 0;
  HitTop := 0;
  RunSearch := True;
end;

{ resultado seguinte ao versiculo V; so vale se ha outro }
function NextHit(V: LongInt): LongInt;
begin
  repeat
    Inc(V);
    if V and 7 = 0 then
      while (V < TotalVerses) and (Hits^[V shr 3] = 0) do Inc(V, 8);
  until (V >= TotalVerses) or (Hits^[V shr 3] and (1 shl (V and 7)) <> 0);
  NextHit := V;
end;

{ versiculo do resultado N (a partir de 0) }
function NthHit(N: LongInt): LongInt;
var
  k, i: Integer;
begin
  k := 0;
  while (k < BITS_SIZE - 1) and (Pop[Hits^[k]] <= N) do
  begin
    N := N - Pop[Hits^[k]];
    Inc(k);
  end;
  i := 0;
  while i < 8 do
  begin
    if Hits^[k] and (1 shl i) <> 0 then
    begin
      if N = 0 then
      begin
        NthHit := LongInt(k) * 8 + i;
        Exit;
      end;
      Dec(N);
    end;
    Inc(i);
  end;
  NthHit := 0;
end;

{ ---- teclas que valem em qualquer tela ---- }

function CommonKey(K: Integer): Boolean;
begin
  CommonKey := True;
  case K of
    K_F1: Help;
    K_F2: State := stBooks;
    K_F3: State := stSearch;
    K_F4: State := stMarks;
    K_ALTX, K_F10: if ConfirmQuit then State := stQuit;
  else
    CommonKey := False;
  end;
end;

procedure OpenAt(V: LongInt; Back: TState);
begin
  FromVerse(V, Book, Chap, Verse);
  State := stRead;
  ReadBack := Back;
end;

{ ---- inicio ---- }

procedure Home;
const
  BIG: array[1..7] of String[47] = (
    '          ▄▄',
    '         ▀▀',
    '██████   ██   ██████   ██        ██    █████',
    '██   ██  ██   ██   ██  ██        ██   ██   ██',
    '██████   ██   ██████   ██        ██   ███████',
    '██   ██  ██   ██   ██  ██        ██   ██   ██',
    '██████   ██   ██████   ███████   ██   ██   ██');
  ITEM: array[0..5] of String[16] = ('Continuar', 'Livros', 'Buscar', 'Marcadores', 'Ajuda e sobre', 'Sair');
var
  i, k, first: Integer;
  s: String;
  a: Byte;
begin
  first := Ord(LastPos < 0);
  if HomeSel < first then HomeSel := first;
  while State = stHome do
  begin
    Fill(1, 1, 80, 25, aText, ' ');
    Frame(1, 1, 80, 24, aNum, DBL, '');
    Frame(3, 2, 76, 22, aNum, SGL, '');
    for i := 1 to 7 do Put(18, 2 + i, aNum, BIG[i]);
    Put(33, 11, aNum, 'S A G R A D A');
    Put(29, 12, aText, 'Almeida Corrigida Fiel');
    Box(23, 14, 34, 8 - first, '');
    for i := first to 5 do
    begin
      s := ITEM[i];
      if i = 0 then s := s + ': ' + RefName(LastPos);
      if (i = 3) and (NMarks > 0) then s := s + ' (' + Num(NMarks) + ')';
      a := aBox;
      if i = HomeSel then a := aBoxSel;
      Put(24, 15 + i - first, a, Pad('  ' + s, 32));
      if a = aBox then Put(26, 15 + i - first, aBarKey, s[1]);
    end;
    Keys('~' + #24#25 + '~ Escolhe  ~Enter~ Abre  ~F1~ Ajuda  ~Esc~ Sai');
    Cursor(1, 0);
    Show;
    k := GetKey;
    if (k < 256) and (k > 32) then
      for i := first to 5 do
        if FoldCh(Chr(k)) = ITEM[i][1] then
        begin
          HomeSel := i;
          k := K_ENTER;
        end;
    case k of
      K_UP: if HomeSel > first then Dec(HomeSel) else HomeSel := 5;
      K_DOWN: if HomeSel < 5 then Inc(HomeSel) else HomeSel := first;
      K_HOME: HomeSel := first;
      K_END: HomeSel := 5;
      K_ESC, Ord('q'), Ord('Q'): if ConfirmQuit then State := stQuit;
      K_ENTER:
        case HomeSel of
          0: OpenAt(LastPos, stHome);
          1: State := stBooks;
          2: State := stSearch;
          3: State := stMarks;
          4: Help;
          5: if ConfirmQuit then State := stQuit;
        end;
    else
      if CommonKey(k) then ;
    end;
  end;
end;

{ ---- livros e capitulos ---- }

{ coluna e linha do livro I: duas colunas para cada Testamento }
procedure BookCell(I: Integer; var X, Y: Integer);
const
  COLX: array[0..3] of Integer = (3, 22, 42, 61);
var
  c: Integer;
begin
  if I <= 39 then c := (I - 1) div 20 else c := 2 + (I - 40) div 20;
  if I > 39 then Dec(I, 39);
  X := COLX[c];
  Y := 4 + (I - 1) mod 20;
end;

procedure DrawBooks(Jump: String);
var
  i, x, y: Integer;
begin
  TopBar('Livros');
  Frame(1, 2, 80, 23, aFrame, DBL, 'Livros');
  Put(3, 3, aNum, 'Antigo Testamento');
  Put(42, 3, aNum, 'Novo Testamento');
  for i := 4 to 23 do Put(40, i, aFrame, '│');
  Put(40, 3, aFrame, '│');
  for i := 1 to TotalBooks do
  begin
    BookCell(i, x, y);
    if i = Book then Put(x - 1, y, aSel, Pad(' ' + ShortName(i), 19))
    else Put(x, y, aText, ShortName(i));
  end;
  Put(3, 24, aFrame, ' Ir para: ');
  Put(13, 24, aInput, Pad(Jump, 24));
  Keys('~' + #24#25#27#26 + '~ Escolhe  ~Enter~ Capítulos  Digite uma referência: ~jo 3 16~   ~Esc~ Volta');
end;

{ janela com os capitulos do livro; 0 = voltou }
function PickChapter: Integer;
const
  PER = 15;
var
  n, sel, i, k, x, y, h, t: Integer;
  typed: Integer;
  s: Str8;
begin
  n := BookChaps[Book];
  sel := 1;
  if (Chap >= 1) and (Chap <= n) then sel := Chap;
  typed := 0;
  h := (n + PER - 1) div PER;
  y := 11 - h div 2;
  repeat
    Box(8, y, 64, h + 4, BookName[Book]);
    for i := 1 to n do
    begin
      x := 10 + (i - 1) mod PER * 4;
      Str(i:3, s);
      if i = sel then Put(x, y + 2 + (i - 1) div PER, aBoxSel, s + ' ')
      else Put(x, y + 2 + (i - 1) div PER, aBox, s);
    end;
    Keys('~' + #24#25#27#26 + '~ Escolhe o capítulo  ~Enter~ Lê  ~Esc~ Volta aos livros');
    Cursor(1, 0);
    Show;
    k := GetKey;
    if (k < Ord('0')) or (k > Ord('9')) then typed := 0;
    case k of
      K_LEFT: if sel > 1 then Dec(sel);
      K_RIGHT: if sel < n then Inc(sel);
      K_UP: if sel > PER then Dec(sel, PER);
      K_DOWN: if sel + PER <= n then Inc(sel, PER) else if (sel - 1) div PER < (n - 1) div PER then sel := n;
      K_HOME: sel := 1;
      K_END: sel := n;
      K_F1: Help;
      Ord('0')..Ord('9'):
        begin
          { digitar 1, 1, 9 leva ao 119 }
          t := typed * 10 + k - Ord('0');
          if t > n then t := k - Ord('0');
          typed := 0;
          if (t >= 1) and (t <= n) then
          begin
            sel := t;
            typed := t;
          end;
        end;
    end;
  until (k = K_ENTER) or (k = K_ESC) or (k = K_ALTX);
  if k = K_ENTER then PickChapter := sel else PickChapter := 0;
end;

procedure Books;
var
  k, x, y, x2, y2, i, c, n: Integer;
  jump, err: String;
  b: Byte;

  { livro na coluna vizinha, na mesma linha ou na ultima dela }
  procedure Side(D: Integer);
  const
    START: array[0..4] of Integer = (1, 21, 40, 60, 67);
  var
    col, row: Integer;
  begin
    col := 0;
    while (col < 3) and (Book >= START[col + 1]) do Inc(col);
    row := Book - START[col];
    col := col + D;
    if (col < 0) or (col > 3) then Exit;
    Book := Min(START[col] + row, Min(START[col + 1] - 1, TotalBooks));
  end;

begin
  jump := '';
  while State = stBooks do
  begin
    DrawBooks(jump);
    if jump <> '' then Cursor(13 + Length(jump), 24) else Cursor(1, 0);
    Show;
    k := GetKey;
    c := 0;
    if (k = Ord(' ')) and (jump = '') then k := 0;
    if (jump = '') and ((k = Ord('q')) or (k = Ord('Q'))) then k := K_ALTX;
    case k of
      K_UP: if Book > 1 then Dec(Book);
      K_DOWN: if Book < TotalBooks then Inc(Book);
      K_LEFT: Side(-1);
      K_RIGHT: Side(1);
      K_HOME, K_PGUP: Book := 1;
      K_END, K_PGDN: Book := TotalBooks;
      K_ESC: if jump <> '' then jump := '' else State := stHome;
      K_ENTER:
        if jump <> '' then
        begin
          b := Book;
          c := 0;
          n := 1;
          err := ParseRef(jump, b, c, n, False);
          if err <> '' then Tell('Ir para', err, '', '')
          else
          begin
            Book := b;
            Chap := c;
            Verse := n;
            State := stRead;
            ReadBack := stBooks;
          end;
        end
        else
        begin
          c := PickChapter;
          if c > 0 then
          begin
            Chap := c;
            Verse := 1;
            State := stRead;
            ReadBack := stBooks;
          end;
        end;
    else
      if not CommonKey(k) then
        if not EditKey(k, jump, 23) then ;
    end;
    if (k = K_UP) or (k = K_DOWN) or (k = K_LEFT) or (k = K_RIGHT) then Chap := 1;
  end;
end;

{ ---- leitura ---- }

const
  TEXT_X = 9;
  TEXT_W = 68;
  PAGE   = 21;                    { linhas de texto na tela }

function LoadChapter: Boolean;
var
  id: Word;
  v: Integer;
  p, stop, n, brk: Word;
begin
  id := BookBase[Book] + Chap - 1;
  LoadChapter := False;
  Lines := 0;
  if not ReadVerses(ChapStart[id], ChapCount[id]) then Exit;
  for v := 1 to ChapCount[id] do
  begin
    p := VPos[v];
    stop := p + VLen[v];
    repeat
      n := stop - p;
      if n > TEXT_W then
      begin
        { quebra no ultimo espaco que cabe }
        brk := TEXT_W;
        while (brk > 0) and (Txt^[p + brk] <> ' ') do Dec(brk);
        if brk = 0 then n := TEXT_W else n := brk;
      end;
      if Lines < MAX_LINES then
      begin
        Inc(Lines);
        LineOfs[Lines] := p;
        LineLen[Lines] := n;
        LineVerse[Lines] := v;
      end;
      p := p + n;
      while (p < stop) and (Txt^[p] = ' ') do Inc(p);
    until p >= stop;
  end;
  LoadChapter := True;
end;

function FirstLine(V: Integer): Integer;
var
  i: Integer;
begin
  i := 1;
  while (i < Lines) and (LineVerse[i] < V) do Inc(i);
  FirstLine := i;
end;

{ rola o minimo para o versiculo aparecer inteiro }
procedure ShowVerse;
var
  a, b: Integer;
begin
  a := FirstLine(Verse);
  b := a;
  while (b < Lines) and (LineVerse[b + 1] = Verse) do Inc(b);
  if b > Top + PAGE - 1 then Top := b - PAGE + 1;
  if a < Top then Top := a;
  if Top > Lines - PAGE + 1 then Top := Lines - PAGE + 1;
  if Top < 1 then Top := 1;
end;

procedure DrawChapter;
var
  i, l, count: Integer;
  s: String;
  a, n: Byte;
  title: String;
begin
  count := ChapCount[BookBase[Book] + Chap - 1];
  title := BookName[Book] + ' ' + Num(Chap);
  TopBar(title + ':' + Num(Verse));
  Frame(1, 2, 80, 23, aFrame, DBL, title);
  for i := 0 to PAGE - 1 do
  begin
    l := Top + i;
    if l <= Lines then
    begin
      a := aText;
      n := aNum;
      if LineVerse[l] = Verse then
      begin
        a := aSel;
        n := aSelNum;
        Fill(3, 3 + i, 76, 1, a, ' ');
      end;
      if (l = 1) or (LineVerse[l - 1] <> LineVerse[l]) then
      begin
        Str(LineVerse[l]:3, s);
        Put(4, 3 + i, n, s);
        if MarkIndex(ToVerse(Book, Chap, LineVerse[l])) > 0 then Put(3, 3 + i, aMark, #4);
      end;
      s[0] := Chr(LineLen[l]);
      Move(Txt^[LineOfs[l]], s[1], LineLen[l]);
      Put(TEXT_X, 3 + i, a, s);
    end;
  end;
  s := ' versículo ' + Num(Verse) + ' de ' + Num(count) + ' ';
  Put(78 - Length(s), 24, aFrame, s);
  Thumb(80, 3, PAGE, Top - 1, Lines, PAGE);
  Keys('~' + #24#25 + '~ Versículo ~' + #27#26 + '~ Capítulo ~F2~ Livros ~F3~ Busca ' +
       '~F4~ Marcas ~F5~ Marca ~F6~ Ir ~Esc~ Volta');
end;

{ capitulo vizinho, tambem no outro livro; False na ponta da Biblia }
function Turn(D: Integer): Boolean;
begin
  Turn := True;
  if D > 0 then
  begin
    if Chap < BookChaps[Book] then Inc(Chap)
    else if Book < TotalBooks then
    begin
      Inc(Book);
      Chap := 1;
    end
    else Turn := False;
  end
  else if Chap > 1 then Dec(Chap)
  else if Book > 1 then
  begin
    Dec(Book);
    Chap := BookChaps[Book];
  end
  else Turn := False;
end;

{ pergunta uma referencia; True se mudou de lugar }
function GoTo_: Boolean;
var
  k, c, n: Integer;
  b: Byte;
  s, err: String;
begin
  GoTo_ := False;
  s := '';
  err := '';
  PushScreen;
  repeat
    Box(20, 9, 40, 7, 'Ir para');
    Put(23, 11, aInput, Pad(s, 34));
    if err <> '' then Put(23, 13, aBarKey, Pad(err, 35))
    else Put(23, 13, aBox, 'Exemplos: 16   3 16   jo 3 16');
    Cursor(23 + Length(s), 11);
    Show;
    k := GetKey;
    if k = K_ENTER then
    begin
      if s = '' then k := K_ESC
      else
      begin
        b := Book;
        c := Chap;
        n := Verse;
        err := ParseRef(s, b, c, n, True);
        if err = '' then
        begin
          Book := b;
          Chap := c;
          Verse := n;
          GoTo_ := True;
          k := K_ESC;
        end;
      end;
    end
    else if EditKey(k, s, 33) then err := '';
  until k = K_ESC;
  PopScreen;
end;

procedure Reader;
var
  k, i, count: Integer;
  oldBook: Byte;
  oldChap: Integer;
  atEnd, ok: Boolean;
begin
  oldBook := 0;
  oldChap := 0;
  atEnd := False;
  while State = stRead do
  begin
    if (Book <> oldBook) or (Chap <> oldChap) then
    begin
      ok := LoadChapter;
      if not ok then
      begin
        Fill(1, 1, 80, 25, aText, ' ');
        Tell('Erro', 'Não consegui ler este capítulo em ACF.DAT.',
             'O arquivo pode estar cortado ou o disco, com defeito.', 'Copie de novo os arquivos ACF.*.');
        State := stHome;
        Exit;
      end;
      oldBook := Book;
      oldChap := Chap;
      count := ChapCount[BookBase[Book] + Chap - 1];
      if Verse > count then Verse := count;
      if atEnd then Verse := count;
      Top := FirstLine(Verse);
      atEnd := False;
    end;
    ShowVerse;
    LastPos := ToVerse(Book, Chap, Verse);
    DrawChapter;
    Cursor(1, 0);
    Show;
    k := GetKey;
    if (k = Ord('q')) or (k = Ord('Q')) then k := K_ALTX;
    case k of
      K_UP:
        if Verse > 1 then Dec(Verse)
        else if Turn(-1) then atEnd := True;
      K_DOWN:
        if Verse < count then Inc(Verse)
        else if Turn(1) then Verse := 1;
      K_PGDN, Ord(' '):
        if Top + PAGE > Lines then
        begin
          if Turn(1) then Verse := 1 else Verse := count;
        end
        else
        begin
          { a proxima tela comeca no versiculo que ficou cortado, ou no seguinte }
          i := Top + PAGE;
          if (LineVerse[i] = LineVerse[i - 1]) and (FirstLine(LineVerse[i]) > Top) then i := FirstLine(LineVerse[i]);
          Verse := LineVerse[i];
          Top := i;
        end;
      K_PGUP:
        if Top = 1 then
        begin
          if Verse > 1 then Verse := 1
          else if Turn(-1) then atEnd := True;
        end
        else
        begin
          Top := Top - PAGE;
          if Top < 1 then Top := 1;
          if (Top > 1) and (LineVerse[Top - 1] = LineVerse[Top]) then
            while (Top < Lines) and (LineVerse[Top - 1] = LineVerse[Top]) do Inc(Top);
          Verse := LineVerse[Top];
        end;
      K_LEFT: if Turn(-1) then Verse := 1;
      K_RIGHT: if Turn(1) then Verse := 1;
      K_HOME: Verse := 1;
      K_END: Verse := count;
      K_F5, Ord('m'), Ord('M'): ToggleMark(LastPos);
      K_F6, Ord('g'), Ord('G'): if GoTo_ then oldBook := 0;
      K_ESC, Ord('b'), Ord('B'): State := ReadBack;
    else
      if CommonKey(k) then ;
    end;
  end;
end;

{ ---- listas de versiculos: resultados e marcadores ---- }

{ True se em S, na posicao I, comeca uma das palavras buscadas; L = tamanho da palavra }
function HitAt(var S: String; I: Integer; var L: Integer): Boolean;
var
  j, n: Integer;
  w: String;
begin
  HitAt := False;
  if (I > 1) and WordChar(S[I - 1]) or not WordChar(S[I]) then Exit;
  j := I;
  while (j <= Length(S)) and WordChar(S[j]) do Inc(j);
  L := j - I;
  w := Fold(Copy(S, I, L));
  for n := 1 to NWords do
    if (w = Words[n]) or WordPrefix[n] and (Copy(w, 1, Length(Words[n])) = Words[n]) then HitAt := True;
end;

{ um versiculo em duas linhas; Found = destaca as palavras da busca }
procedure DrawItem(Y: Integer; V: LongInt; Sel, Found: Boolean);
const
  X = 26;
  W = 52;
var
  s: String;
  a, h, n: Byte;
  from, i, l, brk, row: Integer;
  len: Word;
begin
  a := aText;
  h := aHit;
  n := aNum;
  if Sel then
  begin
    a := aSel;
    h := aSelHit;
    n := aSelNum;
    Fill(3, Y, 76, 2, a, ' ');
  end;
  Put(4, Y, n, RefName(V));
  if not ReadVerses(V, 1) then
  begin
    Put(X, Y, a, '(não consegui ler ACF.DAT)');
    Exit;
  end;
  { comeca perto da primeira palavra achada }
  from := 0;
  len := VLen[1];
  if Found and (len > 2 * W) then
  begin
    i := 0;
    l := 0;
    while (i < len) and (l = 0) do
    begin
      s[0] := Chr(Min(len - i, 26));
      Move(Txt^[VPos[1] + i], s[1], Length(s));
      if ((i = 0) or not WordChar(Txt^[VPos[1] + i - 1])) and HitAt(s, 1, brk) then l := 1
      else Inc(i);
    end;
    if (l = 1) and (i > W) then
    begin
      from := i - 30;
      while (from > 0) and (Txt^[VPos[1] + from - 1] <> ' ') do Dec(from);
      if len - from < W + 20 then
      begin
        from := len - W - 20;
        while (from > 0) and (Txt^[VPos[1] + from - 1] <> ' ') do Dec(from);
      end;
    end;
  end;
  for row := 0 to 1 do
  begin
    s := '';
    l := W;
    if (row = 0) and (from > 0) then
    begin
      s := '...';
      l := W - 3;
    end;
    brk := Min(len - from, l);
    if brk < len - from then
    begin
      if row = 1 then Dec(brk, 3);
      while (brk > 1) and (Txt^[VPos[1] + from + brk] <> ' ') do Dec(brk);
    end;
    if brk > 0 then
    begin
      i := Length(s);
      s[0] := Chr(i + brk);
      Move(Txt^[VPos[1] + from], s[i + 1], brk);
    end;
    from := from + brk;
    while (from < len) and (Txt^[VPos[1] + from] = ' ') do Inc(from);
    if (row = 1) and (from < len) then s := s + '...';
    Put(X, Y + row, a, s);
    if Found then
      for i := 1 to Length(s) do
        if HitAt(s, i, brk) then Put(X + i - 1, Y + row, h, Copy(s, i, brk));
  end;
end;

const
  ITEMS = 10;                     { versiculos por pagina }

{ teclas de movimento numa lista de Total itens }
procedure MoveIn(K: Integer; Total: LongInt; var Sel, First: LongInt);
begin
  case K of
    K_UP: Dec(Sel);
    K_DOWN: Inc(Sel);
    K_PGUP: Dec(Sel, ITEMS);
    K_PGDN: Inc(Sel, ITEMS);
    K_HOME: Sel := 0;
    K_END: Sel := Total - 1;
  end;
  if Sel > Total - 1 then Sel := Total - 1;
  if Sel < 0 then Sel := 0;
  if (K = K_PGUP) or (K = K_PGDN) then First := Sel - Sel mod ITEMS;
  if Sel < First then First := Sel;
  if Sel > First + ITEMS - 1 then First := Sel - ITEMS + 1;
  if First > Total - 1 then First := 0;
end;

{ Desenha a pagina, ou so os dois itens que mudaram: ler dez versiculos do disco e lento num XT. }
var
  Item: array[0..ITEMS - 1] of LongInt;
  ListTop, ListSel: LongInt;

procedure DrawList(Total, Sel, First: LongInt; Found: Boolean; Title: String);
var
  i, a, b: Integer;
begin
  if First <> ListTop then
  begin
    Frame(1, 2, 80, 23, aFrame, DBL, Title);
    for i := 0 to ITEMS - 1 do
      if First + i < Total then
      begin
        if not Found then Item[i] := Marks[First + i + 1]
        else if i = 0 then Item[0] := NthHit(First)
        else Item[i] := NextHit(Item[i - 1]);
        DrawItem(3 + i * 2, Item[i], First + i = Sel, Found);
      end;
    Thumb(80, 3, 21, First, Total, ITEMS);
  end
  else if Sel <> ListSel then
  begin
    a := ListSel - First;
    b := Sel - First;
    Fill(3, 3 + a * 2, 76, 2, aText, ' ');
    DrawItem(3 + a * 2, Item[a], False, Found);
    DrawItem(3 + b * 2, Item[b], True, Found);
  end;
  ListTop := First;
  ListSel := Sel;
end;

procedure ListKeys(S: String);
begin
  Keys('~' + #24#25 + '~ Escolhe  ~PgUp PgDn~ Página  ~Enter~ Lê  ' + S + '~Esc~ Volta');
end;

procedure Results;
var
  k: Integer;
begin
  ListTop := -1;
  while State = stResults do
  begin
    TopBar(Num(HitSel + 1) + ' de ' + Num(HitCount));
    DrawList(HitCount, HitSel, HitTop, True, 'Busca: ' + Query);
    ListKeys('~F3~ Outra busca  ');
    Cursor(1, 0);
    Show;
    k := GetKey;
    case k of
      K_ENTER: OpenAt(Item[HitSel - HitTop], stResults);
      K_ESC, Ord('b'), Ord('B'): State := stSearch;
      Ord('q'), Ord('Q'): if ConfirmQuit then State := stQuit;
    else
      if not CommonKey(k) then MoveIn(k, HitCount, HitSel, HitTop);
    end;
  end;
end;

procedure Bookmarks;
var
  k, i: Integer;
begin
  ListTop := -1;
  while State = stMarks do
  begin
    MoveIn(0, NMarks, MarkSel, MarkTop);
    if NMarks > 0 then TopBar(Num(MarkSel + 1) + ' de ' + Num(NMarks)) else TopBar('Marcadores');
    DrawList(NMarks, MarkSel, MarkTop, False, 'Marcadores');
    if NMarks = 0 then
    begin
      Put(28, 11, aTitle, 'Ainda não há marcadores.');
      Put(21, 13, aText, 'Na leitura, F5 ou M marca o versículo.');
      Keys('~F1~ Ajuda  ~F2~ Livros  ~Esc~ Volta');
    end
    else ListKeys('~Del~ Apaga  ');
    Cursor(1, 0);
    Show;
    k := GetKey;
    case k of
      K_ENTER: if NMarks > 0 then OpenAt(Marks[MarkSel + 1], stMarks);
      K_DEL:
        if NMarks > 0 then
        begin
          i := Ask('Apagar', 'Apagar o marcador de ' + RefName(Marks[MarkSel + 1]) + '?', '', 'S = sim    N = não');
          if (i = Ord('s')) or (i = Ord('S')) or (i = K_ENTER) then
          begin
            RemoveMark(MarkSel + 1);
            ListTop := -1;
            SaveMarks;
          end;
        end;
      K_ESC, Ord('b'), Ord('B'): State := stHome;
      Ord('q'), Ord('Q'): if ConfirmQuit then State := stQuit;
    else
      if not CommonKey(k) then MoveIn(k, NMarks, MarkSel, MarkTop);
    end;
  end;
end;

{ ---- tela de busca ---- }

procedure Search;
const
  ROWS = 14;
  MAXW = 42;
var
  list: array[0..MAXW - 1] of Str24;
  cnt: array[0..MAXW - 1] of Word;
  n, sel, k: Integer;
  last: Str24;
  stale, ok: Boolean;
  q: String;

  { palavra que esta sendo digitada: o fim da linha }
  function Tail: Str24;
  var
    j: Integer;
  begin
    j := Length(Query);
    while (j > 0) and WordChar(Query[j]) do Dec(j);
    Tail := Fold(Copy(Query, j + 1, 24));
  end;

  procedure Suggest;
  begin
    n := 0;
    last := Tail;
    if last = '' then Exit;
    ok := FindEntry(last);
    while ok and (n < MAXW) and (Copy(EntWord, 1, Length(last)) = last) do
    begin
      list[n] := EntWord;
      cnt[n] := EntCount;
      Inc(n);
      ok := NextEntry;
    end;
  end;

  procedure Draw;
  var
    i, x: Integer;
  begin
    TopBar('Buscar');
    Frame(1, 2, 80, 23, aFrame, DBL, 'Buscar');
    Put(4, 4, aTitle, 'Palavras:');
    Put(14, 4, aInput, Pad(' ' + Query, 53));
    if n > 0 then Put(4, 6, aNum, 'Palavras que começam assim, com o total de versículos:');
    for i := 0 to n - 1 do
    begin
      x := 4 + i div ROWS * 25;
      if i = sel then Put(x - 1, 8 + i mod ROWS, aSel, Pad(' ' + list[i], 18) + ' ' + Pad(Num(cnt[i]), 5))
      else
      begin
        Put(x, 8 + i mod ROWS, aText, list[i]);
        Put(x + 18, 8 + i mod ROWS, aDim, Num(cnt[i]));
      end;
    end;
    if (n = 0) and (Query = '') then
    begin
      Put(4, 7, aText, 'Digite uma ou mais palavras. O versículo precisa ter todas.');
      Put(4, 9, aText, 'Maiúsculas e acentos não fazem diferença: coracao acha "coração".');
      Put(4, 11, aText, 'A última palavra pode ficar pela metade. Nas outras, use *:');
      Put(4, 13, aNum, '  amor deus');
      Put(4, 14, aNum, '  bem* paz');
    end
    else if (n = 0) and (last <> '') and not stale then
      Put(4, 7, aText, 'Nenhuma palavra da Bíblia começa assim.');
    Keys('~Enter~ Busca  ~' + #24#25 + '~ Escolhe palavra da lista  ~F1~ Ajuda  ~Esc~ Volta');
    if sel < 0 then Cursor(15 + Length(Query), 4) else Cursor(1, 0);
    Show;
  end;

begin
  if not HasSearch then
  begin
    Fill(1, 1, 80, 25, aText, ' ');
    Tell('Buscar', 'A busca precisa do arquivo ACF.BUS, que falta', 'ou não combina com os outros ACF.*.',
         'Copie-o para a pasta do programa.');
    State := stHome;
    Exit;
  end;
  n := 0;
  sel := -1;
  last := '';
  stale := True;
  while State = stSearch do
  begin
    { em disco lento, so procura sugestoes quando nao ha tecla esperando }
    if stale and not KeyWaiting then
    begin
      Suggest;
      stale := False;
    end;
    Draw;
    k := GetKey;
    q := Query;
    case k of
      K_DOWN: if sel < n - 1 then Inc(sel);
      K_UP: if sel >= 0 then Dec(sel);
      K_RIGHT: if (sel >= 0) and (sel + ROWS < n) then Inc(sel, ROWS);
      K_LEFT: if sel >= ROWS then Dec(sel, ROWS);
      K_ESC:
        if sel >= 0 then sel := -1
        else if Query <> '' then
        begin
          Query := '';
          stale := True;
        end
        else State := stHome;
      K_ENTER:
        if sel >= 0 then
        begin
          { troca o que foi digitado pela palavra da lista }
          Dec(q[0], Length(last));
          if Length(q) + Length(list[sel]) <= 50 then Query := q + list[sel];
          sel := -1;
          stale := True;
        end
        else
        begin
          SplitQuery;
          if NWords > 0 then
          begin
            Put(14, 4, aInput, Pad(' ' + Query, 43) + 'Buscando  ');
            Show;
            if not RunSearch then
              Tell('Erro', 'Não consegui ler ACF.BUS.', 'O arquivo pode estar cortado.', '')
            else if HitCount = 0 then
              Tell('Buscar', 'Nenhum versículo tem todas essas palavras.', '', '')
            else State := stResults;
          end;
        end;
      K_F3: ;
    else
      if (k < 256) and EditKey(k, q, 50) then
      begin
        Query := q;
        sel := -1;
        stale := True;
      end
      else if CommonKey(k) then ;
    end;
  end;
end;

{ ---- programa ---- }

procedure ShowSwitches;
begin
  WriteLn('Biblia Sagrada (Almeida Corrigida Fiel) ', VERSION, ' - (C) Eliel 2026');
  WriteLn;
  WriteLn('BIBLIA [referencia] [opcoes]');
  WriteLn;
  WriteLn('  BIBLIA jo 3 16   abre direto em Joao 3:16');
  WriteLn('  /437   tela sem a pagina 850: mostra a letra mais parecida');
  WriteLn('  /850   a tela ja tem a pagina 850: usa as letras dela');
  WriteLn('  /M     sem cores');
  WriteLn('  /T     confere os arquivos e sai');
end;

{ confere cada versiculo; codigo de saida 1 se algo estiver errado }
procedure SelfTest;
var
  i: Integer;
  v: LongInt;
begin
  v := 0;
  for i := 1 to TotalChaps do
  begin
    if not ReadVerses(ChapStart[i], ChapCount[i]) then
      Fatal('erro em ' + RefName(ChapStart[i]) + ': ACF.DAT ou ACF.IDX está estragado.');
    v := v + ChapCount[i];
  end;
  WriteLn('Livros: ', TotalBooks, '  Capitulos: ', TotalChaps, '  Versiculos: ', v);
  if not HasSearch then Fatal('ACF.BUS falta ou nao combina com os outros arquivos.');
  Query := 'amor deus';
  SplitQuery;
  if not RunSearch then Fatal('erro lendo ACF.BUS.');
  WriteLn('Busca "amor deus": ', HitCount, ' versiculos');
  WriteLn('Tudo certo.');
end;

var
  i: Integer;
  arg, ref, err: String;

begin
  VideoOn := False;
  SwPlain := False;
  Sw850 := False;
  SwMono := False;
  SwTest := False;
  SwHelp := False;
  Mono := False;
  OldExit := ExitProc;
  ExitProc := @Finish;

  Dir := ParamStr(0);
  while (Dir <> '') and not (Dir[Length(Dir)] in ['\', ':']) do Dec(Dir[0]);
  ref := '';
  for i := 1 to ParamCount do
  begin
    arg := ParamStr(i);
    if arg[1] in ['/', '-'] then
    begin
      err := Fold(Copy(arg, 2, 10));
      if err = 'T' then SwTest := True
      else if err = 'M' then SwMono := True
      else if err = '437' then SwPlain := True
      else if err = '850' then Sw850 := True
      else SwHelp := True;
    end
    else ref := ref + arg + ' ';
  end;
  if SwHelp then
  begin
    ShowSwitches;
    Halt(0);
  end;

  if MemAvail < SizeOf(TText) + 2 * SizeOf(TBits) + SizeOf(TCells) + 64 then
    Fatal('falta memória. Feche outros programas residentes e tente de novo.');
  New(Txt);
  New(Hits);
  New(Work);
  New(Under);
  for i := 0 to 255 do Pop[i] := BitCount(i);
  LoadMeta;
  OpenData;
  if SwTest then
  begin
    SelfTest;
    Halt(0);
  end;
  LoadState;
  SetCBreak(False);

  Book := 1;
  Chap := 1;
  Verse := 1;
  Top := 1;
  HomeSel := 0;
  Query := '';
  MarkSel := 0;
  MarkTop := 0;
  SaveWarned := False;
  State := stHome;
  if LastPos >= 0 then FromVerse(LastPos, Book, Chap, Verse);
  if ref <> '' then
  begin
    err := ParseRef(ref, Book, Chap, Verse, False);
    if err <> '' then Fatal(err);
    State := stRead;
    ReadBack := stHome;
  end;

  StartVideo;
  while State <> stQuit do
    case State of
      stHome: Home;
      stBooks: Books;
      stRead: Reader;
      stSearch: Search;
      stResults: Results;
      stMarks: Bookmarks;
    end;
  if (LastPos >= 0) or (NMarks > 0) then
    if not SaveState then SaveMarks;
end.
