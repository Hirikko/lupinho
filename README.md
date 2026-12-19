# 🎮 Lupinho
### Criado por: [Juneira](https://github.com/juneira)
**Lupinho** é um Simulador para o Console Brasileiro **Lupi**.  
Funciona diretamente no seu navegador usando WebAssembly, permitindo que crie e jogue jogos usando API de programação Lua.

### 🕹️ [Teste a Demo](https://lupinho.juneira.com/)

> O jogo de demonstração é ["caio-pernocas"](https://github.com/lupi-org-br/caio-pernocas).  
> Use as teclas W, A, S, D para mover e K como botão de ação. Você também pode usar um Controle.
### Simulador Vs Emulador 
É importante entender a diferença entre estes dois termos para saber exatamente como o Lupinho funciona:
### **Emulador**:  
  > Tenta recriar o hardware original de forma fiel e em nível de baixo nível (processador, memória, chips gráficos, etc.).  
  O objetivo é rodar o software original feito para aquela máquina física exata, processando instrução por instrução da CPU original.
### **Simulador**:  
  > Recria o comportamento e o ambiente de execução de um sistema, muitas vezes em um nível mais abstrato ou moderno, sem a necessidade de replicar o hardware original fisicamente.  
   No caso do Lupinho, ele simula o console Lupi diretamente sobre tecnologias modernas (como WebAssembly e Raylib), focando em rodar jogos criados especificamente para essa API, e não em rodar ROMs de um hardware físico pré-existente.  
    
Você pode ter mais informações sobre os **Limites** nesta Issue: [**LIMITAÇÕES**](https://github.com/lupi-org-br/lupinho/issues/12)  

## ✨ Recursos

- 🌐 **Funciona no navegador** — Roda em WebAssembly, necessário poucas instalações e configurações
- 📜 **Scripts em Lua5.5.1** — Escreva seus jogos em Lua de forma simples e fácil de aprender
- 🎨 **Gráficos 2D** — Desenhe texto, linhas, retângulos, círculos e triângulos
- 🖼️ **Sprites e Tiles** — Carregue e desenhe spritesheets com suporte a inversão (flip)
- 🗺️ **Sistema de Mapas (Tilemap)** — Desenhe grandes mapas com rolagem de câmera (scrolling)
- 🎮 **Controle e Teclado** — Suporte de entrada tanto para controles quanto para teclado
- 🖱️ **Mouse e texto** — Suporte ao mouse e scroll, readtext e peektext adicionados.
- 🔊 **Áudio Nativo (Furnace)** — Música `.fur` com fade por amostra e volume por canal
- 🧪 **Hardware Limits Debug** — Overlay e watchdog para validar jogos antes do hardware real
- ⚡ **60 FPS** — Jogabilidade fluida a 60 quadros por segundo
- 🔧 **Feito em Raylib** — Construído sobre a leve biblioteca gráfica Raylib

- 👾 **Favicon Lupi atualizado**
<img width="428" height="157" alt="image" src="https://github.com/user-attachments/assets/dcb6ea9c-6731-4e51-96dc-d958d7b718cb" />

## 🕹️ Player Web (Lupinho Player)
O Lupinho agora conta com um player web completo e moderno, projetado para oferecer a melhor experiência possível no navegador:
<img width="1296" height="1308" alt="image" src="https://github.com/user-attachments/assets/54b5677c-1f0f-4b31-8d6c-2bd4efccd898" />

- **Controle Virtual:** Um controle estilo Super Nintendo na tela, mapeado perfeitamente para as teclas do emulador. Funciona com toque (mobile) e clique (desktop).
- **Filtros Visuais:** Alterne entre a nitidez dos pixels (Padrão), suavização bilinear (Suave) e a nostalgia das linhas de varredura (CRT).

Padrão:
<img width="1865" height="1151" alt="image" src="https://github.com/user-attachments/assets/2f27ec42-4783-42e6-bc1d-4db5c4f4a465" />

Suave:
<img width="1865" height="1153" alt="image" src="https://github.com/user-attachments/assets/73c6e634-8ac0-4cdd-9015-88553aa876dc" />

- **Reinício Instantâneo:** O botão "Reiniciar Jogo" reseta a engine e o script Lua na memória sem apagar o jogo carregado.


## 🛠️ Tecnologias Utilizadas

| Componente | Tecnologia |
|------------|------------|
| Linguagem | C99 |
| Compilador | Emscripten (emcc) |
| Gráficos | Raylib |
| Scripting | Lua 5.5.1 |
| Áudio | Furnace Engine |
| Plataforma | WebAssembly |
| Tela | 480×270 px @ 60 FPS |

## 📁 Estrutura do Projeto

```
lupinho/
├── dist/                    # Saída do WebAssembly Compilado
│   ├── game.html            # Estes são os arquivos que você deve copiar para lupinho/site/dist/
│   ├── game.js
│   ├── game.wasm
│   └── game.data
├── site/
|   ├── index.html
│   └── dist/
│       └── .keep            # Cole a Saída do WebAssembly Compilado aqui
├── src/
│   ├── main.c               # Ponto de entrada principal
│   ├── lua_api.c            # Associações (bindings) de Lua para a API ui.*
│   ├── ui.c/h               # Sistema de renderização e buffer de quadro
│   ├── types.h              # Definições de tipos de itens de desenho
│   ├── font.h               # Fonte bitmap embutida
│   ├── Makefile
│   └── libs/
│       ├── lua-web/         # Lua compilado para WebAssembly
│       └── raylib-web/      # Raylib compilado para WebAssembly
├── game-example/            # Diretório de jogo de exemplo
│   ├── game.lua             # Ponto de entrada do jogo
│   ├── palette.lua          # Definição da paleta de cores - Gerado pelo lupi-codec
│   ├── lupi_manifest.txt    # Arquivo de metadados para o Lupi - Gerado pelo lupi-codec
│   ├── img/                 # Sprites bitmap
│   └── map/                 # Dados do mapa de tiles
└── README.md                # Este Leia-me
└── README_en.md             # Leia-me em inglês
```

## 🚀 Primeiros Passos

### Pré-requisitos

- [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) instalado e ativado
- Se usa Windows, recomendo instalar o Ubuntu via WSL (Subsistema Linux para windows) e realizar os procedimentos lá.

### 📥 Como Instalar o Emscripten
Antes de começar, verifique se você possui os pré-requisitos necessários para o seu sistema operacional.

O **Emscripten SDK (`emsdk`)** é a ferramenta oficial que gerencia tudo para você. Ela funciona através de comandos simples no terminal.

#### 1. Baixe o Emscripten

Você pode baixar o `emsdk` usando o **Git** ou pelo site do Github.

> **Dica para iniciantes:** Se você não tem o Git instalado ou prefere não usá-lo, basta ir até a [página do Emscripten no GitHub](https://github.com/emscripten-core/emsdk), clicar no botão verde **"Code"** e selecionar **"Download ZIP"**. Depois, extraia o arquivo ZIP em uma pasta no seu computador e abra o terminal dentro dessa pasta.

Abra o seu terminal na sua home (`/home/$USER/`) ou no local que deseja instalar o Emscripten e execute:
Bash
```
# Baixa o repositório do emsdk
cd /home/$USER/
git clone https://github.com/emscripten-core/emsdk.git

# Se você baixou como zip
unzip emsdk*

# Entra na pasta do emsdk
cd emsdk
```
#### 2. Instale e Ative as Ferramentas

Com a pasta aberta no terminal, execute os comandos abaixo para baixar a versão mais recente dos programas e ativá-la:

Bash
```
# Atualiza para a versão mais recente do emsdk (se você usou o git clone agora pouco, pode pular este)
git pull

# Baixa e instala as ferramentas mais recentes do SDK
./emsdk install latest

# Torna a versão "latest" (mais recente) ativa para o seu usuário (cria o arquivo de configuração)
./emsdk activate latest
```
#### 3. Configure o Ambiente no Terminal
Para que o seu computador saiba onde o Emscripten está, você precisa ativar as variáveis de ambiente no terminal atual:  
  
      `echo 'source "/home/$USER/emsdk/emsdk_env.sh"' >> $HOME/.bash_profile`  
    
> 💡 **Dica de ouro:** Se você não quiser digitar o comando de ativação toda vez que abrir o terminal novo, siga as instruções que aparecem na tela logo após o comando `emsdk activate` para salvá-lo automaticamente no seu sistema! (Passo 3)

#### 🔍 Dicas Úteis
- **Mudou de computador ou de pasta?**  
Se você mover a pasta do Emscripten de lugar (por exemplo, colocando-a em um pendrive para usar em outro computador), basta rodar novamente os comandos de ativação:  
  
`./emsdk activate latest` e `source ./emsdk_env.sh`  
    
- **Atualizações:**  
O comando `git pull` busca a lista atual de versões, mas versões muito recentes podem demorar um pouquinho para aparecer. Se precisar, você pode rodar `./emsdk update-tags` para atualizar a lista diretamente.

- **Desinstalar:**  
Se quiser desinstalar, é só deletar a pasta emsdk inteira.
### Compilando

```bash
cd src

# Versão de desenvolvimento
make web

# Versão de produção (otimizada, sem depuração)
make production

# Versão De Desenvolvimento dos Limites e novas Funções
make debug
```
## Ainda em Desenvolvimento
`make debug` - Esta versão tem o objetivo de adicionar os [Limites](https://github.com/lupi-org-br/lupinho/issues/12) e comandos do Lupi no Lupinho.

Atualmente `Palette.hex` e `Sprites.find` foram adicionados.  
Para ativar os controles do overlay e limitação, adicione isto no seu game.lua ou main.lua:
```
LUPI_HARDWARE_CONSTRAINTS = true           -- true Ativa / false Desativa limitações
LUPI_HARDWARE_DEBUG_OVERLAY = true         -- Controle do overlay
LUPI_HARDWARE_DEBUG_OVERLAY_X = 13         -- Posição Horizontal na tela
LUPI_HARDWARE_DEBUG_OVERLAY_Y = 13         -- Posição Vertical na tela
LUPI_HARDWARE_DEBUG_OVERLAY_ALPHA = 0.45   -- Controle de Transparência
```
### Executando

Após compilar, copie o conteúdo de **`lupinho/dist/`** e cole em **`lupinho/site/dist/`**.  
Então volte a **`lupinho/site/`** e crie um servidor https local nesta past, abaixo temos exemplos de Python e Node.js.

#### Usando Node.js
```bash
cd /site
npx serve
```
#### Usando Python3
```bash
cd /site
python3 -m http.server 8080
```

Em seguida, abra `http://localhost:8080` no seu navegador.

## 📖 API Lua

Os jogos são escritos em Lua.  
Seu script deve definir a função `update()`, que é chamada a cada quadro (60 vezes por segundo).

### `update()`
Chamada a cada quadro. Atualize a lógica do seu jogo e faça os desenhos aqui.

### Sistema de Paleta de Cores

O Lupinho usa um sistema de cores baseado em paleta com 256 cores no formato BGR555 (5 bits por canal, Big Endian).

| Função | Descrição |
|--------|-----------|
| `ui.palset(index, bgr555)` | Define uma cor da paleta no índice especificado (0-255) |
| `Palette.hex(0x000000)` | Você passa um RGB igual do computador (888) e ela procura a cor mais próxima dentro da tabela do jogo  (555 indexado). |

### Funções de Desenho

Todas as funções de desenho usam índices da paleta (0-255) para as cores:

| Função | Descrição |
|--------|-----------|
| `ui.rect(x1, y1, x2, y2, color)` | Desenha o contorno de um retângulo |
| `ui.rectfill(x1, y1, x2, y2, color)` | Desenha um retângulo preenchido |
| `ui.draw_rect(x, y, w, h, filled, color)` | Desenha um retângulo (preenchido ou contorno) |
| `ui.circfill(x, y, radius, color)` | Desenha um círculo preenchido |
| `ui.draw_circle(cx, cy, r, filled, color, border, border_color)` | Desenha um círculo com borda opcional |
| `ui.trisfill(x1, y1, x2, y2, x3, y3, color)` | Desenha um triângulo preenchido |
| `ui.line(x1, y1, x2, y2, color)` | Desenha uma linha |
| `ui.print(text, x, y, color)` | Desenha texto usando a fonte bitmap |

### Funções de Tela

| Função | Descrição |
|--------|-----------|
| `ui.cls(color)` | Limpa a tela com a cor da paleta |
| `ui.camera(x, y)` | Define o deslocamento da câmera; `ui.camera()` reseta |
| `ui.clip(x, y, w, h)` | Define a região de corte (clip); `ui.clip()` reseta |
| `ui.fillp(b1, b2, ...)` | Define o padrão de preenchimento 8x8 (1 byte por linha) |

### Sprites e Tiles

| Função | Descrição |
|--------|-----------|
| `Sprites.find(_hero1)` | Esse find procura o primeiro sprite com aquele nome, em qualquer pasta que ele estiver |
| `ui.spr(sprite_table, x, y, flipped)` | Desenha um sprite |
| `ui.tile(tileset_table, tile_index, x, y)` | Desenha um tile (o bit 10 do índice inverte horizontalmente) |

### Funções de Mapa

| Função | Descrição |
|--------|-----------|
| `ui.map(layer_table, cam_x, cam_y)` | Desenha uma camada do mapa de tiles |

### Funções de Entrada

| Função | Descrição |
|--------|-----------|
| `ui.btn(button, pad)` | Verifica se o botão está pressionado (controle ou teclado) |
| `ui.btnp(button, pad)` | Verifica se o botão acabou de ser pressionado |

Constantes de botões: `UP`, `DOWN`, `LEFT`, `RIGHT`, `BTN_Z`, `BTN_Q`, `BTN_E`, `BTN_F`, `BTN_G`

### Funções Utilitárias

| Função | Descrição |
|--------|-----------|
| `ui.log(message)` | Imprime no console |
| `ui.mid(a, b, c)` | Retorna o valor do meio entre três números |

### Jogo de Exemplo

```lua
-- Defina sua paleta
-- O primeiro índice (cor) sempre será transparente (0x0000).
Palette = {
    [1] = 0x0000,
    [2] = 0x1516,
    [3] = 0x25B4,
    [4] = 0x20A6,
    [5] = 0x1DFD,
    [6] = 0x46FE,
    [7] = 0x7FFF,
    [8] = 0x2532
}

-- Usando Palette.hex:

kCores = {
    preto = Palette.hex(0x000000),
    roxo_claro      = Palette.hex(0x9C63A5),
    roxo_escuro     = Palette.hex(0x392142),
    verde_escuro    = Palette.hex(0x083918),
    verde_claro     = Palette.hex(0x528410),
    fundo_verde     = Palette.hex(0x185A21),
    cinza_claro     = Palette.hex(0xCED6DE),
    vermelho_claro  = Palette.hex(0xAD2121),
    azul_claro      = Palette.hex(0x47f3ff),
    amarelo         = Palette.hex(0xE7CE9C),
    sol             = Palette.hex(0xFF7B73),
}

-- Faz a Contagem e define as cores da paleta
for i = 1, #Palette do
-- Ajusta o índice do Lua (começa em 1) para O índice da API Raylib (começa em 0)
    ui.palset(i - 1, Palette[i])
end

-- Variáveis do jogo
x = 200
t = 0

function update()
    t = t + 0.05
    y = math.sin(t) * 25

    ui.print("Bem-vindo ao Lupi!", 280, 180 + math.floor(y))
    ui.rect(50, 50, 130, 130, 1)
    ui.circfill(200, 100, 20, 3)
    ui.trisfill(20, 250, 100, 250, 55, 350, 4)
    
    -- Exemplo de entrada
    if ui.btnp(BTN_Z) then
        ui.log("Botão Z pressionado!")
    end
end
```

## 🧹 Limpeza
Este comando irá remover os arquivos compilados.
```bash
cd /src
make clean
```

## 🤝 Contribuindo
Encorajamos contribuições!  
No entanto, **por favor, abra uma issue antes de enviar um PR** para que possamos discutir as mudanças.  
As issues podem ser escritas em **português, espanhol ou inglês**.

Junte-se ao nosso Discord!  
### 💬 [Lupi](lupi.api.br/l/discord)

## 📝 Licença

Este projeto é de código aberto.

---
<div align="center">
  
**Feito com ❤️ no Brasil 🇧🇷**  
**Revisado e Atualizado por : [Hiriko](https://github.com/Hirikko) 🩷 e [Felipowsky](https://github.com/felipowsky) 🧡**

</div>
