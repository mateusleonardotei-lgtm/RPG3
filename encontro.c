#include "encontro.h"
#include "dados.h"
#include <stdio.h>
#include <stdlib.h>

//-----------------------------------------------------------------------------------------------
// Função para calcular o peso relativo de uma Frequencia de monstro

static int pesoFrequencia(Frequencia freq)
{
    switch (freq)
    {
    case MUITO_RARO:
        return 1;
    case RARO:
        return 2;
    case INCOMUM:
        return 4;
    case COMUM:
        return 8;
    case MUITO_COMUM:
        return 12;
    default:
        return 0;
    }
}

//-----------------------------------------------------------------------------------------------
// Função para verificar se o contexto do encontro é válido

static int contextoValido(const ContextoEncontro *ctx)
{
    if (!ctx)
    {
        return 0;
    }
    if (ctx->terreno < FLORESTA || ctx->terreno > URBANO)
    {
        return 0;
    }
    if (ctx->periodo != PERIODO_DIA && ctx->periodo != PERIODO_NOITE)
    {
        return 0;
    }
    if (ctx->dificuldade < FACIL || ctx->dificuldade > DIFICIL)
    {
        return 0;
    }
    return 1;
}

//-----------------------------------------------------------------------------------------------
// Função para verificar se a ficha de poder do monstro é válida

static int fichaPoderValida(const Monstro *m)
{
    if (!m || !validaMonstro(m))
    {
        return 0;
    }
    if (m->poderBase <= 0)
    {
        return 0;
    }
    if (m->bonusPorAdicional < 0 || m->limiteGrupoGrande < 0 || m->bonusGrupoGrande < 0)
    {
        return 0;
    }
    if (!validaDado(m->numeroEncontrado) || pesoFrequencia(m->frequencia) <= 0)
    {
        return 0;
    }
    return 1;
}

//-----------------------------------------------------------------------------------------------
// Função para inicializar um encontro vazio

static void inicializaEncontroVazio(Encontro *e)
{
    if (!e)
    {
        return;
    }
    for (int i = 0; i < MAX_ESPECIES_ENCONTRO; i++)
    {
        e->componentes[i].idMonstro = -1;
        e->componentes[i].quantidade = 0;
        e->componentes[i].poderCalculado = 0;
    }
    e->quantidadeEspecies = 0;
    e->quantidadeMonstros = 0;
    e->poderTotal = 0;
}

//-----------------------------------------------------------------------------------------------
// Função para calcular a faixa de poder do encontro com base na dificuldade

void calculaFaixaDificuldade(int poderGrupo, Dificuldade dificuldade, int *minimo, int *maximo)
{
    if (!minimo || !maximo)
    {
        return;
    }
    if (poderGrupo <= 0)
    {
        *minimo = 0;
        *maximo = 0;
        return;
    }

    int pctMin = 90;
    int pctMax = 110;

    switch (dificuldade)
    {
    case FACIL:
        pctMin = 60;
        pctMax = 80;
        break;
    case MEDIA:
        pctMin = 90;
        pctMax = 110;
        break;
    case DIFICIL:
        pctMin = 120;
        pctMax = 150;
        break;
    }

    *minimo = (poderGrupo * pctMin + 99) / 100;
    *maximo = (poderGrupo * pctMax) / 100;
}

//-----------------------------------------------------------------------------------------------
// Função para verificar se um monstro é compatível com o contexto do encontro

int monstroCompativel(const Monstro *m, const ContextoEncontro *contexto) {
    if (!fichaPoderValida(m) || !contextoValido(contexto)) {
        return 0;
    }

    if (!viveNoTerreno(m, contexto->terreno)) {
        return 0;
    }

    Atividade atividadeBuscada = (contexto->periodo == PERIODO_DIA) ? DIURNO : NOTURNO;
    return ativoNoPeriodo(m, atividadeBuscada);
}

//-----------------------------------------------------------------------------------------------
// Função para filtrar candidatos de monstro com base no contexto do encontro

int filtraCandidatos(const Bestiario *b, const ContextoEncontro *contexto, ListaCandidatos *saida)
{
    if (!saida)
    {
        return -1;
    }
    saida->quantidade = 0;

    if (!b || !contextoValido(contexto))
    {
        return -1;
    }

    for (int i = 0; i < b->quantidade && saida->quantidade < MAX_CANDIDATOS; i++)
    {
        const Monstro *m = &b->monstros[i];
        if (monstroCompativel(m, contexto))
        {
            saida->itens[saida->quantidade] = m;
            saida->quantidade++;
        }
    }

    return saida->quantidade;
}

//-----------------------------------------------------------------------------------------------
// Função para calcular o poder individual de um monstro no contexto do encontro

int poderIndividualContextual(const Monstro *m, const ContextoEncontro *contexto)
{
    if (!m || !contextoValido(contexto))
    {
        return 0;
    }

    int modTerreno = 0;
    for (int i = 0; i < m->quantidadeModificadoresTerreno; i++)
    {
        if (m->modificadoresTerreno[i].terreno == contexto->terreno)
        {
            modTerreno = m->modificadoresTerreno[i].modificador;
            break;
        }
    }

    int modPeriodo = (contexto->periodo == PERIODO_DIA) ? m->modDia : m->modNoite;
    int poder = m->poderBase + modTerreno + modPeriodo;

    return (poder < 1) ? 1 : poder;
}

//-----------------------------------------------------------------------------------------------
// Função para calcular o poder de um componente do encontro (espécie + quantidade)

int poderComponente(const Monstro *m, int quantidade, const ContextoEncontro *contexto)
{
    if (!m || quantidade <= 0 || !contextoValido(contexto))
    {
        return 0;
    }

    int pInd = poderIndividualContextual(m, contexto);
    int total = quantidade * pInd + (quantidade - 1) * m->bonusPorAdicional;

    if (m->limiteGrupoGrande > 0 && quantidade >= m->limiteGrupoGrande)
    {
        total += m->bonusGrupoGrande;
    }

    return total;
}

//-----------------------------------------------------------------------------------------------
// Função para calcular o poder total do encontro com base nos componentes

int calculaPoderEncontro(Encontro *e, const Bestiario *b, const ContextoEncontro *contexto)
{
    if (!e || !b || !contextoValido(contexto))
    {
        return -1;
    }

    int somaPoder = 0;
    int somaMonstros = 0;

    for (int i = 0; i < e->quantidadeEspecies; i++)
    {
        const Monstro *m = consultaMonstroPorId(b, e->componentes[i].idMonstro);
        if (!m || e->componentes[i].quantidade <= 0)
        {
            return -1;
        }
        int pComp = poderComponente(m, e->componentes[i].quantidade, contexto);
        e->componentes[i].poderCalculado = pComp;
        somaPoder += pComp;
        somaMonstros += e->componentes[i].quantidade;
    }

    e->quantidadeMonstros = somaMonstros;
    e->poderTotal = somaPoder;
    return somaPoder;
}

//-----------------------------------------------------------------------------------------------
// Função para sortear um monstro ponderado pela frequência

const Monstro *sorteiaMonstroPonderado(const ListaCandidatos *candidatos)
{
    if (!candidatos || candidatos->quantidade <= 0)
    {
        return NULL;
    }

    int somaPesos = 0;
    for (int i = 0; i < candidatos->quantidade; i++)
    {
        somaPesos += pesoFrequencia(candidatos->itens[i]->frequencia);
    }

    if (somaPesos <= 0)
    {
        return NULL;
    }

    int sorteado = rand() % somaPesos;
    int acumulado = 0;

    for (int i = 0; i < candidatos->quantidade; i++)
    {
        acumulado += pesoFrequencia(candidatos->itens[i]->frequencia);
        if (sorteado < acumulado)
        {
            return candidatos->itens[i];
        }
    }

    return candidatos->itens[candidatos->quantidade - 1];
}

//-----------------------------------------------------------------------------------------------
// Função para tentar gerar um encontro com base nos candidatos, contexto e faixa de poder

int tentaGerarEncontro(const Bestiario *b, const ListaCandidatos *candidatos, const ContextoEncontro *contexto, int poderMinimo, int poderMaximo, Encontro *saida)
{
    (void)b;
    if (!candidatos || candidatos->quantidade <= 0 || !contextoValido(contexto) || !saida)
    {
        return 0;
    }
    if (poderMinimo <= 0 || poderMaximo < poderMinimo)
    {
        return 0;
    }

    Encontro temp;
    inicializaEncontroVazio(&temp);

    while (temp.quantidadeEspecies < MAX_ESPECIES_ENCONTRO)
    {
        const Monstro *m = sorteiaMonstroPonderado(candidatos);
        if (!m)
        {
            return 0;
        }

        int qtdRolada = rolaDado(m->numeroEncontrado);
        if (qtdRolada <= 0)
        {
            return 0; /* Quantidade inválida: rejeita sem truncar */
        }

        /* Verifica se a espécie já participa do encontro */
        int indiceExistente = -1;
        for (int i = 0; i < temp.quantidadeEspecies; i++)
        {
            if (temp.componentes[i].idMonstro == m->id)
            {
                indiceExistente = i;
                break;
            }
        }

        if (indiceExistente != -1)
        {
            /* Se só há 1 espécie elegível, incorpora a nova quantidade recalculando bônus;
               caso contrário, evita duplicar componente e busca outra espécie */
            if (candidatos->quantidade > 1)
            {
                continue;
            }
            int novaQtd = temp.componentes[indiceExistente].quantidade + qtdRolada;
            if (temp.quantidadeMonstros + qtdRolada > MAX_MONSTROS_ENCONTRO)
            {
                return 0;
            }
            int novoPoderComp = poderComponente(m, novaQtd, contexto);
            int deltaPoder = novoPoderComp - temp.componentes[indiceExistente].poderCalculado;
            if (temp.poderTotal + deltaPoder > poderMaximo)
            {
                return 0;
            }
            temp.componentes[indiceExistente].quantidade = novaQtd;
            temp.componentes[indiceExistente].poderCalculado = novoPoderComp;
            temp.quantidadeMonstros += qtdRolada;
            temp.poderTotal += deltaPoder;
        }
        else
        {
            if (temp.quantidadeMonstros + qtdRolada > MAX_MONSTROS_ENCONTRO)
            {
                return 0; /* Limite estrutural ultrapassado */
            }
            int pComp = poderComponente(m, qtdRolada, contexto);
            if (temp.poderTotal + pComp > poderMaximo)
            {
                return 0; /* Ultrapassou o teto da faixa */
            }

            int idx = temp.quantidadeEspecies;
            temp.componentes[idx].idMonstro = m->id;
            temp.componentes[idx].quantidade = qtdRolada;
            temp.componentes[idx].poderCalculado = pComp;
            temp.quantidadeEspecies++;
            temp.quantidadeMonstros += qtdRolada;
            temp.poderTotal += pComp;
        }

        if (temp.poderTotal >= poderMinimo)
        {
            *saida = temp;
            return 1;
        }
    }

    return 0;
}

//-----------------------------------------------------------------------------------------------
// Função auxiliar para ordenar os componentes do encontro por ID de monstro

static void ordenaComponentesPorId(ComponenteEncontro vet[], int n)
{
    for (int i = 0; i < n - 1; i++)
    {
        for (int j = 0; j < n - 1 - i; j++)
        {
            if (vet[j].idMonstro > vet[j + 1].idMonstro)
            {
                ComponenteEncontro aux = vet[j];
                vet[j] = vet[j + 1];
                vet[j + 1] = aux;
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
// Função para verificar se dois encontros são iguais (mesmas espécies e quantidades)

int encontrosIguais(const Encontro *a, const Encontro *b)
{
    if (!a || !b)
    {
        return 0;
    }
    if (a->quantidadeEspecies != b->quantidadeEspecies)
    {
        return 0;
    }

    ComponenteEncontro copA[MAX_ESPECIES_ENCONTRO];
    ComponenteEncontro copB[MAX_ESPECIES_ENCONTRO];

    for (int i = 0; i < a->quantidadeEspecies; i++)
    {
        copA[i] = a->componentes[i];
        copB[i] = b->componentes[i];
    }

    ordenaComponentesPorId(copA, a->quantidadeEspecies);
    ordenaComponentesPorId(copB, b->quantidadeEspecies);

    for (int i = 0; i < a->quantidadeEspecies; i++)
    {
        if (copA[i].idMonstro != copB[i].idMonstro || copA[i].quantidade != copB[i].quantidade)
        {
            return 0;
        }
    }

    return 1;
}

//-----------------------------------------------------------------------------------------------
// Função para gerar propostas de encontros com base no bestiário, grupo e contexto

int geraPropostas(const Bestiario *b, const GrupoAventura *grupo, const ContextoEncontro *contexto, ConjuntoPropostas *saida)
{
    if (!saida)
    {
        return ERRO_PARAMETROS_INVALIDOS;
    }

    saida->quantidade = 0;
    saida->indiceEscolhido = -1;
    for (int i = 0; i < NUM_PROPOSTAS; i++)
    {
        inicializaEncontroVazio(&saida->propostas[i]);
    }

    if (!b || !grupo || !contextoValido(contexto))
    {
        return ERRO_PARAMETROS_INVALIDOS;
    }
    if (grupo->quantidade <= 0 || grupo->poderTotal <= 0)
    {
        return ERRO_GRUPO_INVALIDO;
    }

    ListaCandidatos candidatos;
    int totalCand = filtraCandidatos(b, contexto, &candidatos);
    if (totalCand <= 0)
    {
        return ERRO_SEM_CANDIDATOS;
    }

    int poderMin = 0;
    int poderMax = 0;
    calculaFaixaDificuldade(grupo->poderTotal, contexto->dificuldade, &poderMin, &poderMax);

    for (int p = 0; p < NUM_PROPOSTAS; p++)
    {
        int encontrou = 0;

        for (int tentativa = 0; tentativa < MAX_TENTATIVAS; tentativa++)
        {
            Encontro candidatoEncontro;
            if (!tentaGerarEncontro(b, &candidatos, contexto, poderMin, poderMax, &candidatoEncontro))
            {
                continue;
            }

            int repetido = 0;
            for (int k = 0; k < saida->quantidade; k++)
            {
                if (encontrosIguais(&saida->propostas[k], &candidatoEncontro))
                {
                    repetido = 1;
                    break;
                }
            }

            if (!repetido)
            {
                saida->propostas[saida->quantidade] = candidatoEncontro;
                saida->quantidade++;
                encontrou = 1;
                break;
            }
        }

        if (!encontrou)
        {
            break; /* Limite de tentativas atingido para esta proposta */
        }
    }

    if (saida->quantidade == 0)
    {
        return ERRO_SEM_SOLUCAO;
    }
    if (saida->quantidade < NUM_PROPOSTAS)
    {
        return GERACAO_PARCIAL;
    }
    return GERACAO_SUCESSO;
}

//-----------------------------------------------------------------------------------------------
// Função para escolher uma proposta de encontro pelo índice

int escolheProposta(ConjuntoPropostas *conjunto, int opcao)
{
    if (!conjunto)
    {
        return 0;
    }
    if (opcao < 0 || opcao >= conjunto->quantidade)
    {
        return 0; /* Opção inválida: preserva propuestas e índice anterior */
    }
    conjunto->indiceEscolhido = opcao;
    return 1;
}

//-----------------------------------------------------------------------------------------------
// Função para exibir o encontro e seus componentes

void exibeEncontro(const Encontro *e, const Bestiario *b)
{
    if (!e)
    {
        return;
    }
    if (e->quantidadeEspecies <= 0)
    {
        printf("[Encontro vazio]\n");
        return;
    }

    for (int i = 0; i < e->quantidadeEspecies; i++)
    {
        const Monstro *m = b ? consultaMonstroPorId(b, e->componentes[i].idMonstro) : NULL;
        const char *nome = m ? m->nome : "Especie desconhecida";
        printf("- %dx %s (ID %d | Poder do componente: %d)\n", e->componentes[i].quantidade, nome, e->componentes[i].idMonstro, e->componentes[i].poderCalculado);
    }
    printf("Total de criaturas: %d | Poder Total do Encontro: %d\n", e->quantidadeMonstros, e->poderTotal);
}

//-----------------------------------------------------------------------------------------------
// Funções auxiliares para converter enums em texto

const char *dificuldadeParaTexto(Dificuldade dificuldade)
{
    switch (dificuldade)
    {
    case FACIL:
        return "Facil";
    case MEDIA:
        return "Media";
    case DIFICIL:
        return "Dificil";
    default:
        return "Desconhecida";
    }
}

//-----------------------------------------------------------------------------------------------
// Função para converter o período do encontro em texto

const char *periodoParaTexto(Periodo periodo)
{
    switch (periodo)
    {
    case PERIODO_DIA:
        return "Dia";
    case PERIODO_NOITE:
        return "Noite";
    default:
        return "Desconhecido";
    }
}