#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define VAZIO 0
#define SAUDAVEL 1
#define DOENTE -1
#define MORTO -2

int M,N,vivos = 0,iniVivo = 0;
int **matrizAtual, **matrizProx, **morto;
int mudancas=1;


int calcularPosicao(int i, int j){
    
    switch (matrizAtual[i][j])
    {
    case VAZIO:
        return VAZIO;
        break;
    
    case MORTO:
        if (morto[i][j]==0)
        {
            morto[i][j]=1;
            return MORTO;
        }
        else{
            morto[i][j]=0;
            mudancas = 1;
            return VAZIO;
        }
        break;
    case DOENTE:
        int caso = rand()%10000;
        mudancas = 1;
        if (caso <= 999)
        {
            return SAUDAVEL;
        }
        else if (caso <= 3999)
        {
            return DOENTE;
        }
        else{
            vivos--;
            return MORTO;
        }
        break;
    case SAUDAVEL:
        if (i > 0 && matrizAtual[i-1][j] < 0)
        {
            mudancas = 1;
            return DOENTE;
        }
        
        if (i < N - 1 && matrizAtual[i+1][j] < 0){
            mudancas = 1;
            return DOENTE;
        }

        if(j > 0 && matrizAtual[i][j-1] < 0){
            mudancas = 1;
            return DOENTE;
        }

        if (j < M - 1 && matrizAtual[i][j+1] < 0){
            mudancas = 1;
            return DOENTE;
        }

        return SAUDAVEL;
        break;
    }
}

void calcularInteracoes(){
    int max = M*N;
    int interacao = 0;
    int **aux;

    while (interacao < max && vivos > 0 && mudancas)
    {
        mudancas = 0;
        for (int i = 0; i < N; i++)
        {
            for (int j = 0; j < M; j++)
            {
                matrizProx[i][j] = calcularPosicao(i,j);
            }
        }
        interacao++;
        aux = matrizAtual;
        matrizAtual = matrizProx;
        matrizProx = aux;
    }

    if (vivos == 0)
    {
        printf("todo mundo morreu na interacao %d\n",interacao);
    }

    FILE *resultado = fopen("resultados.txt","w");

    fprintf(resultado,"%d %d\n",iniVivo - vivos, vivos);

    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < M; j++)
        {
            fprintf(resultado,"%d ",matrizAtual[i][j]);
        }
        fprintf(resultado,"\n");
    }

    fclose(resultado);
    
}

int main(){
    double start,end,cpu_time_used;

    FILE *arquivo = fopen("realdata.dat","r");

    fscanf(arquivo,"%d %d",&N,&M);

    matrizAtual = (int**)calloc(N,sizeof(int*));
    for (int i = 0; i < N; i++)
    {
        matrizAtual[i] = (int*)calloc(M,sizeof(int));
    }
    
    morto = (int**)calloc(N,sizeof(int*));
    for (int i = 0; i < N; i++)
    {
        morto[i] = (int*)calloc(M,sizeof(int));
    }

    matrizProx = (int**)calloc(N,sizeof(int*));
    for (int i = 0; i < N; i++)
    {
        matrizProx[i] = (int*)calloc(M,sizeof(int));
    }

    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < M; j++)
        {
            fscanf(arquivo,"%d",&matrizAtual[i][j]);
            if (matrizAtual[i][j]==1 || matrizAtual[i][j]==-1)
            {
                vivos++;
            }
        }
    }

    iniVivo = vivos;

    srand(time(NULL));

    fclose(arquivo);

    
    start = clock(); 

    calcularInteracoes();

    end = clock();   

    cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC; 

    printf("Tempo de execucao (CPU sequencial): %f segundos\n", cpu_time_used); 

    for (int i = 0; i < N; i++)
    { 
        free(matrizAtual[i]);
        free(matrizProx[i]);
        free(morto[i]);
    }

    free(matrizAtual);
    free(matrizProx);
    free(morto);
}