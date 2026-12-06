#include "grupo.h"
#include <stdio.h>


//-----------------------------------------------------------------------------------------------
// Função para buscar um personagem no cadastro por ID


static const PERSONAGEM *buscaPersonagemConst(const CadastroPersonagens *cadastro, int id)
{
    if (!cadastro)
    {
        return NULL;
    }
    for (int i = 0; i < cadastro->quantidade; i++)
    {
        if (cadastro->personagens[i].id == id)
        {
            return &cadastro->personagens[i];
        }
    }
    return NULL;
}

//-----------------------------------------------------------------------------------------------
// Função para calcular o poder total de um personagem, incluindo equipamentos

static int calculaPoderTotalPersonagem(const PERSONAGEM *p)
{
    if (!p)
    {
        return 0;
    }
    int total = p->poder;
    for (int slot = 0; slot < 10; slot++)
    {
        if (p->equipamentosOcupados[slot])
        {
            /* Evita somar duas vezes o poder de arma de duas maos (slots 8 e 9) */
            if (slot == 9 && p->equipamentos[9].tipo == ARMA_DUAS_MAOS)
            {
                continue;
            }
            total += p->equipamentos[slot].poder;
        }
    }
    return total;
}

//-----------------------------------------------------------------------------------------------
// Funções para manipulação do grupo de aventura

void inicializaGrupo(GrupoAventura *grupo)
{
    if (!grupo)
    {
        return;
    }
    for (int i = 0; i < MAX_PERSONAGENS_GRUPO; i++)
    {
        grupo->idsPersonagens[i] = -1;
    }
    grupo->quantidade = 0;
    grupo->poderTotal = 0;
}

//-----------------------------------------------------------------------------------------------
// Função para calcular o poder total do grupo de aventura

int calculaPoderGrupo(GrupoAventura *grupo, const CadastroPersonagens *cadastro)
{
    if (!grupo || !cadastro)
    {
        return -1;
    }
    int soma = 0;
    for (int i = 0; i < grupo->quantidade; i++)
    {
        const PERSONAGEM *p = buscaPersonagemConst(cadastro, grupo->idsPersonagens[i]);
        if (!p)
        {
            grupo->poderTotal = 0;
            return -1;
        }
        soma += calculaPoderTotalPersonagem(p);
    }
    grupo->poderTotal = soma;
    return soma;
}

//-----------------------------------------------------------------------------------------------
// Funções para adicionar e Personagens

int adicionaPersonagemGrupo(GrupoAventura *grupo, const CadastroPersonagens *cadastro, int idPersonagem)
{
    if (!grupo || !cadastro)
    {
        return 0;
    }
    if (grupo->quantidade >= MAX_PERSONAGENS_GRUPO)
    {
        return 0; /* Capacidade máxima atingida */
    }
    if (!buscaPersonagemConst(cadastro, idPersonagem))
    {
        return 0; /* Personagem inexistente */
    }
    for (int i = 0; i < grupo->quantidade; i++)
    {
        if (grupo->idsPersonagens[i] == idPersonagem)
        {
            return 0; /* Personagem já está no grupo */
        }
    }

    grupo->idsPersonagens[grupo->quantidade] = idPersonagem;
    grupo->quantidade++;
    calculaPoderGrupo(grupo, cadastro);
    return 1;
}

//-----------------------------------------------------------------------------------------------
// Função para remover um personagem do grupo de aventura

int removePersonagemGrupo(GrupoAventura *grupo, const CadastroPersonagens *cadastro, int idPersonagem)
{
    if (!grupo)
    {
        return 0;
    }
    int pos = -1;
    for (int i = 0; i < grupo->quantidade; i++)
    {
        if (grupo->idsPersonagens[i] == idPersonagem)
        {
            pos = i;
            break;
        }
    }
    if (pos == -1)
    {
        return 0;
    }

    for (int i = pos; i < grupo->quantidade - 1; i++)
    {
        grupo->idsPersonagens[i] = grupo->idsPersonagens[i + 1];
    }
    grupo->idsPersonagens[grupo->quantidade - 1] = -1;
    grupo->quantidade--;

    if (cadastro)
    {
        calculaPoderGrupo(grupo, cadastro);
    }
    else
    {
        grupo->poderTotal = 0;
    }
    return 1;
}

//-----------------------------------------------------------------------------------------------
// Função para exibir o grupo de aventura e seus personagens

void exibeGrupo(const GrupoAventura *grupo, const CadastroPersonagens *cadastro)
{
    if (!grupo || !cadastro)
    {
        return;
    }
    printf("\n=== GRUPO DE AVENTUREIROS (%d/%d) ===\n", grupo->quantidade, MAX_PERSONAGENS_GRUPO);

    if (grupo->quantidade == 0)
    {
        printf("Grupo vazio.\n");
        return;
    }

    int poderAcumulado = 0;
    for (int i = 0; i < grupo->quantidade; i++)
    {
        const PERSONAGEM *p = buscaPersonagemConst(cadastro, grupo->idsPersonagens[i]);
        if (p)
        {
            int poderPers = calculaPoderTotalPersonagem(p);
            poderAcumulado += poderPers;
            printf("[%d] %s (Nivel %d | Poder Base: %d | Poder Total: %d)\n", p->id, p->nome, p->nivel, p->poder, poderPers);
        }
        else
        {
            printf("[%d] <Personagem nao encontrado no cadastro>\n", grupo->idsPersonagens[i]);
        }
    }
    printf("Poder Total do Grupo: %d\n", poderAcumulado);
}