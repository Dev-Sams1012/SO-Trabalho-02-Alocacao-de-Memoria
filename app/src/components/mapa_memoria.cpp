#include "components/mapa_memoria.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <initializer_list>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>

#include "paleta.hpp"

using namespace ftxui;

namespace {

// ---------------------------------------------------------------------------
// Linhas montadas célula a célula (marcadores, régua e escala). Cada célula é
// um caractere da tela, então dá para posicionar textos numa coluna exata.

struct Celula {
  std::string glifo{" "};
  Color cor{Color::Default};
  bool negrito{false};
};

using Linha = std::vector<Celula>;

// Separa um texto UTF-8 em caracteres (todos os usados aqui ocupam 1 coluna).
std::vector<std::string> separar_glifos(std::string_view texto) {
  std::vector<std::string> glifos;
  for (std::size_t i = 0; i < texto.size();) {
    const auto byte = static_cast<unsigned char>(texto[i]);
    const std::size_t n = byte < 0x80   ? 1
                          : byte < 0xE0 ? 2
                          : byte < 0xF0 ? 3
                                        : 4;
    glifos.emplace_back(texto.substr(i, n));
    i += n;
  }
  return glifos;
}

int largura_texto(std::string_view texto) {
  return static_cast<int>(separar_glifos(texto).size());
}

// true se [coluna - folga, coluna + n + folga) está dentro da linha e vazio.
bool cabe_em(const Linha &linha, int coluna, int n, int folga = 0) {
  const int largura = static_cast<int>(linha.size());
  if (coluna < 0 || coluna + n > largura)
    return false;

  for (int c = std::max(0, coluna - folga);
       c < std::min(largura, coluna + n + folga); ++c)
    if (linha[c].glifo != " ")
      return false;

  return true;
}

void escrever(Linha &linha, int coluna, std::string_view texto, Color cor,
              bool negrito = false) {
  for (const std::string &glifo : separar_glifos(texto)) {
    if (coluna >= 0 && coluna < static_cast<int>(linha.size()))
      linha[coluna] = Celula{glifo, cor, negrito};
    ++coluna;
  }
}

// Junta células vizinhas de mesmo estilo num único text().
Element renderizar_linha(const Linha &linha) {
  Elements partes;
  std::size_t i = 0;
  while (i < linha.size()) {
    std::string trecho;
    const Celula &modelo = linha[i];
    while (i < linha.size() && linha[i].cor == modelo.cor &&
           linha[i].negrito == modelo.negrito) {
      trecho += linha[i].glifo;
      ++i;
    }

    Element parte = text(trecho) | color(modelo.cor);
    if (modelo.negrito)
      parte = parte | bold;
    partes.push_back(parte);
  }
  return hbox(std::move(partes));
}

// ---------------------------------------------------------------------------
// Geometria: em que coluna cada bloco começa e onde fica cada endereço.

struct Geometria {
  std::vector<int> larguras;
  std::vector<int> colunas_inicio;
  int largura{0};
};

Geometria calcular_geometria(const QuadroMemoria &quadro, int largura) {
  std::vector<std::size_t> tamanhos;
  for (const BlocoVisual &visual : quadro.blocos)
    tamanhos.push_back(visual.bloco.tamanho);

  Geometria geometria;
  geometria.larguras = distribuir_larguras(tamanhos, largura);
  geometria.largura =
      std::accumulate(geometria.larguras.begin(), geometria.larguras.end(), 0);

  int coluna = 0;
  for (const int w : geometria.larguras) {
    geometria.colunas_inicio.push_back(coluna);
    coluna += w;
  }
  return geometria;
}

// Coluna do endereço, interpolando dentro do bloco que o contém.
int coluna_do_endereco(const QuadroMemoria &quadro, const Geometria &geometria,
                       std::size_t endereco) {
  for (std::size_t i = 0; i < quadro.blocos.size(); ++i) {
    const BlocoMemoria &bloco = quadro.blocos[i].bloco;
    if (endereco < bloco.inicio + bloco.tamanho) {
      const long double fracao =
          static_cast<long double>(endereco - bloco.inicio) / bloco.tamanho;
      const int deslocamento =
          static_cast<int>(fracao * geometria.larguras[i]);
      return std::min(geometria.largura - 1,
                      geometria.colunas_inicio[i] + deslocamento);
    }
  }
  // ponteiro no fim da memória: marca a última coluna
  return std::max(0, geometria.largura - 1);
}

// ---------------------------------------------------------------------------
// Partes do mapa.

// Primeira opção que cabe em `largura` colunas, centralizada; vazio se
// nenhuma couber.
std::string centralizar(std::initializer_list<std::string> opcoes,
                        int largura) {
  // em 1 coluna qualquer texto vira ruído; fica só a cor
  if (largura < 2)
    return std::string(std::max(0, largura), ' ');

  for (const std::string &opcao : opcoes) {
    const int n = largura_texto(opcao);
    if (n <= largura) {
      const int esquerda = (largura - n) / 2;
      return std::string(esquerda, ' ') + opcao +
             std::string(largura - n - esquerda, ' ');
    }
  }
  return std::string(std::max(0, largura), ' ');
}

Element desenhar_bloco(const BlocoVisual &visual, std::size_t posicao,
                       int largura) {
  const BlocoMemoria &bloco = visual.bloco;
  const CoresBloco cores = cores_do_bloco(visual, posicao);

  const std::string inicio = std::format("@{}", bloco.inicio);
  const std::string tamanho = std::format("{}B", bloco.tamanho);

  std::string primeira;
  if (bloco.esta_alocado)
    primeira = centralizar(
        {std::format("#{}", bloco.id), std::to_string(bloco.id)}, largura);
  else
    primeira = centralizar({"livre", "·"}, largura);

  Element elemento =
      vbox({
          text(primeira) | bold,
          text(centralizar({inicio}, largura)),
          text(centralizar({tamanho, std::to_string(bloco.tamanho)}, largura)),
      }) |
      size(WIDTH, EQUAL, largura) | bgcolor(cores.fundo) | color(cores.texto);

  return elemento;
}

Element desenhar_barra(const QuadroMemoria &quadro,
                       const Geometria &geometria) {
  Elements blocos;
  for (std::size_t i = 0; i < quadro.blocos.size(); ++i)
    if (geometria.larguras[i] > 0)
      blocos.push_back(
          desenhar_bloco(quadro.blocos[i], i, geometria.larguras[i]));
  return hbox(std::move(blocos));
}

// Ordem em que a busca do alloc examinou os buracos ("1º", "2º", ...).
std::optional<Linha> linha_ordem_exame(const QuadroMemoria &quadro,
                                       const Geometria &geometria) {
  Linha linha(geometria.largura);
  bool algum = false;

  for (std::size_t i = 0; i < quadro.blocos.size(); ++i) {
    const BlocoVisual &visual = quadro.blocos[i];
    if (!visual.ordem_exame || geometria.larguras[i] == 0)
      continue;

    const int largura = geometria.larguras[i];
    const std::string completo = std::format("{}º", *visual.ordem_exame);
    const std::string texto = largura_texto(completo) <= largura
                                  ? completo
                                  : std::to_string(*visual.ordem_exame);
    const int largura_rotulo = largura_texto(texto);
    if (largura_rotulo > largura)
      continue;

    algum = true;
    const int coluna =
        geometria.colunas_inicio[i] + (largura - largura_rotulo) / 2;
    escrever(linha, coluna, texto, cor_do_destaque(visual.destaque), true);
  }

  return algum ? std::optional{linha} : std::nullopt;
}

Linha linha_ponteiro(const QuadroMemoria &quadro, const Geometria &geometria) {
  Linha linha(geometria.largura);
  const std::size_t ponteiro = *quadro.ponteiro_next_fit;
  const int coluna = coluna_do_endereco(quadro, geometria, ponteiro);
  const Color cor = Color::Orange1;

  escrever(linha, coluna, "▼", cor, true);

  const std::string rotulo = std::format("Next Fit @{}", ponteiro);
  const int n = largura_texto(rotulo);
  if (coluna + 2 + n <= geometria.largura)
    escrever(linha, coluna + 2, rotulo, cor);
  else if (coluna - 1 - n >= 0)
    escrever(linha, coluna - 1 - n, rotulo, cor);

  return linha;
}

// Régua com marcas nas divisas dos blocos e, abaixo, os endereços.
Element desenhar_escala(const QuadroMemoria &quadro,
                        const Geometria &geometria) {
  const Color cor_regua = Color::Grey50;
  const Color cor_endereco = Color::Grey70;

  Linha regua(geometria.largura, Celula{"─", cor_regua});
  Linha enderecos(geometria.largura);

  for (std::size_t i = 0; i < geometria.colunas_inicio.size(); ++i)
    if (geometria.larguras[i] > 0)
      escrever(regua, geometria.colunas_inicio[i], "┬", cor_regua);
  escrever(regua, geometria.largura - 1, "┐", cor_regua);

  // extremos primeiro: 0 e o tamanho total sempre aparecem
  escrever(enderecos, 0, "0", cor_endereco);
  const std::string fim = std::to_string(quadro.tamanho_total);
  const int coluna_fim = geometria.largura - largura_texto(fim);
  if (cabe_em(enderecos, coluna_fim, largura_texto(fim), 1))
    escrever(enderecos, coluna_fim, fim, cor_endereco);

  // demais divisas, se houver espaço (com um espaço de folga entre números)
  for (std::size_t i = 1; i < quadro.blocos.size(); ++i) {
    if (geometria.larguras[i] == 0)
      continue;
    const std::string endereco = std::to_string(quadro.blocos[i].bloco.inicio);
    const int coluna = geometria.colunas_inicio[i];
    if (cabe_em(enderecos, coluna, largura_texto(endereco), 1))
      escrever(enderecos, coluna, endereco, cor_endereco);
  }

  return vbox({renderizar_linha(regua), renderizar_linha(enderecos)});
}

Element amostra(Color fundo, std::string_view rotulo) {
  return hbox({text("  ") | bgcolor(fundo), text(" "),
               text(std::string(rotulo)), text("  ")});
}

} // namespace

std::vector<int> distribuir_larguras(const std::vector<std::size_t> &tamanhos,
                                     int largura) {
  const std::size_t n = tamanhos.size();
  const std::size_t total =
      std::accumulate(tamanhos.begin(), tamanhos.end(), std::size_t{0});

  if (n == 0 || total == 0 || largura <= 0)
    return std::vector<int>(n, 0);

  // com mais blocos que colunas não dá para garantir 1 coluna a cada um:
  // a divisão fica só proporcional e blocos muito pequenos somem do mapa
  const int minimo = static_cast<int>(n) <= largura ? 1 : 0;

  std::vector<double> ideais(n);
  std::vector<int> larguras(n);
  int soma = 0;

  for (std::size_t i = 0; i < n; ++i) {
    ideais[i] = static_cast<double>(tamanhos[i]) * largura / total;
    larguras[i] = std::max(minimo, static_cast<int>(std::floor(ideais[i])));
    soma += larguras[i];
  }

  // sobrou coluna: vai para quem ficou mais abaixo do ideal (maior resto)
  while (soma < largura) {
    std::size_t melhor = 0;
    for (std::size_t i = 1; i < n; ++i)
      if (ideais[i] - larguras[i] > ideais[melhor] - larguras[melhor])
        melhor = i;
    ++larguras[melhor];
    ++soma;
  }

  // faltou coluna (por causa do mínimo de 1): tira de quem passou mais do
  // ideal, sem deixar ninguém abaixo do mínimo
  while (soma > largura) {
    std::size_t pior = n;
    for (std::size_t i = 0; i < n; ++i)
      if (larguras[i] > minimo &&
          (pior == n ||
           larguras[i] - ideais[i] > larguras[pior] - ideais[pior]))
        pior = i;
    --larguras[pior];
    --soma;
  }

  return larguras;
}

Element desenhar_mapa(const QuadroMemoria &quadro, int largura) {
  Element titulo = text(quadro.titulo) | bold;

  if (quadro.tamanho_total == 0 || quadro.blocos.empty())
    return vbox(
        {titulo, text("memória ainda não inicializada — avance até um init") |
                     dim | center});

  const Geometria geometria = calcular_geometria(quadro, std::max(1, largura));

  const auto ocultos = std::ranges::count(geometria.larguras, 0);
  if (ocultos > 0)
    titulo = hbox(
        {titulo, text(std::format("  (+{} blocos pequenos demais, ver tabela)",
                                  ocultos)) |
                     dim});

  Elements linhas{titulo};

  if (quadro.ponteiro_next_fit)
    linhas.push_back(renderizar_linha(linha_ponteiro(quadro, geometria)));

  if (auto ordem = linha_ordem_exame(quadro, geometria))
    linhas.push_back(renderizar_linha(*ordem));

  linhas.push_back(desenhar_barra(quadro, geometria));
  linhas.push_back(desenhar_escala(quadro, geometria));

  return vbox(std::move(linhas));
}

Element desenhar_legenda(bool exibir_ponteiro_next_fit) {
  const auto cor = [](Destaque destaque) { return cor_do_destaque(destaque); };

  Elements itens{
      amostra(Color::DodgerBlue3, "alocado"),
      amostra(Color::Grey23, "livre"),
      amostra(cor(Destaque::examinado), "examinado"),
      amostra(cor(Destaque::escolhido), "escolhido"),
      amostra(cor(Destaque::novo), "novo"),
      amostra(cor(Destaque::liberado), "liberado"),
      amostra(cor(Destaque::coalescido), "coalescido"),
      amostra(cor(Destaque::movido), "movido"),
  };

  if (exibir_ponteiro_next_fit)
    itens.push_back(hbox({text("▼") | color(Color::Orange1) | bold,
                          text(" ponteiro Next Fit")}));

  // flexbox quebra a legenda em mais linhas se o terminal for estreito
  return flexbox(std::move(itens));
}
