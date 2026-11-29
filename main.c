#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "personagem.h"
#include "inventario.h"
#include "item.h"
#include "monstro.h"
#include "bestiario.h"
#include "grupo.h"
#include "dados.h"
#include "encontro.h"

static void limparBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
    {
    }
}

static int lerInteiroSeguro(const char *prompt, int *destino)
{
    if (prompt)
    {
        printf("%s", prompt);
    }
    if (scanf("%d", destino) != 1)
    {
        limparBuffer();
        return 0;
    }
    limparBuffer();
    return 1;
}

static void populaCadastroExemplo(CadastroPersonagens *cad)
{
    inicializarCadastro(cad);

    PERSONAGEM p1 = {0};
    p1.id = 1;
    strcpy(p1.nome, "Aldric");
    p1.raca = HUMANO;
    p1.classe = GUERREIRO;
    p1.nivel = 3;
    p1.vidaMaxima = 32;
    p1.vidaAtual = 32;
    p1.ataque = 14;
    p1.defesa = 15;
    p1.iniciativa = 11;
    p1.poder = 10;
    cadastrarPersonagem(&p1, cad);

    PERSONAGEM *salvo1 = buscarPersonagemPorId(cad, 1);
    if (salvo1)
    {
        item espada = {101, "Espada Longa +1", ARMA_UMA_MAO, 1, 2, 0, 0, 0, 4};
        item guardado = {102, "Amuleto na Mochila", COLAR, 1, 0, 1, 0, 0, 5};
        adicionarItem(&salvo1->inventario, &espada);
        adicionarItem(&salvo1->inventario, &guardado);
        equiparItem(salvo1, 101); /* Apenas equipado conta: 10 + 4 = 14 */
    }

    PERSONAGEM p2 = {0};
    p2.id = 2;
    strcpy(p2.nome, "Lyra");
    p2.raca = ELFO;
    p2.classe = MAGO;
    p2.nivel = 3;
    p2.vidaMaxima = 20;
    p2.vidaAtual = 20;
    p2.ataque = 10;
    p2.defesa = 11;
    p2.iniciativa = 14;
    p2.poder = 11;
    cadastrarPersonagem(&p2, cad);

    PERSONAGEM *salvo2 = buscarPersonagemPorId(cad, 2);
    if (salvo2)
    {
        item cajado = {103, "Cajado Arcano", ARMA_DUAS_MAOS, 2, 3, 0, 0, 1, 3};
        adicionarItem(&salvo2->inventario, &cajado);
        equiparItem(salvo2, 103); /* Arma de duas maos: 11 + 3 = 14 */
    }

    PERSONAGEM p3 = {0};
    p3.id = 3;
    strcpy(p3.nome, "Thorin");
    p3.raca = ANAO;
    p3.classe = CLERIGO;
    p3.nivel = 3;
    p3.vidaMaxima = 28;
    p3.vidaAtual = 28;
    p3.ataque = 12;
    p3.defesa = 14;
    p3.iniciativa = 10;
    p3.poder = 9;
    cadastrarPersonagem(&p3, cad);

    PERSONAGEM *salvo3 = buscarPersonagemPorId(cad, 3);
    if (salvo3)
    {
        item peitoral = {104, "Peitoral Runico", PEITORAL, 2, 0, 3, 0, 0, 3};
        adicionarItem(&salvo3->inventario, &peitoral);
        equiparItem(salvo3, 104); /* 9 + 3 = 12 -> Grupo {1, 2, 3} soma exatamente 40 */
    }

    PERSONAGEM p4 = {0};
    p4.id = 4;
    strcpy(p4.nome, "Vesper");
    p4.raca = HALFING;
    p4.classe = LADINO;
    p4.nivel = 2;
    p4.vidaMaxima = 22;
    p4.vidaAtual = 22;
    p4.ataque = 13;
    p4.defesa = 13;
    p4.iniciativa = 16;
    p4.poder = 10;
    cadastrarPersonagem(&p4, cad);
}

static Monstro criaMonstroBaseValido(int id, const char *nome, Frequencia freq, Dado numEnc, Atividade ativ, int poderBase, int modDia, int modNoite, int bonusAdic, int limGrupo, int bonusGrupo)
{
    Monstro m = {0};
    m.id = id;
    strcpy(m.nome, nome);
    strcpy(m.descricao, "Criatura cadastrada para demonstracao da Etapa 3.");
    m.frequencia = freq;
    m.numeroEncontrado = numEnc;
    m.covil = (IntervaloInteiro){2, 12};
    m.climas[0] = TEMPERADO;
    m.quantidadeClimas = 1;
    m.organizacao = BANDO;
    m.atividade = ativ;
    m.dieta = ONIVORO;
    m.inteligencia = 8;
    m.tendencia = (Tendencia){CAOTICO, MAU};
    m.ca = 6;
    m.movimentos[0] = (Movimento){TERRESTRE, 12, 'C'};
    m.quantidadeMovimentos = 1;
    m.dv = (Dado){1, 8, 0};
    m.thac0 = 19;
    strcpy(m.ataques[0].nome, "Ataque Basico");
    m.ataques[0].dano = (Dado){1, 6, 0};
    m.quantidadeAtaques = 1;
    m.tamanho = MEDIO;
    m.altura = (IntervaloReal){1.2f, 1.8f};
    m.moral = 10;
    m.classificacaoMoral = ESTAVEL;
    m.xp = 35;
    m.poderBase = poderBase;
    m.modDia = modDia;
    m.modNoite = modNoite;
    m.bonusPorAdicional = bonusAdic;
    m.limiteGrupoGrande = limGrupo;
    m.bonusGrupoGrande = bonusGrupo;
    strcpy(m.descricaoCombate, "Ataca em coordenacao com o grupo.");
    strcpy(m.habitatSociedade, "Vive em pequenos bandos.");
    strcpy(m.descricaoEcologia, "Predador oportunista.");
    return m;
}

static void populaBestiarioFallback(Bestiario *b)
{
    inicializaBestiario(b);

    Monstro goblin = criaMonstroBaseValido(1, "Goblin", MUITO_COMUM, (Dado){2, 3, 1}, QUALQUER_HORARIO, 4, 0, 1, 2, 5, 3);
    goblin.terrenos[0] = FLORESTA;
    goblin.terrenos[1] = CAVERNA;
    goblin.terrenos[2] = RUINAS;
    goblin.quantidadeTerrenos = 3;
    goblin.modificadoresTerreno[0] = (ModificadorTerreno){FLORESTA, 0};
    goblin.quantidadeModificadoresTerreno = 1;
    insereMonstro(b, goblin);

    Monstro lobo = criaMonstroBaseValido(2, "Lobo", COMUM, (Dado){1, 4, 1}, QUALQUER_HORARIO, 6, 0, 1, 2, 4, 4);
    lobo.terrenos[0] = FLORESTA;
    lobo.terrenos[1] = PLANICIE;
    lobo.terrenos[2] = MONTANHA;
    lobo.quantidadeTerrenos = 3;
    insereMonstro(b, lobo);

    Monstro hobgoblin = criaMonstroBaseValido(3, "Hobgoblin", INCOMUM, (Dado){1, 3, 0}, NOTURNO, 10, -1, 1, 3, 4, 4);
    hobgoblin.terrenos[0] = FLORESTA;
    hobgoblin.terrenos[1] = RUINAS;
    hobgoblin.quantidadeTerrenos = 2;
    insereMonstro(b, hobgoblin);

    Monstro aranha = criaMonstroBaseValido(4, "Aranha Gigante", RARO, (Dado){1, 2, 0}, NOTURNO, 12, -2, 2, 3, 0, 0);
    aranha.terrenos[0] = FLORESTA;
    aranha.terrenos[1] = CAVERNA;
    aranha.terrenos[2] = PANTANO;
    aranha.quantidadeTerrenos = 3;
    insereMonstro(b, aranha);

    Monstro bandido = criaMonstroBaseValido(5, "Bandido", COMUM, (Dado){1, 4, 1}, DIURNO, 5, 1, -1, 1, 5, 2);
    bandido.terrenos[0] = URBANO;
    bandido.terrenos[1] = RUINAS;
    bandido.terrenos[2] = FLORESTA;
    bandido.quantidadeTerrenos = 3;
    insereMonstro(b, bandido);
}

static void executarTestesMinimos(void)
{
    printf("\n=== VERIFICACAO DOS CASOS MINIMOS DE TESTE ===\n");

    /* 1. Faixas de dificuldade para grupo de poder 40 */
    int minF, maxF, minM, maxM, minD, maxD;
    calculaFaixaDificuldade(40, FACIL, &minF, &maxF);
    calculaFaixaDificuldade(40, MEDIA, &minM, &maxM);
    calculaFaixaDificuldade(40, DIFICIL, &minD, &maxD);
    printf("[Teste 1] Poder 40 -> Facil [%d..%d] (esp. 24..32) | Media [%d..%d] (esp. 36..44) | Dificil [%d..%d] (esp. 48..60)\n", minF, maxF, minM, maxM, minD, maxD);

    /* 2. Teste de regressão: 5 Goblins na floresta à noite = 36 */
    Monstro goblin = {0};
    goblin.id = 1;
    goblin.poderBase = 4;
    goblin.modNoite = 1;
    goblin.modificadoresTerreno[0] = (ModificadorTerreno){FLORESTA, 0};
    goblin.quantidadeModificadoresTerreno = 1;
    goblin.bonusPorAdicional = 2;
    goblin.limiteGrupoGrande = 5;
    goblin.bonusGrupoGrande = 3;

    ContextoEncontro ctx = {FLORESTA, PERIODO_NOITE, MEDIA};
    int poder5Goblins = poderComponente(&goblin, 5, &ctx);
    printf("[Teste 2] 5 Goblins na floresta a noite -> Poder = %d (esperado: 36)\n", poder5Goblins);

    /* 3. Comparação de composições iguais em ordens diferentes */
    Encontro e1 = {{{1, 3, 18}, {2, 2, 16}, {-1, 0, 0}, {-1, 0, 0}}, 2, 5, 34};
    Encontro e2 = {{{2, 2, 16}, {1, 3, 18}, {-1, 0, 0}, {-1, 0, 0}}, 2, 5, 34};
    printf("[Teste 3] (3 Goblins + 2 Lobos) == (2 Lobos + 3 Goblins) -> %s\n", encontrosIguais(&e1, &e2) ? "Iguais (OK)" : "Diferentes (FALHA)");
}

static void menuGerenciarGrupo(GrupoAventura *grupo, CadastroPersonagens *cadastro)
{
    int op = -1;
    while (op != 0)
    {
        printf("\n--- GERENCIAR GRUPO ---\n");
        printf("1. Listar personagens cadastrados\n");
        printf("2. Adicionar personagem ao grupo por ID\n");
        printf("3. Remover personagem do grupo por ID\n");
        printf("0. Voltar\n");

        if (!lerInteiroSeguro("Opcao: ", &op))
        {
            printf("Entrada invalida.\n");
            continue;
        }

        if (op == 1)
        {
            listarPersonagens(cadastro);
        }
        else if (op == 2)
        {
            int id;
            if (lerInteiroSeguro("ID do personagem para adicionar: ", &id))
            {
                if (adicionaPersonagemGrupo(grupo, cadastro, id))
                {
                    printf("Personagem %d adicionado com sucesso.\n", id);
                }
                else
                {
                    printf("Nao foi possivel adicionar (ID inexistente, repetido ou grupo cheio).\n");
                }
            }
        }
        else if (op == 3)
        {
            int id;
            if (lerInteiroSeguro("ID do personagem para remover: ", &id))
            {
                if (removePersonagemGrupo(grupo, cadastro, id))
                {
                    printf("Personagem %d removido do grupo.\n", id);
                }
                else
                {
                    printf("Personagem %d nao esta no grupo.\n", id);
                }
            }
        }
    }
}

static void menuConfigurarContexto(ContextoEncontro *ctx, int *contextoDefinido)
{
    int t, p, d;
    printf("\n--- CONFIGURAR CONTEXTO DO ENCONTRO ---\n");
    printf("Terrenos: 0-Floresta, 1-Deserto, 2-Montanha, 3-Pantano, 4-Planicie, 5-Caverna, 6-Ruinas, 7-Urbano\n");
    if (!lerInteiroSeguro("Escolha o terreno (0..7): ", &t) || t < FLORESTA || t > URBANO)
    {
        printf("Terreno invalido.\n");
        return;
    }

    printf("Periodos: 0-Dia, 1-Noite\n");
    if (!lerInteiroSeguro("Escolha o periodo (0..1): ", &p) || (p != PERIODO_DIA && p != PERIODO_NOITE))
    {
        printf("Periodo invalido.\n");
        return;
    }

    printf("Dificuldades: 0-Facil (60%%-80%%), 1-Media (90%%-110%%), 2-Dificil (120%%-150%%)\n");
    if (!lerInteiroSeguro("Escolha a dificuldade (0..2): ", &d) || d < FACIL || d > DIFICIL)
    {
        printf("Dificuldade invalida.\n");
        return;
    }

    ctx->terreno = (Terreno)t;
    ctx->periodo = (Periodo)p;
    ctx->dificuldade = (Dificuldade)d;
    *contextoDefinido = 1;

    printf("Contexto definido: %s | %s | Dificuldade %s\n",
           terrenoParaTexto(ctx->terreno),
           periodoParaTexto(ctx->periodo),
           dificuldadeParaTexto(ctx->dificuldade));
}

int main(int argc, char *argv[])
{
    /* Inicializa semente pseudoaleatoria apenas uma vez (aceita semente fixa via CLI) */
    if (argc > 1)
    {
        unsigned int semente = (unsigned int)strtoul(argv[1], NULL, 10);
        srand(semente);
        printf("[Info] Semente fixa aplicada: %u\n", semente);
    }
    else
    {
        srand((unsigned int)time(NULL));
    }

    CadastroPersonagens cadastro;
    populaCadastroExemplo(&cadastro);

    Bestiario bestiario;
    if (!carregaBestiario(&bestiario, "bestiario.txt") || bestiario.quantidade <= 0)
    {
        printf("[Aviso] 'bestiario.txt' nao carregado; usando bestiario padrao de demonstracao.\n");
        populaBestiarioFallback(&bestiario);
    }
    else
    {
        printf("[Info] Bestiario carregado com %d monstros.\n", bestiario.quantidade);
    }

    GrupoAventura grupo;
    inicializaGrupo(&grupo);

    ContextoEncontro contexto = {FLORESTA, PERIODO_NOITE, MEDIA};
    int contextoDefinido = 0;

    ConjuntoPropostas propostas;
    propostas.quantidade = 0;
    propostas.indiceEscolhido = -1;

    int opcao = -1;
    while (opcao != 0)
    {
        printf("\n=============================================\n");
        printf(" SISTEMA AUXILIAR DE MESTRE DE RPG - ETAPA 3\n");
        printf("=============================================\n");
        printf("1. Selecionar personagens do grupo\n");
        printf("2. Exibir grupo e poder total\n");
        printf("3. Informar terreno, periodo e dificuldade\n");
        printf("4. Exibir monstros elegiveis\n");
        printf("5. Gerar tres propostas\n");
        printf("6. Escolher proposta do Mestre\n");
        printf("7. Exibir encontro escolhido\n");
        printf("8. Executar verificacao dos casos minimos\n");
        printf("0. Encerrar\n");

        if (!lerInteiroSeguro("Escolha uma opcao: ", &opcao))
        {
            printf("Entrada invalida.\n");
            continue;
        }

        switch (opcao)
        {
        case 1:
            menuGerenciarGrupo(&grupo, &cadastro);
            break;

        case 2:
            calculaPoderGrupo(&grupo, &cadastro);
            exibeGrupo(&grupo, &cadastro);
            break;

        case 3:
            menuConfigurarContexto(&contexto, &contextoDefinido);
            break;

        case 4:
        {
            if (!contextoDefinido)
            {
                printf("Aviso: usando contexto padrao (Floresta / Noite / Media). Configure na opcao 3.\n");
            }
            ListaCandidatos candidatos;
            int qtd = filtraCandidatos(&bestiario, &contexto, &candidatos);
            printf("\n=== MONSTROS ELEGIVEIS (%s | %s) ===\n",
                   terrenoParaTexto(contexto.terreno),
                   periodoParaTexto(contexto.periodo));
            if (qtd <= 0)
            {
                printf("Nenhum monstro elegivel encontrado para este contexto.\n");
            }
            else
            {
                for (int i = 0; i < candidatos.quantidade; i++)
                {
                    const Monstro *m = candidatos.itens[i];
                    printf("  [%d] %s | Freq: %s | Poder Ind. Contextual: %d\n",
                           m->id, m->nome,
                           frequenciaParaTexto(m->frequencia),
                           poderIndividualContextual(m, &contexto));
                }
            }
            break;
        }

        case 5:
        {
            calculaPoderGrupo(&grupo, &cadastro);
            if (grupo.quantidade <= 0 || grupo.poderTotal <= 0)
            {
                printf("Erro: monte um grupo valido (opcao 1) antes de gerar propostas.\n");
                break;
            }
            if (!contextoDefinido)
            {
                printf("Aviso: usando contexto padrao (Floresta / Noite / Media).\n");
            }

            int pMin = 0, pMax = 0;
            calculaFaixaDificuldade(grupo.poderTotal, contexto.dificuldade, &pMin, &pMax);

            int status = geraPropostas(&bestiario, &grupo, &contexto, &propostas);
            printf("\n=== GERACAO DE PROPOSTAS ===\n");
            printf("Grupo: Poder %d | Dificuldade: %s | Faixa alvo: [%d..%d]\n",
                   grupo.poderTotal,
                   dificuldadeParaTexto(contexto.dificuldade),
                   pMin, pMax);

            if (status == ERRO_SEM_CANDIDATOS)
            {
                printf("Erro: nenhum monstro elegivel para o terreno e periodo informados.\n");
            }
            else if (status == ERRO_SEM_SOLUCAO)
            {
                printf("Diagnostico: limite de %d tentativas atingido sem encontrar composicao na faixa [%d..%d].\n",
                       MAX_TENTATIVAS, pMin, pMax);
            }
            else if (status < 0)
            {
                printf("Erro na geracao (codigo %d).\n", status);
            }
            else
            {
                if (status == GERACAO_PARCIAL)
                {
                    printf("Diagnostico: apenas %d proposta(s) distinta(s) encontrada(s) dentro do limite de tentativas.\n",
                           propostas.quantidade);
                }
                for (int i = 0; i < propostas.quantidade; i++)
                {
                    printf("\n--- Proposta %d ---\n", i + 1);
                    exibeEncontro(&propostas.propostas[i], &bestiario);
                }
            }
            break;
        }

        case 6:
        {
            if (propostas.quantidade <= 0)
            {
                printf("Nenhuma proposta disponivel. Gere propostas primeiro (opcao 5).\n");
                break;
            }
            int escolha = 0;
            printf("Informe o numero da proposta (1 a %d): ", propostas.quantidade);
            if (!lerInteiroSeguro(NULL, &escolha))
            {
                printf("Entrada invalida.\n");
                break;
            }
            if (escolheProposta(&propostas, escolha - 1))
            {
                printf("Proposta %d selecionada com sucesso (indice armazenado: %d).\n",
                       escolha, propostas.indiceEscolhido);
            }
            else
            {
                printf("Opcao inexistente. Escolha recusada; propostas anteriores mantidas.\n");
            }
            break;
        }

        case 7:
            if (propostas.indiceEscolhido < 0 ||
                propostas.indiceEscolhido >= propostas.quantidade)
            {
                printf("Nenhuma proposta foi escolhida pelo Mestre ainda.\n");
            }
            else
            {
                printf("\n=== ENCONTRO ESCOLHIDO (Proposta %d) ===\n",
                       propostas.indiceEscolhido + 1);
                exibeEncontro(&propostas.propostas[propostas.indiceEscolhido], &bestiario);
            }
            break;

        case 8:
            executarTestesMinimos();
            break;

        case 0:
            printf("Encerrando sistema.\n");
            break;

        default:
            printf("Opcao invalida.\n");
            break;
        }
    }

    return 0;
}