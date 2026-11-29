#include "dados.h"
#include <stdlib.h>

int rolaDado(Dado dado)
{
    if (!validaDado(dado))
    {
        return 0;
    }
    int soma = dado.modificador;
    for (int i = 0; i < dado.quantidade; i++)
    {
        soma += 1 + (rand() % dado.faces);
    }
    return soma;
}

int sorteiaIntervalo(int minimo, int maximo)
{
    if (maximo < minimo)
    {
        return minimo;
    }
    return minimo + (rand() % (maximo - minimo + 1));
}